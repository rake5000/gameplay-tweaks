/* Exact 114-B movement boundary. See private symbol-checks run 48769736395.
   AdvanceAlongPath's xmm2 is the native distance budget, BEFORE the function
   advances its index or wait state. Only the human movement caller is scaled;
   recursive AdvanceAlongPath calls and other callers retain native arguments. */
static bool phasing_available,protect_engaging=true;
static float friendly_core_radius=.10f,phasing_speed=50;
static const float core_min=0,phase_min=25,phase_max=75;
static uintptr_t phase_return;
static void *phase_humans;
static bool (*phase_is_moving)(const void *);
enum {
    PH_CONTROL=0x1520,PH_BRAIN=0x14c0,PH_BRAIN_OWNER=8,PH_BRAIN_TYPE=0x10,
    PH_PLAYER_BRAIN=2,PH_TARGET=0x58,PH_AIM=0x234,PH_AIM_NEXT=0x18,
    PH_WAIT=0x24,PH_PARAMS=0x40,PH_MOVE_SPEED=0x290,
    PH_LIST_HEAD=0,PH_LIST_NEXT=8,PH_LIST_OWNER=24
};
static bool phase_read(const void *p,void *v,size_t n) {
    SIZE_T got=0;
    return p&&ReadProcessMemory(GetCurrentProcess(),p,v,n,&got)&&got==n;
}
static bool phase_friendly_actor(const unsigned char *h) {
    if(!h)return false;
    unsigned owner;int type;unsigned char controlled;
    memcpy(&owner,h+owner_mask_offset,4);memcpy(&type,h+human_type_offset,4);
    memcpy(&controlled,h+PH_CONTROL,1);
    /* NPC Control grants local player indices 0..3 while retaining type.
       An uncontrolled enemy must not become friendly merely by owning an AI bit. */
    return (owner&15u)!=0&&(type==trooper_kind||controlled!=0);
}
static PhaseAim phase_aim(const unsigned char *h,Position origin) {
    PhaseAim aim={0};
    int type;memcpy(&type,h+human_type_offset,4);
    if(type!=trooper_kind)return aim;
    const unsigned char *brain=pointer_at(h,PH_BRAIN);
    if(!brain||pointer_at(brain,PH_BRAIN_OWNER)!=h)return aim;
    int brain_type;memcpy(&brain_type,brain+PH_BRAIN_TYPE,4);
    if(brain_type!=PH_PLAYER_BRAIN)return aim;
    const unsigned char *target=pointer_at(brain,PH_TARGET);
    float health;
    Position position;
    if(!target||target==h||!phase_read(target+health_offset,&health,sizeof health)||
       !(health>0))return aim;
    aim.active=true;
    if(phase_read(target+origin_offset,&position,sizeof position)) {
        aim.x=(double)position.x-origin.x;aim.z=(double)position.z-origin.z;
    }
    if(!isfinite(aim.x)||!isfinite(aim.z)||hypot(aim.x,aim.z)<1e-8) {
        memcpy(&position,h+PH_AIM+PH_AIM_NEXT,sizeof position);
        aim.x=position.x;aim.z=position.z;
    }
    return aim;
}
typedef struct { bool friendly; PhaseAim own,their; int priority; } PhasePairPolicy;
static PhasePairPolicy phase_pair_policy(const unsigned char *self,const unsigned char *other,
        Position start,Position end,Position origin,bool stationary_contact) {
    PhasePairPolicy p={0};
    p.friendly=phase_friendly_actor(self)&&phase_friendly_actor(other);
    if(p.friendly&&protect_engaging){p.own=phase_aim(self,start);if(!p.own.active)p.their=phase_aim(other,origin);}
    // Preserve the original priority tracking boundary.
    if(p.friendly&&stationary_contact)p.priority=priority_for(self,other,start,end,origin);
    return p;
}
static PhaseResult phase_pair(const unsigned char *self,const unsigned char *other,
                              Position start,Position end,Position origin) {
    if(!self||!other||self==other||!phase_contact(start,end,origin,body_distance()))return PHASE_NORMAL;
    PhasePairPolicy p=phase_pair_policy(self,other,start,end,origin,true);
    return phase_evaluate(start,end,origin,p.friendly,protect_engaging,p.own,p.their,p.priority,escape,
                          body_distance(),2.0*friendly_core_radius);
}
static bool phase_predict_actor(const unsigned char *wp,Position start,int dt,float budget,Position *end) {
    int index,count,wait,param_count;
    const unsigned char *points=wp+points_offset,*params=wp+PH_PARAMS;
    memcpy(&index,wp+index_offset,4);memcpy(&count,points+count_offset,4);
    memcpy(&wait,wp+PH_WAIT,4);memcpy(&param_count,params+count_offset,4);
    const Position *locations=pointer_at(points,list_offset);
    const unsigned char *param_data=pointer_at(params,list_offset);
    return count>0&&param_count>=count&&phase_predict(start,locations,param_data,count,index,wait,dt,budget,end);
}
/* Intended movement is not collision-resolved velocity. Native IsMoving
   rejects inactive routes and standing (including go-code/collision stops).
   The predictor handles the separate waypoint wait timer. */
