#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <math.h>
#include <stdlib.h>
#include <wchar.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "sliding.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"

DK2ML_PLUGIN_MANIFEST(3,"Solid Characters","0.11.0","Rake5000","",112);
static unsigned reasons[9];
static double sample_step,sample_goal,sample_nearest;
static unsigned sample_count;
static struct {unsigned calls,eligible,nearby,bad_goal,planned,held,clipped,walls,wall_reject,priority_lead,priority_follow,priority_no_route,priority_other_owner;} diag;
static ULONGLONG diag_next;
static const DK2ML_API *api;
static int health_offset,origin_offset;
static bool enabled=true,escape=true;
static bool sliding=true,was_b;
static bool leader_priority=true;
static bool civilian_phasing=true;
static float civilian_delay_ms=500;
static const float delay_min=0,delay_max=3000;
static int human_type_offset=-1;
static int64_t civilian_kind,trooper_kind;
static int owner_mask_offset=-1;
static void *human_list;
static void **server_slot;
static int head_offset,next_offset,owner_offset,id_offset,pathfinder_offset,mask_offset;
static int waypoints_offset,index_offset,points_offset,list_offset,count_offset;
static int actions_offset,action_list_offset,action_count_offset,triggered_offset,action_offset,action_index_offset;
static int game_time_offset;
static bool (*line_hits)(void *,uint64_t,uint64_t,unsigned);
static bool (*point_clear)(void *,uint64_t,unsigned);
static bool (*imgui_begin)(const char *,bool *,int);
static void (*imgui_end)(void),(*imgui_text)(const char *,...);
static int notice_flags,slider_type;
static bool (*imgui_checkbox)(const char *,bool *);
static bool (*imgui_small_button)(const char *);
static const float radius_min=.05f,radius_max=.45f;
static bool (*imgui_slider)(const char *,int,void *,const void *,const void *,const char *,int);
static ULONGLONG notice_until;
typedef struct {uintptr_t actor;unsigned id;Detour plan;bool rejoining,avoiding;int route_index;const Position *path;Position route_goal;} SlideMemory;
static SlideMemory slide_memory[512];
static wchar_t settings[MAX_PATH];
static void *pointer_at(const void *p,int offset) {void *v;memcpy(&v,(const char *)p+offset,sizeof v);return v;}
static uint64_t packed(float x,float z) {float v[2]={x,z};uint64_t bits;memcpy(&bits,v,sizeof bits);return bits;}
typedef struct {uintptr_t a,b;unsigned aid,bid;TrafficHold hold;} TrafficPair;
static TrafficPair traffic_pairs[1024];
static bool path_heading(const unsigned char *human,Position origin,double *x,double *z) {
    const unsigned char *wp=human+waypoints_offset,*points=wp+points_offset;
    int index,count;memcpy(&index,wp+index_offset,4);memcpy(&count,points+count_offset,4);
    const Position *locations=pointer_at(points,list_offset);
    if(!locations||index<0||index>=count)return false;
    bool found=false;
    for(int i=index;i<count&&i<index+16;i++) {
        *x=(double)locations[i].x-origin.x;*z=(double)locations[i].z-origin.z;
        if(hypot(*x,*z)>.01)found=true;
        if(hypot(*x,*z)>=.30)return true;
    }
    return found;
}
// +1: this moving teammate leads; -1: it follows. Never give rear priority
// over another owner/faction, a stationary person, or opposing traffic.
static int priority_for(const unsigned char *self,const unsigned char *other,Position start,Position end,Position other_pos) {
    if(!leader_priority||owner_mask_offset<0||!self||!other||!server_slot||!*server_slot)return 0;
    unsigned a_owner,b_owner,aid,bid;
    memcpy(&a_owner,self+owner_mask_offset,4);memcpy(&b_owner,other+owner_mask_offset,4);
    if(!(a_owner&b_owner)){diag.priority_other_owner++;return 0;}
    // Use local requested motion for the caller. The other trooper need
    // not have an active route: a rear waiting person must not pin the front man.
    double ax=(double)end.x-start.x,az=(double)end.z-start.z,bx=0,bz=0;
    if(hypot(ax,az)<.00001&&!path_heading(self,start,&ax,&az)){ax=0;az=0;}
    if(!path_heading(other,other_pos,&bx,&bz)){bx=0;bz=0;}
    if(hypot(ax,az)<.00001&&hypot(bx,bz)<.00001){diag.priority_no_route++;return 0;}
    memcpy(&aid,self+id_offset,4);memcpy(&bid,other+id_offset,4);
    // Canonical identity means both callback orders share one decision.
    bool first=aid<bid||(aid==bid&&(uintptr_t)self<(uintptr_t)other);
    const unsigned char *a=first?self:other,*b=first?other:self;
    unsigned low=first?aid:bid,high=first?bid:aid;
    Position pa=first?start:other_pos,pb=first?other_pos:start;
    double adx=first?ax:bx,adz=first?az:bz,bdx=first?bx:ax,bdz=first?bz:az;
    TrafficPair *pair=&traffic_pairs[(low*131u+high)%1024];
    if(pair->a!=(uintptr_t)a||pair->b!=(uintptr_t)b||pair->aid!=low||pair->bid!=high)
        *pair=(TrafficPair){.a=(uintptr_t)a,.b=(uintptr_t)b,.aid=low,.bid=high};
    int now;memcpy(&now,(const unsigned char *)*server_slot+game_time_offset,4);
    int role=traffic_priority(&pair->hold,pa,pb,adx,adz,bdx,bdz,now);
    if(!role&&distance_xz(pa,pb)<=body_distance()+.10) {
        double al=hypot(adx,adz),bl=hypot(bdx,bdz);
        double ux=(al>.00001?adx/al:0)+(bl>.00001?bdx/bl:0);
        double uz=(al>.00001?adz/al:0)+(bl>.00001?bdz/bl:0),ul=hypot(ux,uz);
        bool opposing=al>.00001&&bl>.00001&&(adx*bdx+adz*bdz)/(al*bl)<0;
        if(ul>.0001&&!opposing) {
            ux/=ul;uz/=ul;
            double along=(pb.x-pa.x)*ux+(pb.z-pa.z)*uz;
            if(fabs(along)<.08) {
                role=1;
                pair->hold=(TrafficHold){.role=role,.last_time=now,.axis_x=ux,.axis_z=uz};
            }
        }
    }
    int result=first?role:-role;
    if(result>0)diag.priority_lead++;else if(result<0)diag.priority_follow++;
    return result;
}
typedef struct {uintptr_t actor,other;unsigned aid,bid;CivilianWait wait;} CivilianPair;
static CivilianPair civilian_pairs[1024];
static bool can_phase_civilian(const unsigned char *self,const unsigned char *other,Position start,Position other_pos,bool blocked) {
    if(!civilian_phasing||human_type_offset<0||owner_mask_offset<0||!self||!other||!server_slot||!*server_slot)return false;
    int self_type,other_type;unsigned owner,aid,bid;
    memcpy(&self_type,self+human_type_offset,4);memcpy(&other_type,other+human_type_offset,4);memcpy(&owner,self+owner_mask_offset,4);
    if(self_type!=trooper_kind||other_type!=civilian_kind||!owner)return false;
    memcpy(&aid,self+id_offset,4);memcpy(&bid,other+id_offset,4);
    CivilianPair *pair=&civilian_pairs[(aid*131u+bid)%1024];
    if(pair->actor!=(uintptr_t)self||pair->other!=(uintptr_t)other||pair->aid!=aid||pair->bid!=bid)
        *pair=(CivilianPair){.actor=(uintptr_t)self,.other=(uintptr_t)other,.aid=aid,.bid=bid};
    int now;memcpy(&now,(const unsigned char *)*server_slot+game_time_offset,4);
    bool within_contact=fabs(start.y-other_pos.y)<.8&&distance_xz(start,other_pos)<=body_distance()+.20;
    return civilian_delay_ready(&pair->wait,now,civilian_delay_ms,within_contact,blocked);
}
typedef struct {uintptr_t actor;unsigned id,other;bool contact,blocked,released;int role;double wanted,separation;Position obstacle;ULONGLONG next_log;} DoorTrace;
static DoorTrace door_trace[512];
static DoorTrace *trace_for(const unsigned char *self) {
    unsigned id;memcpy(&id,self+id_offset,4);DoorTrace *trace=&door_trace[id%512];
    if(trace->actor!=(uintptr_t)self||trace->id!=id)*trace=(DoorTrace){.actor=(uintptr_t)self,.id=id};
    return trace;
}
static int actual_move_pre(DK2ML_Regs *regs,void *user) {
    (void)user;regs->scratch[0]=0;
    if(!enabled||human_type_offset<0)return DK2ML_CALL_ORIGINAL;
    const unsigned char *self=(void *)(uintptr_t)DK2ML_Arg(regs,0);if(!self)return DK2ML_CALL_ORIGINAL;
    int kind;memcpy(&kind,self+human_type_offset,4);if(kind!=trooper_kind)return DK2ML_CALL_ORIGINAL;
    Position pos;memcpy(&pos,self+origin_offset,sizeof pos);
    DoorTrace *trace=trace_for(self);trace->contact=false;trace->blocked=false;trace->released=false;trace->wanted=0;trace->other=0;trace->role=0;trace->separation=0;trace->obstacle=(Position){0};
    regs->scratch[0]=(uintptr_t)self;regs->scratch[1]=packed(pos.x,pos.z);
    return DK2ML_CALL_ORIGINAL;
}
static void actual_move_post(DK2ML_Regs *regs,void *user) {
    (void)user;if(!regs->scratch[0])return;
    const unsigned char *self=(void *)(uintptr_t)regs->scratch[0];DoorTrace *trace=trace_for(self);
    if(!api||!api->Log)return;
    Position after;memcpy(&after,self+origin_offset,sizeof after);float before[2];memcpy(before,&regs->scratch[1],sizeof before);
    double moved=hypot((double)after.x-before[0],(double)after.z-before[1]);
    double check_x=0,check_z=0;bool pending_route=path_heading(self,after,&check_x,&check_z);
    if((trace->blocked||(pending_route&&moved<.001))&&GetTickCount64()>=trace->next_log) {
        trace->next_log=GetTickCount64()+1000;
        double ax=0,az=0;bool route=path_heading(self,after,&ax,&az);
        api->Log("Doorway trace: actor=%u blocker=%u role=%d blocked=%d had_leader_release=%d wanted=%.5f actual_moved=%.5f separation=%.4f radius=%.3f at=(%.3f,%.3f) other=(%.3f,%.3f) route=%d heading=(%.3f,%.3f) avoidance=%d priority=%d",
            trace->id,trace->other,trace->role,trace->blocked,trace->released,trace->wanted,moved,trace->separation,character_radius,
            after.x,after.z,trace->obstacle.x,trace->obstacle.z,route,ax,az,sliding,leader_priority);
    }
}
static bool corridor_clear(Position start,Position end,void *pathfinder) {
    diag.walls++;
    unsigned mask;memcpy(&mask,(char *)pathfinder+mask_offset,sizeof mask);
    if(!mask)return false;
    double dx=(double)end.x-start.x,dz=(double)end.z-start.z,length=hypot(dx,dz);
    if(!(length>0))return false;
    float sx=(float)(-dz/length*character_radius),sz=(float)(dx/length*character_radius);
    for(int side=-1;side<=1;side++) {
        uint64_t a=packed(start.x+side*sx,start.z+side*sz),b=packed(end.x+side*sx,end.z+side*sz);
        if(!point_clear(pathfinder,a,mask)||!point_clear(pathfinder,b,mask)||line_hits(pathfinder,a,b,mask)){diag.wall_reject++;return false;}
    }
    return true;
}
static int movement_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    r->scratch[0]=0;diag.calls++;
    if(!enabled||!sliding||!escape)return DK2ML_CALL_ORIGINAL;
    diag.eligible++;
    const unsigned char *self=(void *)(uintptr_t)DK2ML_Arg(r,0);
    const Position *start=(void *)(uintptr_t)DK2ML_Arg(r,1);
    Position *end=(void *)(uintptr_t)DK2ML_Arg(r,3);
    if(!self||!start||!end||!server_slot||!*server_slot)return DK2ML_CALL_ORIGINAL;
    void *pathfinder=pointer_at(*server_slot,pathfinder_offset);
    if(!pathfinder)return DK2ML_CALL_ORIGINAL;
    Position obstacles[64];size_t count=0;
    void *head=pointer_at(human_list,head_offset),*node=pointer_at(human_list,next_offset);
    unsigned visited=0;
    for(;node&&node!=head&&visited<12000;visited++) {
        const unsigned char *other=pointer_at(node,owner_offset);
        node=pointer_at(node,next_offset);
        if(!other||other==self)continue;
        float health;memcpy(&health,other+health_offset,sizeof health);
        if(!(health>0))continue;
        Position pos;memcpy(&pos,other+origin_offset,sizeof pos);
        if(!isfinite(pos.x)||!isfinite(pos.y)||!isfinite(pos.z))continue;
        double dx=(double)pos.x-start->x,dz=(double)pos.z-start->z;
        if(fabs(pos.y-start->y)>.8||dx*dx+dz*dz>9)continue;
        bool approaching=distance_xz(*end,pos)<distance_xz(*start,pos);
        bool civilian_blocked=approaching&&distance_xz(*start,pos)<=body_distance()+.04;
        if(can_phase_civilian(self,other,*start,pos,civilian_blocked))continue;
        int traffic=priority_for(self,other,*start,*end,pos);
        if(traffic>0)continue;
        if(traffic<0) {
            // Queue behind the leader; do not plan a sidestep into its exit.
            if(distance_xz(*start,pos)<body_distance()+.12&&distance_xz(*end,pos)<distance_xz(*start,pos)) {
                *end=*start;return DK2ML_CALL_ORIGINAL;
            }
            continue;
        }
        if(count==64)return DK2ML_CALL_ORIGINAL;
        obstacles[count++]=pos;
    }
    if(visited==12000)return DK2ML_CALL_ORIGINAL;
    if(count)diag.nearby++;
    unsigned id;memcpy(&id,self+id_offset,sizeof id);
    SlideMemory *memory=&slide_memory[id%512];
    if(memory->actor!=(uintptr_t)self||memory->id!=id) *memory=(SlideMemory){.actor=(uintptr_t)self,.id=id};
    int game_time;memcpy(&game_time,(const unsigned char *)*server_slot+game_time_offset,sizeof game_time);
    if(game_time<memory->plan.now){memory->plan.side_until=0;memory->plan.progress_at=game_time;}
    memory->plan.now=game_time;
    double nearest=10000;for(size_t i=0;i<count;i++)nearest=fmin(nearest,distance_xz(*start,obstacles[i]));
    memory->avoiding=avoidance_latch(memory->avoiding,nearest);
    if(!memory->avoiding){memory->plan.active=false;memory->plan.side=0;memory->plan.side_until=0;}
    int old_side=memory->plan.side;
    const unsigned char *waypoints=self+waypoints_offset,*points=waypoints+points_offset;
    int index,point_count;memcpy(&index,waypoints+index_offset,sizeof index);memcpy(&point_count,points+count_offset,sizeof point_count);
    const Position *locations=pointer_at(points,list_offset);
    if(!locations||index<0||index>=point_count){diag.bad_goal++;memory->plan.active=false;return DK2ML_CALL_ORIGINAL;}
    // The native list contains dense interpolation points, not just user
    // waypoints. Look along it, stopping at the first untriggered action.
    int limit=point_count-1;
    const unsigned char *actions=self+actions_offset;
    int action_count;memcpy(&action_count,actions+action_count_offset,sizeof action_count);
    const void *const *action_list=pointer_at(actions,action_list_offset);
    if(action_count<0||action_count>12000)return DK2ML_CALL_ORIGINAL;
    for(int i=0;action_list&&i<action_count;i++) {
        const unsigned char *action=action_list[i];if(!action||action[triggered_offset])continue;
        int at;memcpy(&at,action+action_offset+action_index_offset,sizeof at);
        if(at>=index&&at<limit)limit=at;
    }
    if(memory->rejoining&&(memory->path!=locations||memory->route_index<index||memory->route_index>limit||
       distance_xz(locations[memory->route_index],memory->route_goal)>.05)) {
        memory->rejoining=false;memory->plan.active=false;
    }
    int goal_index=memory->rejoining?memory->route_index:clear_rejoin_index(*start,locations,index,limit,obstacles,count);
    Position goal;memcpy(&goal,locations+goal_index,sizeof goal);
    if(memory->rejoining&&distance_xz(*start,goal)<.025) {
        // Rejoin the original path beyond its bypassed interpolation points.
        // Never advance beyond an untriggered action waypoint.
        memcpy((unsigned char *)self+waypoints_offset+index_offset,&goal_index,sizeof goal_index);
        int *out_index=(void *)(uintptr_t)DK2ML_Arg(r,4);if(out_index)*out_index=goal_index;
        *end=*start;memory->rejoining=false;memory->plan.active=false;
        return DK2ML_CALL_ORIGINAL;
    }
    Position result;
    bool detour=memory->avoiding&&slide_step(*start,*end,goal,obstacles,count,&memory->plan,corridor_clear,pathfinder,&result);
    if(detour&&!memory->rejoining&&distance_xz(*start,result)>.00001) {
        memory->rejoining=true;memory->route_index=goal_index;memory->route_goal=goal;memory->path=locations;
    }
    if(!detour&&memory->rejoining) {
        double length=distance_xz(*start,goal),step=fmin(distance_xz(*start,*end),length);
        result=*start;
        if(length>.00001) {
            Position next={start->x+(float)((goal.x-start->x)/length*step),end->y,start->z+(float)((goal.z-start->z)/length*step)};
            if(segment_clear_radius(*start,next,obstacles,count,body_distance())&&corridor_clear(*start,next,pathfinder))result=next;
        }
        detour=true;
    }
    if(!detour||distance_xz(*start,result)<.00001) {
        Position forward=*end;
        if(memory->rejoining) {
            double length=distance_xz(*start,goal),step=fmin(distance_xz(*start,*end),length);
            if(length>.00001)forward=(Position){start->x+(float)((goal.x-start->x)/length*step),end->y,start->z+(float)((goal.z-start->z)/length*step)};
        }
        result=soft_step(*start,forward,obstacles,count,&memory->plan.side,!memory->rejoining,memory->plan.now<memory->plan.side_until,corridor_clear,pathfinder);
        if(memory->rejoining&&distance_xz(*start,result)<.00001&&segment_clear_radius(*start,*end,obstacles,count,body_distance())) {
            // The old native point remains a valid fallback when a direct
            // rejoin would cut into a wall. Resume it without a detour veto.
            result=*end;memory->rejoining=false;
        }
        memory->plan.active=false;
        detour=distance_xz(result,*end)>.000001||memory->rejoining;
        if(detour&&!memory->rejoining&&distance_xz(*start,result)>.00001) {
            memory->rejoining=true;memory->route_index=goal_index;memory->route_goal=goal;memory->path=locations;
        }
    }
    if(detour) {
        diag.planned++;if(distance_xz(*start,result)<.0001)diag.held++;
        *end=result;r->scratch[0]=(uintptr_t)end;r->scratch[1]=packed(result.x,result.z);
    }
    if(memory->avoiding&&memory->plan.side&&memory->plan.side!=old_side)memory->plan.side_until=memory->plan.now+400;
    if(memory->plan.reason>=0&&memory->plan.reason<9)reasons[memory->plan.reason]++;
    double sample=distance_xz(*start,*end);
    if(sample>.00001||sample_count==0) {
        sample_step=sample;sample_goal=distance_xz(*start,goal);sample_nearest=10000;sample_count=(unsigned)count;
        for(size_t i=0;i<count;i++)sample_nearest=fmin(sample_nearest,distance_xz(*start,obstacles[i]));
    }
    return DK2ML_CALL_ORIGINAL;
}
static void movement_post(DK2ML_Regs *r,void *user) {
    (void)user;
    if(r->scratch[0]) {
        const Position *end=(void *)(uintptr_t)r->scratch[0];float expected[2];memcpy(expected,&r->scratch[1],sizeof expected);
        if(hypot((double)end->x-expected[0],(double)end->z-expected[1])>.001)diag.clipped++;
    }
}
static void changed(const DK2ML_Option *,void *);
static void toggle_solid(void) {enabled=!enabled;memset(slide_memory,0,sizeof slide_memory);memset(traffic_pairs,0,sizeof traffic_pairs);memset(civilian_pairs,0,sizeof civilian_pairs);}
static void frame(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;
    if(GetTickCount64()>=diag_next) {
        diag_next=GetTickCount64()+3000;
        if(diag.calls)api->Log("Detour diagnostic: calls=%u eligible=%u nearby=%u invalid_waypoint=%u planned=%u waiting=%u native_clipped=%u corridor_checks=%u corridor_rejected=%u; enabled=%d avoidance=%d separation=%d",
            diag.calls,diag.eligible,diag.nearby,diag.bad_goal,diag.planned,diag.held,diag.clipped,diag.walls,diag.wall_reject,enabled,sliding,escape);
        if(diag.calls)api->Log("Detour reasons: invalid=%u zero_step=%u large_step=%u at_goal=%u no_blocker=%u occupied_goal=%u humans_reject=%u walls_reject=%u; sample step=%.6f goal_distance=%.4f nearest_human=%.4f nearby_count=%u",
            reasons[1],reasons[2],reasons[3],reasons[4],reasons[5],reasons[6],reasons[7],reasons[8],sample_step,sample_goal,sample_nearest,sample_count);
        if(diag.calls)api->Log("Traffic priority: enabled=%d leader_release=%u follower_yield=%u missing_route=%u different_owner=%u",leader_priority,diag.priority_lead,diag.priority_follow,diag.priority_no_route,diag.priority_other_owner);
        memset(&diag,0,sizeof diag);memset(reasons,0,sizeof reasons);sample_count=0;
    }
    bool down=(GetAsyncKeyState('B')&0x8000)!=0;
    if(slide_hotkey(down,(GetAsyncKeyState(VK_CONTROL)&0x8000)!=0,
        (GetAsyncKeyState(VK_SHIFT)&0x8000)!=0,(GetAsyncKeyState(VK_MENU)&0x8000)!=0,
        ((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000)!=0,
        api->IsGameFocused()!=0,api->IsGameMenuOpen()!=0,&was_b)) {
        toggle_solid();changed(NULL,NULL);notice_until=GetTickCount64()+1800;
        api->Log("Solid Characters: %s",enabled?"ON":"OFF");
    }
    if(GetTickCount64()<notice_until&&api->IsGameFocused()) {
        if(imgui_begin("Solid Characters##Rake5000SolidCharacters",NULL,notice_flags))
            imgui_text("Solid Characters: %s",enabled?"ON":"OFF");
        imgui_end();
    }
}

// A collision must not prevent recovery from initial penetration. The
// derivative of squared separation is twice this dot product. Nonnegative
// means the entire straight step stays as far away or moves farther away.
static bool separates(Position start,Position end,Position other) {
    double dx=(double)end.x-start.x,dz=(double)end.z-start.z;
    double rx=(double)start.x-other.x,rz=(double)start.z-other.z;
    return isfinite(dx)&&isfinite(dz)&&isfinite(rx)&&isfinite(rz)&&dx*rx+dz*rz>=0;
}
static int collision_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    if(!enabled)return DK2ML_CALL_ORIGINAL;
    const unsigned char *other=(void *)(uintptr_t)DK2ML_Arg(r,1);
    const Position *start=(void *)(uintptr_t)DK2ML_Arg(r,3);
    int *time=(void *)(uintptr_t)DK2ML_Arg(r,4);
    Position *end=(void *)(uintptr_t)DK2ML_Arg(r,5);
    if(!other||!start||!end||!time)return DK2ML_CALL_ORIGINAL;
    float health;memcpy(&health,other+health_offset,sizeof health);
    Position origin;memcpy(&origin,other+origin_offset,sizeof origin);
    const unsigned char *self=(void *)(uintptr_t)DK2ML_Arg(r,0);
    int traffic=health>0?priority_for(self,other,*start,*end,origin):0;
    bool contact=distance_xz(*start,origin)<body_distance()||!segment_clear_radius(*start,*end,&origin,1,body_distance());
    bool block=health>0 && traffic<=0 && contact && !(escape&&(separates(*start,*end,origin)||tolerant_escape(*start,*end,origin)));
    if(health>0&&can_phase_civilian(self,other,*start,origin,block))block=false;
    if(self&&health>0&&contact) {
        DoorTrace *trace=trace_for(self);trace->contact=true;trace->blocked=block;
        memcpy(&trace->other,other+id_offset,4);trace->role=traffic;trace->released|=traffic>0;
        trace->wanted=distance_xz(*start,*end);trace->separation=distance_xz(*start,origin);trace->obstacle=origin;
    }
    if(block) {
        // Match the native blocking response. DoCollisions subsequently clips
        // the destination to the sweep hit; do not alter positions directly.
        Position saved=*start;*end=saved;*time=(int)DK2ML_Arg(r,2);
    }
    r->rax=(r->rax&~UINT64_C(255))|(block?1:0);
    return DK2ML_SKIP_ORIGINAL;
}
static void changed(const DK2ML_Option *option,void *user) {
    (void)option;(void)user;
    character_radius=valid_radius(character_radius);
    civilian_delay_ms=isfinite(civilian_delay_ms)?fmaxf(0,fminf(3000,civilian_delay_ms)):500;
    memset(slide_memory,0,sizeof slide_memory);memset(traffic_pairs,0,sizeof traffic_pairs);memset(civilian_pairs,0,sizeof civilian_pairs);
    if(settings[0]) {
        wchar_t delay_text[32];swprintf(delay_text,32,L"%.0f",(double)civilian_delay_ms);
        WritePrivateProfileStringW(L"SolidCharacters",L"CivilianDelayMs",delay_text,settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"CivilianPhasing",civilian_phasing?L"1":L"0",settings);
        wchar_t radius_text[32];swprintf(radius_text,32,L"%.4f",(double)character_radius);
        WritePrivateProfileStringW(L"SolidCharacters",L"RadiusMeters",radius_text,settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"LeaderPriority",leader_priority?L"1":L"0",settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"Enabled",enabled?L"1":L"0",settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"AllowSeparation",escape?L"1":L"0",settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"Sliding",sliding?L"1":L"0",settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"SettingsVersion",L"4",settings);
    }
}
static void draw_module_settings(void) {
    r5k_settings_heading(api,imgui_text,"Solid Characters",false);
    if(imgui_checkbox("Solid Characters (Ctrl+B)",&enabled))changed(NULL,NULL);
    if(imgui_checkbox("Leader priority through turns",&leader_priority))changed(NULL,NULL);
    if(imgui_checkbox("Allow characters to move apart",&escape))changed(NULL,NULL);
    if(imgui_checkbox("Move around blocking characters",&sliding))changed(NULL,NULL);
    if(imgui_checkbox("Pass through blocking civilians after a delay",&civilian_phasing))changed(NULL,NULL);
    if(imgui_slider("Civilian delay",slider_type,&civilian_delay_ms,&delay_min,&delay_max,"%.0f ms",0))changed(NULL,NULL);
    imgui_text("Radius per character. Smaller values allow more overlap.");
    if(imgui_slider("Character radius",slider_type,&character_radius,&radius_min,&radius_max,"%.2f m",0))changed(NULL,NULL);
    imgui_text("Minimum centre distance: %.2f m",body_distance());
}
static void reset_module_settings(void){
 enabled=escape=sliding=leader_priority=civilian_phasing=true;
 character_radius=0.25f;civilian_delay_ms=500.0f;
 changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule settings_module={
 {sizeof(R5K_ResettableSettingsModule),"Solid Characters",draw_module_settings},reset_module_settings
};
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;api=loader;
    if(!api||api->apiVersion<3)return 1;
    void *target=api->ResolveSymbol("Human_Server::OnHumanCollision");
    void *movement=api->ResolveSymbol("Human_Server::DoCollisions");
    void *actual_move=api->ResolveSymbol("Human_Server::UpdateWaypointsMove");
    human_list=api->ResolveSymbol("Human_Server::typeList");
    server_slot=api->ResolveSymbol("g_pGameServer");
    line_hits=(bool (*)(void *,uint64_t,uint64_t,unsigned))api->ResolveSymbol("Pathfinder::LineHitsAny");
    point_clear=(bool (*)(void *,uint64_t,unsigned))api->ResolveSymbol("Pathfinder::IsPointClear");
    imgui_begin=(bool (*)(const char *,bool *,int))api->ResolveSymbol("ImGui::Begin");
    imgui_checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
    imgui_small_button=(bool (*)(const char *))api->ResolveSymbol("ImGui::SmallButton");
    imgui_slider=(bool (*)(const char *,int,void *,const void *,const void *,const char *,int))api->ResolveSymbol("ImGui::SliderScalar");
    imgui_end=(void (*)(void))api->ResolveSymbol("ImGui::End");
    imgui_text=(void (*)(const char *,...))api->ResolveSymbol("ImGui::Text");
    head_offset=api->GetFieldOffset("LinkedList<Human_Server>","head");
    next_offset=api->GetFieldOffset("LinkedList<Human_Server>","next");
    owner_offset=api->GetFieldOffset("LinkedList<Human_Server>","owner");
    human_type_offset=api->GetFieldOffset("Human_Server","m_humanType");
    if(human_type_offset<0||api->GetEnumValue("eHumanType","HUMAN_CIVILIAN",&civilian_kind)!=DK2ML_OK||
       api->GetEnumValue("eHumanType","HUMAN_GOODGUY",&trooper_kind)!=DK2ML_OK)return 2;
    owner_mask_offset=api->GetFieldOffset("Human_Server","m_ownerMask");
    id_offset=api->GetFieldOffset("Entity_Common","m_id");
    pathfinder_offset=api->GetFieldOffset("GameCommon","m_pPathfinder");
    mask_offset=api->GetFieldOffset("Pathfinder","m_blockMask");
    game_time_offset=api->GetFieldOffset("GameCommon","m_gameTime");
    waypoints_offset=api->GetFieldOffset("Human_Server","m_waypoints");
    index_offset=api->GetFieldOffset("Waypoints","m_iCurrentIndex");
    points_offset=api->GetFieldOffset("Waypoints","m_vPoints");
    list_offset=api->GetFieldOffset("List<Vector3>","m_list");
    count_offset=api->GetFieldOffset("List<Vector3>","m_elements");
    actions_offset=api->GetFieldOffset("Human_Server","m_actionWaypoints");
    action_list_offset=api->GetFieldOffset("List<ActionWP_Server *>","m_list");
    action_count_offset=api->GetFieldOffset("List<ActionWP_Server *>","m_elements");
    triggered_offset=api->GetFieldOffset("ActionWP_Server","m_alreadyTriggered");
    action_offset=api->GetFieldOffset("ActionWP_Server","m_action");
    action_index_offset=api->GetFieldOffset("sActionWP","wpIndex");
    health_offset=api->GetFieldOffset("Entity_Common","m_health");
    origin_offset=api->GetFieldOffset("Entity_Common","m_origin");
    if(!target||health_offset<0||origin_offset<0||api->GetTypeSize("Vector3")!=sizeof(Position))return 2;
    if(!actual_move||owner_mask_offset<0||!movement||!human_list||!server_slot||!line_hits||!point_clear||!imgui_begin||!imgui_end||!imgui_text||
       head_offset<0||next_offset<0||owner_offset<0||id_offset<0||pathfinder_offset<0||mask_offset<0||
       waypoints_offset<0||index_offset<0||points_offset<0||list_offset<0||count_offset<0||
       actions_offset<0||action_list_offset<0||action_count_offset<0||triggered_offset<0||action_offset<0||action_index_offset<0||game_time_offset<0)return 2;
    int64_t data_type;
    if(!imgui_checkbox||!imgui_small_button||!imgui_slider||api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&data_type)!=DK2ML_OK)return 2;
    slider_type=(int)data_type;
    const char *flags[]={"ImGuiWindowFlags_NoDecoration","ImGuiWindowFlags_AlwaysAutoResize",
        "ImGuiWindowFlags_NoSavedSettings","ImGuiWindowFlags_NoInputs",
        "ImGuiWindowFlags_NoFocusOnAppearing","ImGuiWindowFlags_NoBringToFrontOnFocus"};
    for(unsigned i=0;i<sizeof flags/sizeof flags[0];i++) {
        int64_t value;if(api->GetEnumValue("ImGuiWindowFlags_",flags[i],&value)!=DK2ML_OK)return 2;
        notice_flags|=(int)value;
    }
    const wchar_t *dir=api->GetConfigDir();
    if(dir&&dir[0]&&wcslen(dir)+wcslen(L"settings.ini")<MAX_PATH) {
        wcscpy(settings,dir);wcscat(settings,L"settings.ini");
        wchar_t radius_text[64];
        GetPrivateProfileStringW(L"SolidCharacters",L"RadiusMeters",L"0.25",radius_text,64,settings);
        wchar_t *radius_end;double radius_value=wcstod(radius_text,&radius_end);
        character_radius=valid_radius(radius_end==radius_text?.25f:(float)radius_value);
        civilian_phasing=GetPrivateProfileIntW(L"SolidCharacters",L"CivilianPhasing",1,settings)!=0;
        civilian_delay_ms=(float)GetPrivateProfileIntW(L"SolidCharacters",L"CivilianDelayMs",500,settings);
        civilian_delay_ms=fmaxf(0,fminf(3000,civilian_delay_ms));
        leader_priority=GetPrivateProfileIntW(L"SolidCharacters",L"LeaderPriority",1,settings)!=0;
        enabled=GetPrivateProfileIntW(L"SolidCharacters",L"Enabled",1,settings)!=0;
        escape=GetPrivateProfileIntW(L"SolidCharacters",L"AllowSeparation",1,settings)!=0;
        sliding=GetPrivateProfileIntW(L"SolidCharacters",L"SettingsVersion",0,settings)<4?true:
            GetPrivateProfileIntW(L"SolidCharacters",L"Sliding",1,settings)!=0;
    }
    DK2ML_Option option={0};option.structSize=sizeof option;
    option.type=DK2ML_OPTION_HEADER;option.label="Solid Characters";
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    if(api->PublishInterface("Rake5000.Settings.SolidCharacters",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 3;
    option.type=DK2ML_OPTION_BOOL;option.label="Solid Characters (Ctrl+B)";
    option.tooltip="Living characters block movement. Narrow paths may jam. All co-op players need matching mod settings; multiplayer is untested.";
    option.value=&enabled;option.onChange=changed;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.label="Leader priority through turns";option.tooltip="Front-to-back queue: front trooper clears rear contacts; order stays fixed until they separate. Walls and opposing traffic still block.";option.value=&leader_priority;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.label="Allow characters to move apart";
    option.tooltip="Recommended: allows separating or sideways movement so overlapping characters can escape.";
    option.value=&escape;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.label="Move around blocking characters";
    option.tooltip="Steer locally toward the next waypoint. Needs solid collision and separation enabled. Tight spaces can still block movement.";
    option.value=&sliding;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.label="Pass through blocking civilians after a delay";option.tooltip="After continuous civilian contact, allow this trooper to pass that civilian. Uses game time, not pause time. Other characters and walls retain collision.";option.value=&civilian_phasing;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.type=DK2ML_OPTION_FLOAT;option.label="Civilian pass-through delay (ms)";option.value=&civilian_delay_ms;
    option.min=delay_min;option.max=delay_max;option.format="%.0f ms";
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.type=DK2ML_OPTION_FLOAT;option.label="Character radius (metres)";
    option.tooltip="Live setting: smaller radius allows more overlap. Applies during the current mission. Also available through SOLID in the mission Escape menu.";
    option.value=&character_radius;option.min=radius_min;option.max=radius_max;option.format="%.2f m";
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    if(api->CreateSafeHook(target,collision_pre,NULL,NULL)!=DK2ML_OK||api->EnableHook(target)!=DK2ML_OK)return 4;
    if(api->CreateSafeHook(movement,movement_pre,movement_post,NULL)!=DK2ML_OK||api->EnableHook(movement)!=DK2ML_OK||
       api->Subscribe(DK2ML_EVENT_FRAME,frame,NULL)!=DK2ML_OK)return 4;
    if(api->CreateSafeHook(actual_move,actual_move_pre,actual_move_post,NULL)!=DK2ML_OK||api->EnableHook(actual_move)!=DK2ML_OK)return 4;
    api->Log("Solid Characters v0.11.0 by Rake5000 ready; enabled=%d separation=%d avoidance=%d; Ctrl+B toggles Solid Characters; live radius setting is in Rake5000 Modules",enabled,escape,sliding);
    changed(NULL,NULL);
    return 0;
}
