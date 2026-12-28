/* Exact 114-B movement boundary. See private symbol-checks run 48769736395.
   AdvanceAlongPath's xmm2 is the native distance budget, BEFORE the function
   advances its index or wait state. Only the human movement caller is scaled;
   recursive AdvanceAlongPath calls and other callers retain native arguments. */
static bool protect_engaging=true;
static float friendly_core_radius=.10f,phasing_speed=50;
static const float core_min=0,phase_min=25,phase_max=75;
static uintptr_t phase_return;
static void *phase_humans;
static bool (*phase_is_moving)(const void *);
static bool (*phase_cmd_is_standing)(const void *);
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
#ifdef GT_SUPPRESSION_ENGAGEMENT
bool gameplay_active_suppression_target(const void *human,float target[3]);
#endif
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
    if(target&&target!=h&&phase_read(target+health_offset,&health,sizeof health)&&health>0) {
        aim.active=true;
        if(phase_read(target+origin_offset,&position,sizeof position)) {
            aim.x=(double)position.x-origin.x;aim.z=(double)position.z-origin.z;
        }
#ifdef GT_SUPPRESSION_ENGAGEMENT
    } else {
        float suppression_target[3];
        if(gameplay_active_suppression_target(h,suppression_target)) {
            aim.active=true;
            aim.x=(double)suppression_target[0]-origin.x;
            aim.z=(double)suppression_target[2]-origin.z;
        }
#endif
    }
    if(!aim.active)return aim;
    if(!isfinite(aim.x)||!isfinite(aim.z)||hypot(aim.x,aim.z)<1e-8) {
        memcpy(&position,h+PH_AIM+PH_AIM_NEXT,sizeof position);
        aim.x=position.x;aim.z=position.z;
    }
    return aim;
}
typedef struct { bool friendly; PhaseAim own,their; int priority; } PhasePairPolicy;
static PhasePairPolicy phase_pair_policy(const unsigned char *self,const unsigned char *other,
        Position start,Position origin,bool friendly,int priority) {
    PhasePairPolicy p={.friendly=friendly,.priority=priority};
    if(p.friendly&&protect_engaging){p.own=phase_aim(self,start);if(!p.own.active)p.their=phase_aim(other,origin);}
    return p;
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
static TrafficRoute phase_traffic_route(const unsigned char *human,Position origin) {
    TrafficRoute route={.point={origin},.count=1};
    int type;
    memcpy(&type,human+human_type_offset,4);
    if(type!=trooper_kind||phase_cmd_is_standing(human))return route;
    memcpy(&route.speed,human+PH_MOVE_SPEED,4);
    if(!isfinite(route.speed)||route.speed<=0)return route;
    for(unsigned i=1;i<TRAFFIC_SAMPLES;i++) {
        Position sample;
        if(!phase_predict_actor(human+waypoints_offset,origin,0,(float)(i*traffic_sample_spacing),&sample)||
           distance_xz(route.point[i-1],sample)<1e-5)break;
        route.point[route.count++]=sample;
    }
    return route;
}

static double phase_traffic_reach(void) {
    return 2*(TRAFFIC_SAMPLES-1)*traffic_sample_spacing+.22;
}

static int phase_traffic_priority(const unsigned char *self,const unsigned char *other,
                                  Position start,Position origin,Position *merge) {
    if(!leader_priority||!phase_cmd_is_standing||!server_slot||!*server_slot||
       distance_xz(start,origin)>phase_traffic_reach()||fabs(start.y-origin.y)>.8)return 0;
    unsigned a_owner,b_owner,aid,bid;
    memcpy(&a_owner,self+owner_mask_offset,4);memcpy(&b_owner,other+owner_mask_offset,4);
    if(!(a_owner&b_owner))return 0;
    memcpy(&aid,self+id_offset,4);memcpy(&bid,other+id_offset,4);
    // Canonical identity makes both movement and collision callbacks share one decision.
    bool first=aid<bid||(aid==bid&&(uintptr_t)self<(uintptr_t)other);
    const unsigned char *a=first?self:other,*b=first?other:self;
    unsigned low=first?aid:bid,high=first?bid:aid;
    Position pa=first?start:origin,pb=first?origin:start;
    TrafficPair *pair=&traffic_pairs[(low*131u+high)%1024];
    if(pair->a!=(uintptr_t)a||pair->b!=(uintptr_t)b||pair->aid!=low||pair->bid!=high)
        *pair=(TrafficPair){.a=(uintptr_t)a,.b=(uintptr_t)b,.aid=low,.bid=high};
    TrafficRoute routes[]={phase_traffic_route(a,pa),phase_traffic_route(b,pb)};
    int now;
    memcpy(&now,(const unsigned char *)*server_slot+game_time_offset,4);
    int role=traffic_priority(&pair->hold,routes,body_distance(),now);
    *merge=pair->hold.merge;
    return first?role:-role;
}

/* A movement sweep proves the caller requested a step. For its peer use
   the same command-standing gate as UpdateWaypointsMove, not IsMoving:
   a collision can report no motion while a move command is still active.
   Predict on the existing route without consuming any wait time. */
static bool phase_core_pair_moving(const unsigned char *self,const unsigned char *other,
                                  Position start,Position end,Position origin,bool friendly,double core) {
    if(!friendly||!phase_cmd_is_standing||distance_xz(start,end)<1e-8||
       !phase_contact(start,end,origin,core))return false;
    int a_type,b_type;
    memcpy(&a_type,self+human_type_offset,4);memcpy(&b_type,other+human_type_offset,4);
    if(a_type!=trooper_kind||b_type!=trooper_kind||
       phase_cmd_is_standing(self)||phase_cmd_is_standing(other))return false;
    float speed;Position peer_end;
    memcpy(&speed,other+PH_MOVE_SPEED,4);
    return phase_predict_actor(other+waypoints_offset,origin,0,speed,&peer_end)&&
           distance_xz(origin,peer_end)>=1e-8;
}
static PhaseResult phase_pair(const unsigned char *self,const unsigned char *other,
                              Position start,Position end,Position origin) {
    double outer=body_distance(),core=2.0*friendly_core_radius;
    if(!self||!other||self==other||!phase_contact(start,end,origin,outer))return PHASE_NORMAL;
    bool friendly=phase_friendly_actor(self)&&phase_friendly_actor(other);
    Position merge={0};
    int priority=friendly?phase_traffic_priority(self,other,start,origin,&merge):0;
    PhasePairPolicy p=phase_pair_policy(self,other,start,origin,friendly,priority);
    if(phase_friendly_separating(start,end,origin,p.friendly,escape,outer)||
       phase_leader_pass(start,end,p.friendly,protect_engaging,p.own,p.their,p.priority))
        return PHASE_NORMAL;
    if(traffic_yields(priority,start,end,origin,merge,outer))return PHASE_BLOCKED;
    bool moving=phase_core_pair_moving(self,other,start,end,origin,p.friendly,core);
    if(phase_core_pass(start,end,origin,p.friendly,protect_engaging,p.own,p.their,core,moving))
        return PHASE_SLOW;
    return phase_evaluate(start,end,origin,p.friendly,protect_engaging,p.own,p.their,p.priority,escape,
                          outer,core);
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
    if(!enabled||!r->stack||r->stack[0]!=phase_return)return DK2ML_CALL_ORIGINAL;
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
        double scan_reach=leader_priority?fmax(candidate_reach,phase_traffic_reach()):candidate_reach;
        double dx=fabs((double)origin.x-start.x),dz=fabs((double)origin.z-start.z);
        if(dx>scan_reach||dz>scan_reach)continue;
        bool friendly=phase_friendly_actor(self)&&phase_friendly_actor(other);
        Position merge={0};
        int priority=friendly?phase_traffic_priority(self,other,start,origin,&merge):0;
        if(priority<0&&!phase_friendly_separating(start,end,origin,friendly,escape,outer)&&
           traffic_yields(priority,start,end,origin,merge,outer)) {
            scale=0;
            break;
        }
        if(dx>candidate_reach||dz>candidate_reach)continue;
        bool stationary_contact=phase_contact(start,end,origin,outer);
        Position peer_end=origin;
        if(peer_valid)peer_valid=phase_peer_end(other,origin,dt,peer_budget,&peer_end);
        double fraction=peer_valid?phase_relative_fraction(start,end,origin,peer_end,outer):0;
        if(!stationary_contact&&fraction<=0)continue;
        PhasePairPolicy p=phase_pair_policy(self,other,start,origin,friendly,priority);
        double core=2.0*friendly_core_radius;
        bool moving=phase_core_pair_moving(self,other,start,end,origin,p.friendly,core);
        double pair_scale=phase_step_scale(start,end,origin,p.friendly,protect_engaging,p.own,p.their,
                          p.priority,escape,outer,core,configured,peer_valid,fraction,moving);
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
    if(!gameplay_is_115(api))return false;
    uintptr_t base=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-(0x1a67e0);
    void *advance=api->ResolveSymbol("Waypoints::AdvanceAlongPath");
    phase_humans=api->ResolveSymbol("Human_Server::typeList");
    static const unsigned char entry115[]={0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x70,0x8b,0x41,0x24};
    static const unsigned char call115[]={0xe8,0xc3,0x08,0xfc,0xff};
    unsigned char bytes[sizeof entry115];
    size_t entry_size=sizeof entry115;
    struct {const char *type,*field;int offset;} fields[]={
        {"Human_Server","m_isControlable",PH_CONTROL},{"Human_Server","m_pBrain",PH_BRAIN},
        {"AI::Brain","m_pOwner",PH_BRAIN_OWNER},{"AI::Brain","m_eBrainType",PH_BRAIN_TYPE},
        {"AI::BrainPlayer","m_currentTarget",PH_TARGET},{"AI::sFirearmTarget","pHuman",0},
        {"Human_Server","m_aimDirection",PH_AIM},{"DirectionInterpolator","next",PH_AIM_NEXT},
        {"Waypoints","m_waitTime",PH_WAIT},{"Waypoints","m_vParams",PH_PARAMS},
        {"LinkedList<Human_Server>","head",PH_LIST_HEAD},{"LinkedList<Human_Server>","next",PH_LIST_NEXT},
        {"LinkedList<Human_Server>","owner",PH_LIST_OWNER}
    };
    if((uintptr_t)advance!=base+(0x2a4bb0)||(uintptr_t)phase_humans!=base+(0x8bdbb8)||
       (uintptr_t)api->ResolveSymbol("Human_Server::OnHumanCollision")!=base+(0x2f9fa0)||
       waypoints_offset!=0x148||index_offset!=0x14||points_offset!=0x28||list_offset!=8||count_offset!=16||
       health_offset!=0x28||origin_offset!=0x6c||owner_mask_offset!=0x13c||human_type_offset!=0x138||
       api->GetTypeSize("Waypoints")!=88||
       !phase_read(advance,bytes,entry_size)||memcmp(bytes,entry115,entry_size)||
       !phase_read((void*)(base+(0x2e42e8)),bytes,sizeof call115)||memcmp(bytes,call115,sizeof call115))return false;
    for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)
        if(api->GetFieldOffset(fields[i].type,fields[i].field)!=fields[i].offset)return false;
    // Optional verified peer-intent binding. Keep the existing stationary-peer
    // policy if a symbol or field is unavailable rather than disabling phasing.
    void *moving=api->ResolveSymbol("Human_Server::IsMoving");
    if((uintptr_t)moving==base+(0x2e3ce0)&&
       api->GetFieldOffset("Human_Server","m_moveSpeed")==PH_MOVE_SPEED)
        phase_is_moving=(bool (*)(const void *))moving;
    else phase_is_moving=NULL;
    if(!phase_is_moving)api->Log("Solid Characters: peer movement unavailable; stationary-peer fallback active.");
    // Call the same standing check as the verified 1.16 movement routine.
    // Its exact rel32 call establishes the target and calling convention.
    // Do not require a stock callee entry: a live detour is valid here.
    const uintptr_t stand_call=base+0x2e42a1;
    static const unsigned char stand_call115[]={0xe8,0xaa,0x69,0x00,0x00};
    phase_cmd_is_standing=NULL;
    if(api->GetFieldOffset("Human_Server","m_moveSpeed")==PH_MOVE_SPEED&&
       phase_read((void*)stand_call,bytes,sizeof stand_call115)&&
       !memcmp(bytes,stand_call115,sizeof stand_call115)) {
        int32_t rel;
        memcpy(&rel,bytes+1,sizeof rel);
        phase_cmd_is_standing=(bool (*)(const void *))(stand_call+sizeof stand_call115+(intptr_t)rel);
    }
    phase_return=base+(0x2e42ed);
#ifdef GT_SMART_THROW_BUDGET
    gameplay_smart_budget_available=api->CreateSafeHook(advance,shared_budget_pre,NULL,NULL)==DK2ML_OK&&api->EnableHook(advance)==DK2ML_OK;
    return gameplay_smart_budget_available;
#else
    return api->CreateSafeHook(advance,phase_budget_pre,NULL,NULL)==DK2ML_OK&&api->EnableHook(advance)==DK2ML_OK;
#endif
}