static bool phase_peer_budget(const unsigned char *h,int dt,float *budget) {
    if(!phase_is_moving||dt<=0)return false;
    float speed;memcpy(&speed,h+PH_MOVE_SPEED,4);
    if(!isfinite(speed)||speed<0)return false;
    *budget=speed*(float)dt;
    return isfinite(*budget);
}
static bool phase_peer_end(const unsigned char *h,Position origin,int dt,float budget,Position *end) {
    *end=origin;
    if(budget==0||!phase_is_moving(h))return true;
    return phase_predict_actor(h+waypoints_offset,origin,dt,budget,end);
}
/* A hard contact cancels this movement step before native waypoint progress.
   The original human collision callback remains a second guard. Soft contacts
   combine by minimum speed, never by multiplying for each overlapping actor. */
static int phase_budget_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    if(!enabled||!phasing_available||!r->stack||r->stack[0]!=phase_return)return DK2ML_CALL_ORIGINAL;
    const unsigned char *self=(const unsigned char *)(uintptr_t)r->rbx;
    const unsigned char *wp=(const unsigned char *)(uintptr_t)r->rcx;
    const Position *from=(const Position *)(uintptr_t)r->rdx;
    float budget=DK2ML_ArgFloat(r,2);
    int dt=(int)DK2ML_Arg(r,3);
    if(!self||!wp||wp!=self+waypoints_offset||!from||!isfinite(budget)||budget<=0)
        return DK2ML_CALL_ORIGINAL;
    Position start=*from,end;
    if(!phase_predict_actor(wp,start,dt,budget,&end)||
       distance_xz(start,end)<1e-8)return DK2ML_CALL_ORIGINAL;
    double scale=1,configured=phasing_speed*.01,outer=body_distance();
    void *head=pointer_at(phase_humans,PH_LIST_HEAD),*node=pointer_at(phase_humans,PH_LIST_NEXT);
    /* Use the native human list, not the 12,000-slot generic entity pool. */
    double reach=outer+distance_xz(start,end);
    for(unsigned n=0;node&&node!=head&&n<12000;n++) {
        const unsigned char *other=pointer_at(node,PH_LIST_OWNER);
        node=pointer_at(node,PH_LIST_NEXT);
        if(!other||other==self)continue;
        float health;Position origin;
        memcpy(&health,other+health_offset,4);if(!(health>0))continue;
        memcpy(&origin,other+origin_offset,sizeof origin);
        // A peer can enter our sweep from outside the old stationary reach.
        float peer_budget=0;
        bool peer_valid=phase_peer_budget(other,dt,&peer_budget);
        double candidate_reach=reach+(peer_valid?peer_budget:0);
        if(fabs((double)origin.x-start.x)>candidate_reach||fabs((double)origin.z-start.z)>candidate_reach)continue;
        bool stationary_contact=phase_contact(start,end,origin,outer);
        Position peer_end=origin;
        if(peer_valid)peer_valid=phase_peer_end(other,origin,dt,peer_budget,&peer_end);
        double fraction=peer_valid?phase_relative_fraction(start,end,origin,peer_end,outer):0;
        if(!stationary_contact&&fraction<=0)continue;
        PhasePairPolicy p=phase_pair_policy(self,other,start,end,origin,stationary_contact);
        double pair_scale=phase_step_scale(start,end,origin,p.friendly,protect_engaging,p.own,p.their,
                          p.priority,escape,outer,2.0*friendly_core_radius,configured,peer_valid,fraction);
        scale=fmin(scale,pair_scale);
        if(scale==0)break;
    }
    if(scale<1)DK2ML_SetArgFloat(r,2,(float)(budget*scale));
    return DK2ML_CALL_ORIGINAL;
}
#ifdef GT_SMART_THROW_BUDGET
#include "../gameplay_tweaks/smart_throws.h"
typedef struct {const unsigned char *wp;Position start;int dt;} PhaseSmartRoute;
static bool phase_smart_sample(void *ctx,float after,float *budget,SmartVec *pos) {
    PhaseSmartRoute *route=ctx;
    const unsigned char *wp=route->wp;
    int index,count,wait,param_count;
    const unsigned char *points=wp+points_offset,*params=wp+PH_PARAMS;
    memcpy(&index,wp+index_offset,4);memcpy(&count,points+count_offset,4);
    memcpy(&wait,wp+PH_WAIT,4);memcpy(&param_count,params+count_offset,4);
    const Position *locations=pointer_at(points,list_offset);
    const unsigned char *param_data=pointer_at(params,list_offset);
    if(!locations||!param_data||index<0||index>=count||count>12000||param_count<count)return false;
    if(wait<=route->dt) {
        Position from=route->start;double length=0;
        for(int i=index;i<count;i++) {
            Position corner=locations[i];
            double segment=distance_xz(from,corner);
            if(!isfinite(segment))return false;
            length+=segment;from=corner;
            if(length>*budget)break;
            if((float)length>after+.000001f) {*budget=(float)length;break;}
            uint16_t pause;memcpy(&pause,param_data+12*(size_t)i,sizeof pause);
            if(pause)break;
        }
    }
    Position end;
    if(!phase_predict_actor(wp,route->start,route->dt,*budget,&end))return false;
    *pos=(SmartVec){end.x,end.y,end.z};return true;
}
static int shared_budget_pre(DK2ML_Regs *r,void *user) {
    int result=phase_budget_pre(r,user);
    if(!r->stack||r->stack[0]!=phase_return)return result;
    const unsigned char *self=(const unsigned char *)(uintptr_t)r->rbx;
    const unsigned char *wp=(const unsigned char *)(uintptr_t)r->rcx;
    const Position *from=(const Position *)(uintptr_t)r->rdx;
    if(!self||!wp||wp!=self+waypoints_offset||!from)return result;
    PhaseSmartRoute route={wp,*from,(int)DK2ML_Arg(r,3)};
    gameplay_smart_throw_budget(r,(SmartVec){from->x,from->y,from->z},phase_smart_sample,&route);
    return result;
}
#endif
static bool phase_native_init(void) {
    bool v115=gameplay_is_115(api);
    if(!v115&&!gameplay_is_114_b(api))return false;
    uintptr_t base=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-(v115?0x19ed10:0x187f60);
    void *advance=api->ResolveSymbol("Waypoints::AdvanceAlongPath");
    phase_humans=api->ResolveSymbol("Human_Server::typeList");
    static const unsigned char entry[]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x60,0x44,0x29,0x49,0x24};
    static const unsigned char call[]={0xe8,0x22,0x96,0xfc,0xff};
    static const unsigned char entry115[]={0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x70,0x8b,0x41,0x24};
    static const unsigned char call115[]={0xe8,0xd3,0x0d,0xfc,0xff};
    unsigned char bytes[sizeof entry];
    size_t entry_size=v115?sizeof entry115:sizeof entry;
    struct {const char *type,*field;int offset;} fields[]={
        {"Human_Server","m_isControlable",PH_CONTROL},{"Human_Server","m_pBrain",PH_BRAIN},
        {"AI::Brain","m_pOwner",PH_BRAIN_OWNER},{"AI::Brain","m_eBrainType",PH_BRAIN_TYPE},
        {"AI::BrainPlayer","m_currentTarget",PH_TARGET},{"AI::sFirearmTarget","pHuman",0},
        {"Human_Server","m_aimDirection",PH_AIM},{"DirectionInterpolator","next",PH_AIM_NEXT},
        {"Waypoints","m_waitTime",PH_WAIT},{"Waypoints","m_vParams",PH_PARAMS},
        {"LinkedList<Human_Server>","head",PH_LIST_HEAD},{"LinkedList<Human_Server>","next",PH_LIST_NEXT},
        {"LinkedList<Human_Server>","owner",PH_LIST_OWNER}
    };
    if((uintptr_t)advance!=base+(v115?0x2971a0:0x271a10)||(uintptr_t)phase_humans!=base+(v115?0x89afe8:0x7e8098)||
       (uintptr_t)api->ResolveSymbol("Human_Server::OnHumanCollision")!=base+(v115?0x2ebe20:0x2be0c0)||
       waypoints_offset!=0x148||index_offset!=0x14||points_offset!=0x28||list_offset!=8||count_offset!=16||
       health_offset!=0x28||origin_offset!=0x6c||owner_mask_offset!=0x13c||human_type_offset!=0x138||
       api->GetTypeSize("Waypoints")!=88||
       !phase_read(advance,bytes,entry_size)||memcmp(bytes,v115?entry115:entry,entry_size)||
       !phase_read((void*)(base+(v115?0x2d63c8:0x2a83e9)),bytes,sizeof call)||memcmp(bytes,v115?call115:call,sizeof call))return false;
    for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)
        if(api->GetFieldOffset(fields[i].type,fields[i].field)!=fields[i].offset)return false;
    // Optional verified peer-intent binding. Keep the existing stationary-peer
    // policy if a symbol or field is unavailable rather than disabling phasing.
    void *moving=api->ResolveSymbol("Human_Server::IsMoving");
    if((uintptr_t)moving==base+(v115?0x2d5e00:0x2a7ef0)&&
       api->GetFieldOffset("Human_Server","m_moveSpeed")==PH_MOVE_SPEED)
        phase_is_moving=(bool (*)(const void *))moving;
    else phase_is_moving=NULL;
    api->Log("Solid Characters: relative soft phasing %s",phase_is_moving?"ready":"unavailable; stationary-peer fallback");
    phase_return=base+(v115?0x2d63cd:0x2a83ee);
#ifdef GT_SMART_THROW_BUDGET
    gameplay_smart_budget_available=api->CreateSafeHook(advance,shared_budget_pre,NULL,NULL)==DK2ML_OK&&api->EnableHook(advance)==DK2ML_OK;
    return gameplay_smart_budget_available;
#else
    return api->CreateSafeHook(advance,phase_budget_pre,NULL,NULL)==DK2ML_OK&&api->EnableHook(advance)==DK2ML_OK;
#endif
}
