/* Moving hand throws for Gameplay Tweaks. Author: Rake5000. */
#include <windows.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>
#include <wchar.h>
#include <stdio.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "waypoint_movement.h"
#define GT_CAPTURE_BRIDGE 1
#include "hotkeys.h"
/* Defined here so the standalone moving-throws regression also links. */
GT_Hotkey *gt_active_capture;
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
#include "smart_throws.h"

enum { ACTION_THROW=23, ACTION_SPRINT=8, STAND=1, CROUCH=0x20, SPRINT=0x40 };
enum { START_FROM_RUN=1, START_STATIONARY=2, START_ANGLED=4, START_NO_MOVEMENT=8, START_WAIT=16, START_SMART=32 };
typedef SmartVec Vec3;
typedef enum ThrowGeometry { THROW_INVALID, THROW_REGULAR, THROW_ANGLED } ThrowGeometry;
typedef struct Throw {
    uintptr_t human, action, item;
    uint32_t human_id, action_id, first_command, end_command;
    uint32_t slot, initial_count;
    Vec3 initial_position, windup_position;
    bool resume_running, windup_seen, released, stationary_start, late_walk_started, deferred_run;
    bool angled, movement_allowed, wait_for_detonation;
    bool smart, smart_held, smart_params_logged;
    unsigned smart_trials, smart_steps, smart_caps, smart_reason, smart_updates;
    uint64_t smart_ticks, smart_peak_ticks;
    unsigned trace_gate, trace_checks, trace_allowed;
    bool trace_command_seen;
    unsigned trace_liveness, trace_finish, trace_observations;
    uint32_t trace_path_length, trace_head, trace_tail, trace_action_state;
    bool trace_path_available, trace_item_match;
} Throw;

static const DK2ML_API *api;
static uintptr_t image;
static const uintptr_t *server_slot, *run_client_slot, *run_potential_slot;
static uintptr_t run_waypoint_type;
/* Optional native action enum; zero means retain the old boundary policy. */
static uint32_t crouch_toggle_action;
static void (*refresh_waypoint_visuals)(void *);
extern bool gameplay_hvt_local_session(void);
extern uint32_t gameplay_reload_completed_run(uintptr_t human,uintptr_t waypoint_type);
static uintptr_t grenade_launch_return;
static bool inline_clip_names;
static int clip_mask_offset=0x18, clip_additive_offset=0x50;
static uintptr_t grenade_target_type;
static uintptr_t human_type, action_server_type;
static bool (*checkbox)(const char *,bool *);
static void (*throw_begin_disabled)(bool),(*throw_end_disabled)(void);
static bool (*throw_combo_array)(const char *,int *,const char *const *,int,int);
static bool (*throw_combo_legacy)(const char *,int *,bool (*)(void *,int,const char **),void *,int,int);
static bool (*slider)(const char *,int,void *,const void *,const void *,const char *,int);
static int float_type;
static float precise_distance=3.0f, max_miss=1.2f;
static const float zero=0.0f, range_limit=20.0f, miss_limit=5.0f;
enum { THROW_MODE_STATIONARY, THROW_MODE_MOVING, THROW_MODE_SMART };
static bool enabled=true, verbose_trace=false;
static int throw_mode=THROW_MODE_SMART;
static const char *const throw_modes[]={"Stationary","Moving","Smart"};
bool gameplay_smart_budget_available;
static bool smart_native_available;
static bool wait_for_detonation=false;
static GT_Hotkey throw_hotkey={.key='F',.modifiers=GT_ALT,.default_key='F',.default_modifiers=GT_ALT};
extern void gameplay_contact_toggle_notice(const char *message);
static wchar_t config[MAX_PATH];
static Throw throws[64];
/* A collision can replace the active running waypoint before the throw starts. */
static _Thread_local uintptr_t entering_from_run;
static _Thread_local uintptr_t entering_from_movement;
static _Thread_local uintptr_t moving_throw_client;
extern uint32_t gameplay_suppression_trace_action(uintptr_t human,uintptr_t action_type);
static uintptr_t (*load_fire_model)(const char *);
static _Thread_local uintptr_t suppression_client;

#define U(p,o) (*(uint32_t *)((p)+(o)))
#define P(p,o) (*(uintptr_t *)((p)+(o)))
#define V(p,o) (*(Vec3 *)((p)+(o)))

static uintptr_t command(uintptr_t human,uint32_t index) {
    return human+0x318+(index&31)*0x78;
}

static uintptr_t find_entity(uint32_t id) {
    uintptr_t server=server_slot?*server_slot:0;
    return server && id && id<12000 ? P(server,0x2e8+(uintptr_t)id*8) : 0;
}

static bool entity_type_is(uintptr_t entity,uintptr_t type) {
    return entity && type && P(entity,0) && P(P(entity,0),8)==type;
}

static uintptr_t find_human(uint32_t id) {
    uintptr_t entity=find_entity(id);
    return entity_type_is(entity,human_type) && U(entity,0x10)==id ? entity : 0;
}

/* Keep the exact existing liveness policy and short-circuit order.
   Never read a saved entity pointer after its pool identity fails. */
typedef enum ThrowLife {
    LIFE_EMPTY, LIFE_LIVE, LIFE_HUMAN, LIFE_ACTION, LIFE_OWNER, LIFE_TYPE, LIFE_FLAGS
} ThrowLife;

static ThrowLife throw_life(const Throw *t) {
    if(!t->human) return LIFE_EMPTY;
    if(find_human(t->human_id)!=t->human) return LIFE_HUMAN;
    if(find_entity(t->action_id)!=t->action || !entity_type_is(t->action,action_server_type) ||
       U(t->action,0x10)!=t->action_id) return LIFE_ACTION;
    if(U(t->action,0x16c)!=t->human_id) return LIFE_OWNER;
    if(U(t->action,0x13c)!=ACTION_THROW) return LIFE_TYPE;
    if((U(t->action,0x170)&3)!=2) return LIFE_FLAGS;
    return LIFE_LIVE;
}

static bool action_live(const Throw *t) { return throw_life(t)==LIFE_LIVE; }

#define THROW_TRACE(...) do { if(verbose_trace && api && api->Log) api->Log("Moving Throws trace: " __VA_ARGS__); } while(0)

static const char *life_name(ThrowLife life) {
    static const char *const names[]={"empty","live","human identity changed","action identity changed",
                                     "owner changed","action type changed","action flags changed"};
    return names[life];
}

static void trace_life(Throw *t,ThrowLife life,const char *site) {
    if(!t->human || t->trace_liveness==(unsigned)life) return;
    t->trace_liveness=(unsigned)life;
    THROW_TRACE("lifecycle action=%u human=%u site=%s state=%s released=%d checks=%u allowed=%u",
                t->action_id,t->human_id,site,life_name(life),t->released,t->trace_checks,t->trace_allowed);
    if(life==LIFE_OWNER || life==LIFE_TYPE || life==LIFE_FLAGS)
        THROW_TRACE("lifecycle native action=%u owner=%u type=%u flags=0x%x state=%u sync=%u",
                    t->action_id,U(t->action,0x16c),U(t->action,0x13c),U(t->action,0x170),
                    U(t->action,0x188),U(t->action,0x174));
}

/* Observe tracked throws by owner independently of find_throw and the
   movement callback. Only log changes, not individual simulation ticks. */
static void trace_observe(Throw *t,const char *site) {
    if(!verbose_trace || !api || !api->Log || !t->human) return;
    ThrowLife life=throw_life(t);
    trace_life(t,life,site);
    if(life==LIFE_HUMAN) return;
    uintptr_t h=t->human;
    uint32_t index=U(h,0x15c), length=U(h,0x180);
    uint32_t head=U(h,0x121c), tail=U(h,0x1218);
    bool available=index<length, item_match=P(h,0x1398)==t->item;
    uint32_t state=life==LIFE_ACTION?UINT32_MAX:U(t->action,0x188);
    if(t->trace_observations++ && t->trace_path_length==length &&
       t->trace_path_available==available && t->trace_head==head &&
       t->trace_tail==tail && t->trace_action_state==state && t->trace_item_match==item_match) return;
    t->trace_path_length=length;t->trace_path_available=available;
    t->trace_head=head;t->trace_tail=tail;t->trace_action_state=state;t->trace_item_match=item_match;
    Vec3 pos=V(h,0x6c);
    uint32_t count=U(h,0x1538);
    uintptr_t list=P(h,0x1530);
    /* Compare the list head without dereferencing an unverified action. */
    bool first_matches=list && count && count<=256 && P(list,0)==t->action;
    THROW_TRACE("observe action=%u human=%u site=%s life=%s state=%u path=%u/%u queue=%u/%u flags=0x%x actions=%u first_match=%d item_match=%d displacement=%.3f checks=%u allowed=%u released=%d",
                t->action_id,t->human_id,site,life_name(life),state,index,length,head,tail,U(h,0x1fc),
                count,first_matches,item_match,hypotf(pos.x-t->initial_position.x,pos.z-t->initial_position.z),
                t->trace_checks,t->trace_allowed,t->released);
}

static Throw *find_throw(uintptr_t human) {
    for(unsigned i=0;i<64;i++) if(throws[i].human==human && human) {
        ThrowLife life=throw_life(&throws[i]);
        trace_life(&throws[i],life,"lookup");
        if(life==LIFE_LIVE) return &throws[i];
    }
    return NULL;
}

static bool ordinary_target(uint32_t id) {
    if(!id) return true;
    uintptr_t target=find_entity(id);
    return target && grenade_target_type && P(P(target,0),8)==grenade_target_type;
}

static ThrowGeometry throw_geometry(Vec3 pos,Vec3 origin,Vec3 target) {
    /* The native action stores its launch origin separately from the
       planned trooper position. Keep the existing corner classification,
       but distinguish a valid lateral offset from invalid geometry. */
    float ax=origin.x-pos.x, az=origin.z-pos.z;
    float bx=target.x-pos.x, bz=target.z-pos.z;
    float origin_distance=hypotf(ax,az), target_distance=hypotf(bx,bz);
    if(!isfinite(origin_distance) || !isfinite(target_distance) || target_distance<=0.001f)
        return THROW_INVALID;
    if(origin_distance>0.001f && (ax*bx+az*bz)/(origin_distance*target_distance)<0.64999998f)
        return THROW_ANGLED;
    return THROW_REGULAR;
}

/* Grenade Throw Inaccuracy retains its existing corner exclusion.
   Movement eligibility is separate. */
static const char *geometry_exclusion(Vec3 pos,Vec3 origin,Vec3 target) {
    ThrowGeometry geometry=throw_geometry(pos,origin,target);
    return geometry==THROW_INVALID?"invalid throw geometry":
           geometry==THROW_ANGLED?"corner throw geometry":NULL;
}

static bool moving_geometry_enabled(ThrowGeometry geometry) {
    return enabled && geometry!=THROW_INVALID && throw_mode!=THROW_MODE_STATIONARY;
}
static bool smart_geometry(ThrowGeometry geometry) {
    return geometry!=THROW_INVALID && throw_mode==THROW_MODE_SMART;
}

static const char *throw_exclusion(uintptr_t h,uintptr_t a) {
    if(!h || U(a,0x13c)!=ACTION_THROW || U(h,0x138)!=0) return "not a friendly hand throw";
    if(U(a,0x174)!=0 || (U(a,0x170)&7)!=2) return "synchronized or inactive action";
    if(!ordinary_target(U(a,0x140))) return "special throw target";
    if(U(h,0x1230)!=0) return "mounted unit";
    return throw_geometry(V(a,0x178),V(a,0x144),V(a,0x150))==THROW_INVALID?
           "invalid throw geometry":NULL;
}

static int collision_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    r->scratch[0]=entering_from_run;
    r->scratch[1]=entering_from_movement;
    entering_from_run=0;
    entering_from_movement=0;
    uintptr_t h=r->rcx,a=r->rdx;
    if(enabled && h && a && U(a,0x13c)==ACTION_THROW) {
        uint32_t flags=U(h,0x1fc);
        if(!(flags&STAND)) entering_from_movement=a;
        if((flags&SPRINT) && U(h,0x204)==70 && U(h,0x208)==0) entering_from_run=a;
    }
    return DK2ML_CALL_ORIGINAL;
}
static void collision_post(DK2ML_Regs *r,void *user) {
    (void)user;
    entering_from_run=r->scratch[0];
    entering_from_movement=r->scratch[1];
}

static bool queued_gait_change_for(uintptr_t h,uintptr_t next) {
    if(!next || U(next,0x16c)!=U(h,0x10) || U(next,0x174)!=0 ||
       (U(next,0x170)&3)) return false;
    uint32_t action=U(next,0x13c);
    return action==ACTION_SPRINT || (crouch_toggle_action && action==crouch_toggle_action);
}

static uintptr_t next_pending_action(uintptr_t h,uintptr_t active) {
    uintptr_t list=P(h,0x1530);
    uint32_t count=U(h,0x1538);
    if(!list || count<2 || count>256 || P(list,0)!=active) return 0;
    for(uint32_t i=1;i<count;i++) {
        uintptr_t next=P(list,i*8);
        if(next && !(U(next,0x170)&1)) return next;
    }
    return 0;
}

static int begin_throw(DK2ML_Regs *r,bool collision_start) {
    uintptr_t a=r->rcx;
    r->scratch[0]=0;
    // The master switch restores all native movement and fuse-wait behavior
    // for new throws. Already tracked actions keep their latched policy.
    if(U(a,0x13c)!=ACTION_THROW || U(a,0x188)!=0) return DK2ML_CALL_ORIGINAL;
    if(!enabled) {
        THROW_TRACE("start action=%u human=%u native: master disabled",U(a,0x10),U(a,0x16c));
        return DK2ML_CALL_ORIGINAL;
    }
    uintptr_t h=find_human(U(a,0x16c));
    const char *exclusion=throw_exclusion(h,a);
    if(exclusion) {
        if(!h || U(h,0x138)==0)
            THROW_TRACE("start action=%u human=%u native: %s",U(a,0x10),U(a,0x16c),exclusion);
        return DK2ML_CALL_ORIGINAL;
    }
    if(U(h,0x1218)!=U(h,0x121c)) {
        THROW_TRACE("start action=%u human=%u native: busy queue head=%u tail=%u",
                    U(a,0x10),U(h,0x10),U(h,0x121c),U(h,0x1218));
        return DK2ML_CALL_ORIGINAL;
    }
    ThrowGeometry geometry=throw_geometry(V(a,0x178),V(a,0x144),V(a,0x150));
    bool smart=smart_geometry(geometry);
    bool allow_movement=moving_geometry_enabled(geometry) &&
                        (!smart || (smart_native_available && gameplay_smart_budget_available && gameplay_hvt_local_session()));
    bool stationary_start=false;
    if(allow_movement) {
        bool standing=(U(h,0x1fc)&STAND)!=0;
        bool has_path=U(h,0x15c)<U(h,0x180);
        bool started_while_moving=collision_start && entering_from_movement==a;
        /* A throw can start at rest with an ordinary route already queued,
           or acquire a route later. Neither case requires a Run waypoint.
           Collision can report movement even when the path is exhausted.
           Keep the stationary launch origin and let the per-update path,
           queue ownership and pending-action guards decide when to walk. */
        stationary_start=!has_path || (standing && !started_while_moving);
    }
    THROW_TRACE("start action=%u human=%u geometry=%u mode=%d allow=%d stationary=%d wait=%d collision=%d from_move=%d from_run=%d flags=0x%x path=%u/%u",
                U(a,0x10),U(h,0x10),(unsigned)geometry,throw_mode,allow_movement,
                stationary_start,wait_for_detonation,collision_start,entering_from_movement==a,
                entering_from_run==a,U(h,0x1fc),U(h,0x15c),U(h,0x180));
    // With both modifications off, leave the entire action native.
    if(!allow_movement && wait_for_detonation)return DK2ML_CALL_ORIGINAL;
    // A stationary throw may still need tracking solely to bypass fuse waiting.
    // Latch both policies for the lifetime of the action.
    r->scratch[0]=h;
    r->scratch[1]=a;
    r->scratch[2]=U(h,0x1218);
    r->scratch[3]=((allow_movement && entering_from_run==a)?START_FROM_RUN:0) |
                  ((stationary_start || !allow_movement)?START_STATIONARY:0) |
                  (geometry==THROW_ANGLED?START_ANGLED:0) |
                  (!allow_movement?START_NO_MOVEMENT:0) |
                  (wait_for_detonation?START_WAIT:0) |
                  (smart && allow_movement?START_SMART:0);
    return DK2ML_CALL_ORIGINAL;
}

static int action_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    return begin_throw(r,false);
}

static void action_post(DK2ML_Regs *r,void *user) {
    (void)user;
    uintptr_t h=r->scratch[0],a=r->scratch[1];
    if(!h) return;
    if(U(a,0x188)!=1) {
        THROW_TRACE("track action=%u rejected: native state=%u",U(a,0x10),U(a,0x188));
        return;
    }
    uint32_t first=(uint32_t)r->scratch[2],tail=U(h,0x1218);
    bool angled=(r->scratch[3]&START_ANGLED)!=0;
    if(tail-first!=5 || U(h,0x121c)!=first ||
       U(command(h,first),0)!=17 || U(command(h,first+1),0)!=0 ||
       U(command(h,first+2),0)!=2 || U(command(h,first+3),0)!=0 ||
       U(command(h,first+4),0)!=17) {
        /* Do not assume a special native sequence is interchangeable. */
        THROW_TRACE("track action=%u rejected: unsupported queue count=%u head_delta=%u types=%u/%u/%u/%u/%u",
                     U(a,0x10),tail-first,U(h,0x121c)-first,
                     U(command(h,first),0),U(command(h,first+1),0),
                     U(command(h,first+2),0),U(command(h,first+3),0),
                     U(command(h,first+4),0));
        return;
    }
    uint32_t slot=U(command(h,first+2),0x58);
    if(slot>=27) {
        THROW_TRACE("track action=%u rejected: slot=%u",U(a,0x10),slot);
        return;
    }
    uintptr_t item=P(h,0x12c0+slot*8);
    if(!item || !U(item,0x3c)) {
        THROW_TRACE("track action=%u rejected: missing or empty item slot=%u",U(a,0x10),slot);
        return;
    }
    for(unsigned i=0;i<64;i++) if(!action_live(&throws[i])) {
        if(throws[i].human) {
            trace_observe(&throws[i],"reuse");
            THROW_TRACE("discard action=%u human=%u reason=slot reuse replacement=%u released=%d",
                        throws[i].action_id,throws[i].human_id,U(a,0x10),throws[i].released);
        }
        throws[i]=(Throw){.human=h,.action=a,.item=item,.human_id=U(h,0x10),
            .action_id=U(a,0x10),.first_command=first,.end_command=tail,
            .slot=slot,.initial_count=U(item,0x3c),
            .initial_position=V(h,0x6c),
            .resume_running=(r->scratch[3]&START_FROM_RUN)!=0,
            .stationary_start=(r->scratch[3]&START_STATIONARY)!=0,.angled=angled,
            .movement_allowed=(r->scratch[3]&START_NO_MOVEMENT)==0,
            .wait_for_detonation=(r->scratch[3]&START_WAIT)!=0,
            .smart=(r->scratch[3]&START_SMART)!=0};
        THROW_TRACE("track action=%u human=%u first=%u end=%u slot=%u",
                    U(a,0x10),U(h,0x10),first,tail,slot);
        trace_observe(&throws[i],"track");
        return;
    }
    THROW_TRACE("track action=%u rejected: tracking table full",U(a,0x10));
}

static bool own_queue(const Throw *t) {
    uint32_t head=U(t->human,0x121c);
    return U(t->human,0x1218)==t->end_command &&
           head-t->first_command < t->end_command-t->first_command;
}

static bool room_before_next_action(const Throw *t) {
    uintptr_t h=t->human,list=P(h,0x1530);
    uint32_t count=U(h,0x1538), index=U(h,0x15c);
    if(!list || !count || count>256 || P(list,0)!=t->action) return false;
    bool first_pending=true;
    for(uint32_t i=1;i<count;i++) {
        uintptr_t next=P(list,i*8);
        if(!next) continue;
        if(!entity_type_is(next,action_server_type)) return false;
        if(U(next,0x170)&1) continue;
        /* Native collision cannot start a second action behind an active
           throw. The first plain gait change (Run or Crouch Toggle) can
           remain queued while the trooper moves in the current stance.
           Do not exempt any subsequent or synchronized action. */
        bool late_gait=first_pending && queued_gait_change_for(h,next);
        first_pending=false;
        if(!late_gait && U(next,0x184)<=index+1) return false;
    }
    return true;
}

typedef enum ThrowWalkGate {
    WALK_UNSEEN, WALK_ALLOWED, WALK_NO_TRACK, WALK_DISABLED, WALK_SYNC,
    WALK_QUEUE, WALK_NO_PATH, WALK_NEXT_ACTION
} ThrowWalkGate;

static ThrowWalkGate throw_walk_gate(const Throw *t) {
    /* Same short-circuit order as the movement eligibility policy. */
    if(!t) return WALK_NO_TRACK;
    if(!t->movement_allowed) return WALK_DISABLED;
    if(U(t->action,0x174)!=0) return WALK_SYNC;
    if(!own_queue(t)) return WALK_QUEUE;
    if(U(t->human,0x15c)>=U(t->human,0x180)) return WALK_NO_PATH;
    if(!room_before_next_action(t)) return WALK_NEXT_ACTION;
    return WALK_ALLOWED;
}

static bool can_walk_during_throw(const Throw *t) {
    return throw_walk_gate(t)==WALK_ALLOWED && (!t->smart || t->released || !t->smart_held);
}

static void trace_walk_gate(Throw *t,ThrowWalkGate gate) {
    static const char *const names[]={"unseen","allowed","untracked","geometry disabled",
                                    "synchronized","queue changed","path exhausted","next action boundary"};
    t->trace_checks++;
    if(gate==WALK_ALLOWED) t->trace_allowed++;
    if(t->trace_gate==(unsigned)gate) return;
    t->trace_gate=(unsigned)gate;
    if(!verbose_trace)return;
    uintptr_t h=t->human;
    uintptr_t next=next_pending_action(h,t->action);
    THROW_TRACE("walk action=%u human=%u gate=%s flags=0x%x path=%u/%u queue=%u/%u expected=%u/%u next=%u type=%u wp=%u checks=%u allowed=%u",
                t->action_id,t->human_id,names[gate],U(h,0x1fc),U(h,0x15c),U(h,0x180),
                U(h,0x121c),U(h,0x1218),t->first_command,t->end_command,
                next?U(next,0x10):0,next?U(next,0x13c):0,next?U(next,0x184):0,
                t->trace_checks,t->trace_allowed);
}

/* G and a wheel click both enter WaypointMenu_OnEvent. The click can
   retype the active throw in place, before server waypoint creation. */
static int defer_body_run_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    if((uint32_t)r->rdx!=81 || !r->rcx || !r->r8 ||
       U(r->r8,0x10)!=ACTION_SPRINT || !server_slot || !run_client_slot ||
       !run_potential_slot || !gameplay_hvt_local_session()) return DK2ML_CALL_ORIGINAL;
    uintptr_t wheel=P(r->rcx,8),client=*run_client_slot;
    if(!wheel || !client) return DK2ML_CALL_ORIGINAL;
    uint32_t id=U(wheel,856);
    if(!id || id>=100001) return DK2ML_CALL_ORIGINAL;
    uintptr_t waypoint=P(client,0x2e8+(uintptr_t)id*8);
    if(!waypoint || !P(waypoint,0) || P(P(waypoint,0),8)!=run_waypoint_type)
        return DK2ML_CALL_ORIGINAL;
    uint32_t owner=U(waypoint,0x220);
    uintptr_t h=find_human(owner);
    Throw *t=h?find_throw(h):NULL;
    bool active_throw=t && id==t->action_id;
    bool potential=waypoint==*run_potential_slot;
    bool body_potential=false;
    if(t && potential) {
        int32_t requested=(int32_t)U(waypoint,0x238), index=(int32_t)U(h,0x15c);
        Vec3 body=V(h,0x6c), origin=V(waypoint,0x22c);
        body_potential=requested<=index && hypotf(origin.x-body.x,origin.z-body.z)<=0.5f;
    }
    /* Do not let Run retype the exact live throw. Its identity is already
       checked by find_throw. Require an available route and owned commands
       for the less precise match against a potential waypoint on the body. */
    bool defer=t && t->movement_allowed && !t->wait_for_detonation &&
               t->human_id==owner && U(t->action,0x174)==0 &&
               (active_throw || (body_potential && t->stationary_start &&
                                 own_queue(t) && U(h,0x15c)<U(h,0x180)));
    if(!defer) return DK2ML_CALL_ORIGINAL;
    t->deferred_run=true;
    DK2ML_SetResult(r,1);
    return DK2ML_SKIP_ORIGINAL;
}

/* 114-B: static LoadModel(const char *) uses the native model cache.
   Never retain game model pointers across calls or map transitions. */
static bool bind_fire_pose(void) {
    uintptr_t fn=(uintptr_t)api->ResolveSymbol("CModelLibrary::LoadModel");
    if(fn!=image+0x23c790 ||
       api->GetFieldOffset("Entity_Client","m_pAnimSet")!=0x180 ||
       api->GetFieldOffset("Human_Client","m_moveSpeed")!=0x35c ||
       api->GetFieldOffset("sBodyAnims","secondary")!=0x44 ||
       api->GetFieldOffset("sAnimationSet","name")!=0 ||
       api->GetFieldOffset("HashedString","m_pString")!=0 ||
       api->GetFieldOffset("KHM::CAnimationManager","m_skeleton")!=0 ||
       api->GetFieldOffset("KHM::sSkeleton","nodes")!=8 ||
       api->GetFieldOffset("KHM::sSkeletonNode","sNodeName")!=0x60 ||
       api->GetFieldOffset("KHM::sModelDefinition","pAnimation")!=0xa8 ||
       api->GetFieldOffset("KHM::sModelDefinition","lBones")!=0xa0 ||
       api->GetFieldOffset("KHM::sAnimation","numNodeFrames")!=12 ||
       api->GetFieldOffset("KHM::sRunningAnimation","pAnim")!=0x38 ||
       api->GetFieldOffset("KHM::sRunningAnimation","clipFrameDuration")!=0x60 ||
       api->GetFieldOffset("KHM::sRunningAnimation","firstClipFrame")!=0x64 ||
       api->GetFieldOffset("KHM::sRunningAnimation","numClipFrames")!=0x68)return false;
    load_fire_model=(void *)fn;
    return true;
}

/* InitFromModel puts bones first and helpers second. Extra trailing nodes
   are filled by UpdateAnimation from the base pose. */
static bool stock_node_order(uintptr_t manager,uintptr_t model) {
    uint32_t bones=U(model,0x98),helpers=U(model,0x88);
    if(U(manager,0)<44 || U(manager,0)>64 || bones>44 || helpers!=44-bones ||
       (bones && !P(model,0xa0)) || (helpers && !P(model,0x90)))return false;
    for(unsigned i=0;i<44;i++) {
        uintptr_t obj=i<bones?P(model,0xa0)+i*0xb8:P(model,0x90)+(i-bones)*0xb8;
        const char *name=(const char *)(manager+8+i*0xa8+0x60);
        if(!*name || strncmp(name,(const char *)obj,48))return false;
    }
    return true;
}

typedef struct FireSample {
    uintptr_t clip,anim;
    uint32_t frames[3];
} FireSample;
/* The other three scratch words belong exclusively to Moving Throws.
   Each nested blend owns a distinct slot until its matching post. */
static _Thread_local FireSample fire_samples[8];
static void sample_fire_pose(DK2ML_Regs *r,uintptr_t manager) {
    uintptr_t client=suppression_client;
    if(!load_fire_model || !client || !manager || manager!=P(client,0x178) ||
       U(manager,0x6c50)!=2 || !P(manager,0x6c48) ||
       strcmp((const char *)(client+0x1050),"fire"))return;
    float speed=*(float *)(client+0x35c);
    if(!isfinite(speed) || speed<=0)return;
    uintptr_t set=P(client,0x180);
    const char *name=set?(const char *)P(set,0):NULL;
    if(!name || (strcmp(name,"longBarrel_rifle") && strcmp(name,"longAK_rifle")))return;
    uintptr_t clips=P(manager,0x6c48),clip=P(clips,8);
    if(!P(clips,0) || !clip || strcmp((const char *)clip,"longBarrel_aim") ||
       *(uint8_t *)(clip+0x78))return;
    uintptr_t original=P(clip,0x38);
    float end=*(float *)(clip+0x5c),time=*(float *)(clip+0x58);
    if(!original || !P(original,0) || U(original,8)!=54 || U(original,12)!=31 ||
       !U(clip,0x68) || U(clip,0x68)>31 || U(clip,0x64)>31-U(clip,0x68) ||
       !isfinite(end) || end<=0 || !isfinite(time) || time<0 || time>end)return;
    /* Native sampling includes the endpoint. Map it to frame 5, never 6. */
    float step=end/5.0f;
    if(!(step>0) || !(end/step<6.0f))return;
    uintptr_t model=load_fire_model("data/animations/khm/rifle/fire_aim.khm");
    uintptr_t anim=model?P(model,0xa8):0;
    if(!anim || !P(anim,0) || U(anim,8)!=44 || U(anim,12)!=6 ||
       !stock_node_order(manager,model))return;
    for(unsigned i=0;i<8;i++) {
        FireSample *s=&fire_samples[i];
        if(s->clip)continue;
        s->clip=clip;s->anim=original;
        memcpy(s->frames,(void *)(clip+0x60),sizeof s->frames);
        r->scratch[3]=(uintptr_t)s;
        P(clip,0x38)=anim;
        *(float *)(clip+0x60)=step;
        U(clip,0x64)=0;U(clip,0x68)=6;
        return;
    }
}
static int client_update_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    r->scratch[0]=moving_throw_client;
    r->scratch[1]=suppression_client;
    moving_throw_client=0;
    suppression_client=0;
    uintptr_t client=r->rcx;
    if(!client) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=U(client,0x10);
    if(run_client_slot) {
        uintptr_t game_client=*run_client_slot, server=*server_slot;
        /* On 114-B, GameCommon::ExitMap marks the pool while destroying its entries. */
        if(!game_client || !server || !owner || owner>=12000 ||
           *(const uint8_t *)(game_client+0x60a00) || *(const uint8_t *)(server+0x60a00) ||
           P(game_client,0x2e8+(uintptr_t)owner*8)!=client) return DK2ML_CALL_ORIGINAL;
    }
    uintptr_t human=find_human(owner);
    if(!human) return DK2ML_CALL_ORIGINAL;
    if(load_fire_model && run_client_slot && gameplay_suppression_trace_action(human,action_server_type))
        suppression_client=client;
    if(verbose_trace && api && api->Log) for(unsigned i=0;i<64;i++)
        if(throws[i].human && throws[i].human_id==owner) trace_observe(&throws[i],"client");
    if(refresh_waypoint_visuals && gameplay_hvt_local_session()) {
        uint32_t id=gameplay_reload_completed_run(human,action_server_type);
        if(id && id<12000 && *run_client_slot) {
            uintptr_t a=P(*run_client_slot,0x2e8+(uintptr_t)id*8);
            /* The server retains a Sprint waypoint to resume running. Bring
               the stale local Reload waypoint into line with that action. */
            if(a && P(a,0) && P(P(a,0),8)==run_waypoint_type && U(a,0x10)==id &&
               U(a,0x220)==U(client,0x10) && U(a,0x1f0)==1) {
                U(a,0x1f0)=ACTION_SPRINT;
                refresh_waypoint_visuals((void *)a);
            }
        }
    }
    Throw *t=human?find_throw(human):NULL;
    if(can_walk_during_throw(t) && U(human,0x121c)==t->first_command+2)
        moving_throw_client=client;
    return DK2ML_CALL_ORIGINAL;
}

static void client_update_post(DK2ML_Regs *r,void *user) {
    (void)user;
    moving_throw_client=r->scratch[0];
    suppression_client=r->scratch[1];
}

static int blend_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    r->scratch[0]=0;
    uintptr_t manager=r->rcx;
    r->scratch[3]=0;
    sample_fire_pose(r,manager);
    if(!moving_throw_client || manager!=P(moving_throw_client,0x178))
        return DK2ML_CALL_ORIGINAL;
    const char *gait=(const char *)(moving_throw_client+0x100c);
    uint32_t count=U(manager,0x6c50);
    uintptr_t clips=P(manager,0x6c48);
    if(!clips || count!=2) return DK2ML_CALL_ORIGINAL;
    uintptr_t walk=P(clips,0), throw_clip=P(clips,8);
    bool crouch_gait=strcmp(gait,"walk_crouch")==0;
    if(!crouch_gait && strcmp(gait,"walk_low")!=0 && strcmp(gait,"walk")!=0)
        return DK2ML_CALL_ORIGINAL;
    if(!walk || !throw_clip || !P(walk,clip_mask_offset) || P(throw_clip,clip_mask_offset) ||
       *(const uint8_t *)(walk+clip_additive_offset) || *(const uint8_t *)(throw_clip+clip_additive_offset))
        return DK2ML_CALL_ORIGINAL;
    const char *walk_name=(const char *)(inline_clip_names?walk:P(walk,0));
    const char *throw_name=(const char *)(inline_clip_names?throw_clip:P(throw_clip,0));
    /* 114-B uses walk_crouch and a masked crouch_walk_weaponless clip
       during native crouched throws. Apply the same scoped blend ordering
       only to that exact observed pair; retain the mask/additive guards. */
    if(!walk_name || strcmp(walk_name,crouch_gait?"crouch_walk_weaponless":"walk_weaponless")!=0 || !throw_name ||
       (strcmp(throw_name,"grenade_throw_top_right")!=0 &&
        strcmp(throw_name,"grenade_throw_low_right")!=0 &&
        strcmp(throw_name,"grenade_throw_low_left")!=0)) return DK2ML_CALL_ORIGINAL;

    /* Evaluate the full throw pose first and the existing lower-body mask
       second. Keep both native clip clocks and restore their normal order. */
    r->scratch[0]=clips;
    r->scratch[1]=walk;
    r->scratch[2]=throw_clip;
    P(clips,0)=throw_clip;
    P(clips,8)=walk;
    return DK2ML_CALL_ORIGINAL;
}

static void blend_post(DK2ML_Regs *r,void *user) {
    (void)user;
    FireSample *s=(FireSample *)r->scratch[3];
    if(s) {
        P(s->clip,0x38)=s->anim;
        memcpy((void *)(s->clip+0x60),s->frames,sizeof s->frames);
        s->clip=0;
        r->scratch[3]=0;
    }
    uintptr_t clips=r->scratch[0];
    if(!clips) return;
    P(clips,0)=r->scratch[1];
    P(clips,8)=r->scratch[2];
}

static int enable_throw_walk(DK2ML_Regs *r,bool update_movement) {
    r->scratch[0]=0;
    Throw *t=find_throw(r->rcx);
    ThrowWalkGate gate=throw_walk_gate(t);
    if(t && update_movement) trace_walk_gate(t,gate);
    if(gate!=WALK_ALLOWED || (!update_movement && t->smart && !t->released && t->smart_held)) return DK2ML_CALL_ORIGINAL;
    if(update_movement && t->stationary_start && !t->late_walk_started && !t->released) {
        /* Native windup already chose its launch origin. Measure movement
           from the transition and move that origin only at release. */
        t->windup_position=V(t->human,0x6c);
        t->late_walk_started=true;
        THROW_TRACE("late walk action=%u path=%u/%u",t->action_id,U(t->human,0x15c),U(t->human,0x180));
    }
    /* STAND is the stop bit, not the stance. Preserve CROUCH and every
       other native movement flag while the engine calculates its gait. */
    if(U(t->human,0x1fc)&STAND) {
        r->scratch[0]=t->human;
        U(t->human,0x1fc)&=~(uint32_t)STAND;
    }
    return DK2ML_CALL_ORIGINAL;
}

static int movement_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    return enable_throw_walk(r,true);
}
static void movement_post(DK2ML_Regs *r,void *user) {
    (void)user;
    if(r->scratch[0]) U(r->scratch[0],0x1fc)|=STAND;
}

static int snapshot_pre(DK2ML_Regs *r,void *user) {
    /* The snapshot queries GetMoveSpeed again, outside the movement hook.
       Report the same walking speed while this throw can advance. */
    (void)user;
    return enable_throw_walk(r,false);
}

/* Smart preserves the planned origin offset even for regular throws.
   Both prospective validation and actual windup use this exact transform. */
static Vec3 smart_translate(Vec3 origin,Vec3 position,Vec3 reference) {
    return (Vec3){origin.x+(position.x-reference.x),origin.y+(position.y-reference.y),
                  origin.z+(position.z-reference.z)};
}
static Vec3 smart_windup_origin(const Throw *t,Vec3 origin,Vec3 pos) {
    if(t->stationary_start && !t->late_walk_started)return origin;
    return smart_translate(origin,pos,t->stationary_start?t->windup_position:t->initial_position);
}
static int throw_command_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    Throw *t=find_throw(r->rcx);
    bool adjust=t && t->movement_allowed && (!t->stationary_start || t->late_walk_started) && own_queue(t) &&
       U(t->human,0x121c)==t->first_command+2 && command(t->human,t->first_command+2)==r->rdx &&
       P(t->human,0x1398)==t->item && U(r->rdx,4)==0;
    if(t && !t->trace_command_seen) {
        t->trace_command_seen=true;
        THROW_TRACE("command action=%u adjust=%d stationary=%d late=%d owned=%d head=%u expected=%u item_match=%d",
                    t->action_id,adjust,t->stationary_start,t->late_walk_started,own_queue(t),
                    U(t->human,0x121c),t->first_command+2,P(t->human,0x1398)==t->item);
    }
    if(adjust) {
        Vec3 origin=V(r->rdx,0x10), pos=V(t->human,0x6c);
        if(t->smart) {
            origin=smart_windup_origin(t,origin,pos);
        } else if(t->stationary_start) {
            /* Walking began before native windup. Apply the movement so
               far here, then measure only the remaining motion at release. */
            origin.x+=pos.x-t->windup_position.x;
            origin.y+=pos.y-t->windup_position.y;
            origin.z+=pos.z-t->windup_position.z;
        } else if(t->angled) {
            /* Preserve the native lateral launch offset. Translate the
               original source by the displacement since action start;
               do not recenter it as for a regular moving throw. */
            origin.x+=pos.x-t->initial_position.x;
            origin.y+=pos.y-t->initial_position.y;
            origin.z+=pos.z-t->initial_position.z;
        } else {
            /* Preserve the moving-throw facing and original launch height. */
            origin.x=pos.x;
            origin.y+=pos.y-t->initial_position.y;
            origin.z=pos.z;
        }
        t->windup_position=pos;
        V(r->rdx,0x10)=origin;
        t->windup_seen=true;
    }
    return DK2ML_CALL_ORIGINAL;
}

/* 114-B only. Native contracts verified in the Smart Throws investigation.
   All queries run synchronously inside the server's movement budget hook. */
typedef void (*SmartVelocityFn)(const Vec3*,const Vec3*,float,float,Vec3*,int*);
typedef float (*SmartStepFn)(int,uint32_t,uint32_t,bool,Vec3,Vec3,float,
                             Vec3*,Vec3*,Vec3*,uintptr_t*,int,int*);
static SmartVelocityFn smart_velocity;
static SmartStepFn smart_step;
static const uintptr_t *smart_common_slot;
static int smart_mass_offset;
static LARGE_INTEGER smart_frequency;
static bool smart_finite(Vec3 v) {return isfinite(v.x)&&isfinite(v.y)&&isfinite(v.z);}
static bool smart_near(Vec3 a,Vec3 b) {
    return hypotf(a.x-b.x,a.z-b.z)<=.30f && fabsf(a.y-b.y)<=.30f;
}
/* The report's parameter offsets may be relative to the template or the
   nested ProjectileParams. Resolve the actual field layout, accept only the
   reported positions, and decline Smart if PDB names/layout do not match. */
static bool smart_param(int *out,const char *name,int expected,int width,int size) {
    int off=api->GetFieldOffset("ProjectileParams",name);
    if((off!=expected && off!=expected-0x108)||off<0||off>size-width)return false;
    *out=off;return true;
}
static bool smart_bind(void) {
    smart_velocity=(SmartVelocityFn)api->ResolveSymbol("Ballistics::GetInitialVelocity");
    smart_step=(SmartStepFn)api->ResolveSymbol("Ballistics::UpdateMovement");
    smart_common_slot=api->ResolveSymbol("g_pGameCommon");
    int size=api->GetTypeSize("ProjectileParams");
    bool ok=(uintptr_t)smart_velocity==image+0x1e98b0 &&
        (uintptr_t)smart_step==image+0x1e9d10 &&
        (uintptr_t)smart_common_slot==image+0x103add0 &&
        api->GetFieldOffset("EqpGrenade_Template","projectileParams")==0x108 &&
        api->GetFieldOffset("GameCommon","m_pCollisionWorld")==0x10 &&
        api->GetFieldOffset("Entity_Common","m_collisionEntityIndex")==0x2c &&
        size>0 && size<4096 &&
        smart_param(&smart_mass_offset,"mass",0x25c,4,size);
    QueryPerformanceFrequency(&smart_frequency);
    if(api->Log && ok)
        api->Log("Smart Throws: ProjectileParams size=%d mass=0x%x",size,smart_mass_offset);
    return ok;
}
typedef struct {
    Throw *t;
    Vec3 origin,target,reference;
    float angle,mass;
    uint32_t collider;
    const char *failure;
    bool armed;
    int remaining;
} SmartQuery;
/* Read native data only after resolving a live owned server action and
   inventory item. Before windup the selected grenade need not be equipped. */
static bool smart_query(SmartQuery *q,Throw *t) {
    q->t=t;q->failure="world or action contract";
    if(!smart_native_available||!smart_common_slot||!server_slot||!*server_slot||
       *(const uint8_t *)(*server_slot+0x60a00)||
       *smart_common_slot!=*server_slot||!P(*server_slot,0x10)||
       !action_live(t)||!own_queue(t)||t->slot>=27)return false;
    uintptr_t h=t->human,item=t->item;
    q->failure="inventory identity";
    if(!P(h,0)||P(P(h,0),8)!=human_type||P(h,0x12c0+t->slot*8)!=item||
       !item||U(item,0x28)!=t->human_id)return false;
    uintptr_t templ=P(item,0x20);
    if(!templ){q->failure="missing template";return false;}
    uintptr_t params=templ+0x108;
    float mass=*(float *)(params+smart_mass_offset);
    /* The existing hand-throw action contract selects the supported
       trajectory family. Do not infer it from unrelated template defaults. */
    if(verbose_trace && !t->smart_params_logged) {
        t->smart_params_logged=true;
        THROW_TRACE("smart params action=%u slot=%u mass=%.9g",t->action_id,t->slot,mass);
    }
    if(!isfinite(mass)||mass<=0) {q->failure="invalid mass";return false;}
    uintptr_t cmd=command(h,t->first_command+2);
    q->failure="command identity";
    if(U(cmd,0)!=2||U(cmd,0x58)!=t->slot)return false;
    q->collider=U(h,0x2c);
    if(q->collider==UINT32_MAX){q->failure="invalid collider";return false;}
    q->mass=mass;
    q->armed=U(item,0x2c)==4 && U(item,0x30)==5;
    if(q->armed) {
        q->failure="armed command ownership";
        if(P(h,0x1398)!=item||U(h,0x121c)!=t->first_command+2)return false;
        q->origin=V(item,0x40);q->target=V(item,0x50);q->angle=*(float *)(item+0x4c);
        q->reference=(t->windup_seen||t->late_walk_started)?t->windup_position:V(h,0x6c);
        uint32_t elapsed=U(item,0x34),duration=U(item,0x38);
        if(duration>10000||elapsed>duration){q->failure="invalid release timer";return false;}
        q->remaining=(int)(duration-elapsed);
    } else {
        if(U(cmd,4)!=0){q->failure="command initialized but grenade not armed";return false;}
        q->origin=V(cmd,0x10);q->target=V(cmd,0x1c);q->angle=*(float *)(cmd+0x0c);
        q->reference=t->stationary_start?(t->late_walk_started?t->windup_position:V(h,0x6c)):t->initial_position;
        q->remaining=-1;
    }
    q->failure="invalid launch geometry";
    return smart_finite(q->origin)&&smart_finite(q->target)&&smart_finite(q->reference)&&
           isfinite(q->angle)&&q->angle>0&&q->angle<90;
}
/* The solver has no success result. Validate outputs and reject all
   pre-target blocking contacts except an upward floor normal near target.
   Do not simulate bounces, alter targets, or include optional inaccuracy. */
static bool smart_trial(void *ctx,SmartVec position) {
    SmartQuery *q=ctx;Throw *t=q->t;t->smart_trials++;
    Vec3 origin=smart_translate(q->origin,position,q->reference),velocity={0};
    int flight=0;
    q->failure="invalid solver";
    if(!smart_finite(origin)||hypotf(origin.x-q->target.x,origin.z-q->target.z)<.001f)return false;
    smart_velocity(&origin,&q->target,q->angle,q->mass,&velocity,&flight);
    if(!smart_finite(velocity)||flight<=0||flight>5000)return false;
    for(int elapsed=0;elapsed<flight;) {
        int dt=flight-elapsed;if(dt>25)dt=25;
        Vec3 normal={0},next={0},next_velocity={0};
        uintptr_t hits[64]={0};int hit_count=0;
        t->smart_steps++;
        float distance=smart_step(dt,t->human_id,q->collider,false,origin,velocity,q->mass,
                                  &normal,&next,&next_velocity,hits,64,&hit_count);
        if(!isfinite(distance)||distance<0||!smart_finite(normal)||!smart_finite(next)||
           !smart_finite(next_velocity)||hit_count<0||hit_count>64)return false;
        if(normal.x!=0||normal.y!=0||normal.z!=0) {
            q->failure="blocking contact";
            return normal.y>.7f && smart_near(next,q->target);
        }
        origin=next;velocity=next_velocity;elapsed+=dt;
    }
    q->failure="landing mismatch";
    return smart_near(origin,q->target);
}
void gameplay_smart_throw_budget(DK2ML_Regs *r,SmartVec start,SmartSample sample,void *route) {
    Throw *t=find_throw(r->rbx);
    if(!t||!t->smart||t->released||throw_walk_gate(t)!=WALK_ALLOWED)return;
    float budget=DK2ML_ArgFloat(r,2);
    if(!isfinite(budget)||budget<=0)return;
    LARGE_INTEGER before={0},after={0};
    QueryPerformanceCounter(&before);
    SmartQuery q={0};
    SmartCap result={0,SMART_CAP_BASELINE};
    if(smart_query(&q,t))result=smart_cap(start,budget,sample,route,smart_trial,&q);
    QueryPerformanceCounter(&after);
    t->smart_updates++;
    if(after.QuadPart>=before.QuadPart) {
        uint64_t ticks=(uint64_t)(after.QuadPart-before.QuadPart);
        t->smart_ticks+=ticks;
        if(ticks>t->smart_peak_ticks)t->smart_peak_ticks=ticks;
    }
    if(result.distance<budget) {
        t->smart_caps++;
        DK2ML_SetArgFloat(r,2,result.distance);
    }
    bool held=result.distance<=.00001f;
    unsigned reason=(unsigned)result.reason+1;
    if(t->smart_reason!=reason||t->smart_held!=held) {
        THROW_TRACE("smart action=%u reason=%u detail=%s budget=%.4f cap=%.4f armed=%d remaining=%d trials=%u steps=%u",
                    t->action_id,reason,result.reason==SMART_CAP_CLEAR?"clear":q.failure,
                    budget,result.distance,q.armed,q.remaining,t->smart_trials,t->smart_steps);
        t->smart_reason=reason;t->smart_held=held;
    }
}
static void smart_summary(const Throw *t,const char *site) {
    if(!t->smart||!t->smart_updates||!api||!api->Log)return;
    double scale=smart_frequency.QuadPart>0?1000.0/(double)smart_frequency.QuadPart:0;
    api->Log("Smart Throws: summary action=%u site=%s updates=%u trials=%u physics_steps=%u capped=%u elapsed_ms=%.3f peak_update_ms=%.3f",
             t->action_id,site,t->smart_updates,t->smart_trials,t->smart_steps,t->smart_caps,
             scale*(double)t->smart_ticks,scale*(double)t->smart_peak_ticks);
}

static float miss_radius(float distance) {
    if(!isfinite(distance) || distance<=precise_distance || precise_distance>=range_limit)
        return 0.0f;
    return max_miss*(fminf(distance,range_limit)-precise_distance)/(range_limit-precise_distance);
}

static float throw_sample(uint32_t seed) {
    /* Sample independently of the game's RNG so this does not change other actions. */
    seed^=seed>>16;
    seed*=0x7feb352du;
    seed^=seed>>15;
    seed*=0x846ca68bu;
    seed^=seed>>16;
    return (float)(seed>>8)*0x1p-24f;
}

static void apply_spread(DK2ML_Regs *r,uintptr_t item,bool moving) {
    if(max_miss<=0.0f) return;
    uint32_t owner=U(item,0x28);
    uintptr_t human=find_human(owner);
    if(!human || U(human,0x138)!=0 || P(human,0x1398)!=item) return;
    uint32_t head=U(human,0x121c);
    if(head==U(human,0x1218)) return;
    uintptr_t cmd=command(human,head);
    uint32_t slot=U(cmd,0x58);
    if(U(cmd,0)!=2 || U(cmd,0x64)!=0 || slot>=27 || P(human,0x12c0+slot*8)!=item) return;

    Vec3 origin=V(item,0x40), target=V(item,0x50);
    if(!moving) {
        Vec3 planned=V(human,0x6c);
        uintptr_t list=P(human,0x1530), action=list && U(human,0x1538)?P(list,0):0;
        if(action && U(action,0x13c)==ACTION_THROW && U(action,0x16c)==owner &&
           U(action,0x168)==slot && (U(action,0x170)&3)==2 &&
           memcmp((const void *)(action+0x150),&target,sizeof(target))==0) {
            if(!ordinary_target(U(action,0x140))) return;
            planned=V(action,0x178);
        }
        if(geometry_exclusion(planned,origin,target)) return;
    }

    float radius=miss_radius(hypotf(target.x-origin.x,target.z-origin.z));
    if(radius<=0.0f) return;
    uint32_t seed=U(*server_slot,8) ^ owner*0x9e3779b9u ^ head*0x85ebca6bu;
    float angle=6.283185307f*throw_sample(seed+0x9e3779b9u);
    float offset=radius*sqrtf(throw_sample(seed));
    r->scratch[0]=item;
    memcpy(&r->scratch[1],&target,sizeof(target));
    target.x+=offset*cosf(angle);
    target.z+=offset*sinf(angle);
    V(item,0x50)=target;
}

static void release_for_item(DK2ML_Regs *r,uintptr_t item,bool allow_spread) {
    bool moving=false, angled=false;
    for(unsigned i=0;i<64;i++) {
        Throw *t=&throws[i];
        if(!t->human) continue;
        if(t->item!=item) {
            if(t->human_id==U(item,0x28) && !t->released) {
                trace_observe(t,"release item mismatch");
                THROW_TRACE("release bypass action=%u human=%u reason=tracked item mismatch",t->action_id,t->human_id);
            }
            continue;
        }
        trace_observe(t,"release");
        if(!action_live(t)) {
            THROW_TRACE("release bypass action=%u human=%u reason=%s",t->action_id,t->human_id,life_name(throw_life(t)));
            continue;
        }
        if(!own_queue(t) || P(t->human,0x1398)!=t->item ||
           U(t->human,0x121c)!=t->first_command+2) {
            THROW_TRACE("release bypass action=%u owned=%d item_match=%d head=%u expected=%u",
                        t->action_id,own_queue(t),P(t->human,0x1398)==t->item,
                        U(t->human,0x121c),t->first_command+2);
            continue;
        }
        angled=t->angled;
        if(t->released) continue;
        if(!t->stationary_start && !t->windup_seen) {
            THROW_TRACE("release bypass action=%u no windup seen checks=%u allowed=%u",
                        t->action_id,t->trace_checks,t->trace_allowed);
            continue;
        }
        if(t->movement_allowed && (t->windup_seen || t->late_walk_started)) {
            Vec3 pos=V(t->human,0x6c);
            Vec3 delta={pos.x-t->windup_position.x,pos.y-t->windup_position.y,pos.z-t->windup_position.z};
            Vec3 *origin=(Vec3 *)(t->item+0x40);
            origin->x+=delta.x;
            origin->y+=delta.y;
            origin->z+=delta.z;
            moving=!t->stationary_start || delta.x!=0.0f || delta.y!=0.0f || delta.z!=0.0f;
        }
        Vec3 actual=V(t->human,0x6c);
        THROW_TRACE("release action=%u human=%u moving_policy=%d stationary_start=%d late=%d windup=%d displacement=%.3f windup_displacement=%.3f checks=%u allowed=%u flags=0x%x path=%u/%u",
                    t->action_id,t->human_id,moving,t->stationary_start,t->late_walk_started,t->windup_seen,
                    hypotf(actual.x-t->initial_position.x,actual.z-t->initial_position.z),
                    (t->windup_seen || t->late_walk_started)?
                        hypotf(actual.x-t->windup_position.x,actual.z-t->windup_position.z):0.0f,
                    t->trace_checks,t->trace_allowed,U(t->human,0x1fc),U(t->human,0x15c),U(t->human,0x180));
        smart_summary(t,"release");
        t->windup_seen=false;
        t->released=true;
        t->smart_held=false;
        break;
    }
    if(allow_spread && !angled) apply_spread(r,item,moving);
}

static int release_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    r->scratch[0]=0;
    release_for_item(r,r->rcx,U(r->rcx,0x2c)==5);
    return DK2ML_CALL_ORIGINAL;
}

static int projectile_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    r->scratch[0]=0;
    if(r->stack[0]!=grenade_launch_return) return DK2ML_CALL_ORIGINAL;
    uintptr_t origin=(uintptr_t)DK2ML_Arg(r,4);
    uintptr_t target=(uintptr_t)DK2ML_Arg(r,6);
    if(origin && target==origin+0x10) {
        /* Grenade::Update passed pointers into the grenade after advancing
           its release state. The projectile reads those vectors by reference. */
        uintptr_t item=origin-0x40;
        if(U(item,0x28)==(uint32_t)r->rdx) release_for_item(r,item,true);
        else THROW_TRACE("projectile bypass human=%u reason=owner mismatch item_owner=%u",(uint32_t)r->rdx,U(item,0x28));
    } else THROW_TRACE("projectile bypass human=%u reason=vector contract mismatch",(uint32_t)r->rdx);
    return DK2ML_CALL_ORIGINAL;
}

static void release_post(DK2ML_Regs *r,void *user) {
    (void)user;
    uintptr_t item=r->scratch[0];
    if(!item) return;
    memcpy((void *)(item+0x50),&r->scratch[1],sizeof(Vec3));
}

static void trace_finish_gate(Throw *t,unsigned gate,const char *reason) {
    if(t->trace_finish==gate) return;
    t->trace_finish=gate;
    THROW_TRACE("finish gate action=%u human=%u reason=%s released=%d checks=%u allowed=%u",
                t->action_id,t->human_id,reason,t->released,t->trace_checks,t->trace_allowed);
    trace_observe(t,"finish");
}

static int finish_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    uintptr_t a=r->rcx,h=find_human(U(a,0x16c));
    Throw *t=h?find_throw(h):NULL;
    if(!t || t->action!=a) {
        if(api && api->Log) for(unsigned i=0;i<64;i++) {
            Throw *old=&throws[i];
            if(old->human && old->action_id==U(a,0x10) && old->human_id==U(a,0x16c))
                trace_finish_gate(old,1,"no live matching throw");
        }
        return DK2ML_CALL_ORIGINAL;
    }
    if(U(a,0x188)!=1 || U(a,0x174)!=0) {
        trace_finish_gate(t,2,"native state or synchronization changed");
        return DK2ML_CALL_ORIGINAL;
    }
    if(U(h,0x1218)!=t->end_command) {
        trace_finish_gate(t,3,"queue tail changed");
        return DK2ML_CALL_ORIGINAL;
    }
    if(t->stationary_start && (U(h,0x15c)>=U(h,0x180) || !room_before_next_action(t)))
        t->deferred_run=false;
    /* Verify release through the native inventory decrement as well. The
       recovered command queue can be empty even after cancellation. */
    bool released=t->released || (P(h,0x12c0+t->slot*8)==t->item &&
                                  U(t->item,0x3c)==t->initial_count-1);
    if(U(h,0x121c)!=U(h,0x1218)) {
        // Keep the native weapon restore sequence in charge. For moving
        // throws, let it finish before handing off to native fuse waiting.
        if(!released || !own_queue(t)) {
            trace_finish_gate(t,4,"native queue still active without verified release/ownership");
            return DK2ML_CALL_ORIGINAL;
        }
        trace_finish_gate(t,5,"waiting for weapon restore");
        DK2ML_SetResult(r,0);
        return DK2ML_SKIP_ORIGINAL;
    }
    uintptr_t next=next_pending_action(h,a);
    /* A queued gait change owns the next stance. Do not synthesize a
       sprint ahead of it after the grenade command queue completes. */
    bool next_gait=queued_gait_change_for(h,next) && U(next,0x184)<=U(h,0x15c)+1;
    bool resume_running=t->movement_allowed && !next_gait &&
                        (t->deferred_run || (!t->stationary_start && t->resume_running)) &&
                        U(h,0x15c)<U(h,0x180) &&
                        room_before_next_action(t) && U(h,0x204)==0 && U(h,0x208)==0;
    bool wait=t->wait_for_detonation;
    THROW_TRACE("finish action=%u human=%u released=%d wait=%d resume_run=%d checks=%u allowed=%u",
                t->action_id,t->human_id,released,wait,resume_running,t->trace_checks,t->trace_allowed);
    *t=(Throw){0};
    // Native ActionGrenade owns the wait and its subsequent continuation.
    if(!released || wait) return DK2ML_CALL_ORIGINAL;

    /* Bypass the native fuse-wait branch before it publishes the wait marker.
       The projectile and its fuse already run independently. */
    DK2ML_SetResult(r,1);
    if(resume_running) {
        U(a,0x13c)=ACTION_SPRINT;
        U(a,0x188)=0;
        U(h,0x1fc)=(U(h,0x1fc)&~(uint32_t)STAND)|SPRINT;
        U(h,0x204)=70;
        DK2ML_SetResult(r,0);
    }
    return DK2ML_SKIP_ORIGINAL;
}

static int grenade_action_pre(DK2ML_Regs *r,void *user) {
    // 1.13 inlines DoAction at the collision site. ActionGrenade is still
    // dispatched through the native action table and queues all five commands.
    if(U(r->rcx,0x188)==0) return begin_throw(r,true);
    r->scratch[0]=0;
    return finish_pre(r,user);
}

static void reset(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;
    for(unsigned i=0;i<64;i++) if(throws[i].human)
        THROW_TRACE("discard action=%u human=%u reason=map reset released=%d checks=%u allowed=%u",
                    throws[i].action_id,throws[i].human_id,throws[i].released,throws[i].trace_checks,throws[i].trace_allowed);
    memset(throws,0,sizeof(throws));
}
static void save_movement(void) {
    if(!config[0])return;
    WritePrivateProfileStringW(L"MovingThrows",L"Enabled",enabled?L"1":L"0",config);
    WritePrivateProfileStringW(L"MovingThrows",L"ThrowMode",throw_mode==0?L"0":throw_mode==1?L"1":L"2",config);
    WritePrivateProfileStringW(L"MovingThrows",L"WaitForDetonation",wait_for_detonation?L"1":L"0",config);
}
/* A valid new key marks completed migration. Never rewrite unrelated preferences. */
static int load_throw_mode(const wchar_t *file) {
    wchar_t value[32],*end;
    DWORD length=GetPrivateProfileStringW(L"MovingThrows",L"ThrowMode",L"",value,32,file);
    long mode=wcstol(value,&end,10);
    if(!length||end==value||*end||mode<0||mode>2) {
        mode=THROW_MODE_SMART;
        if(!WritePrivateProfileStringW(L"MovingThrows",L"ThrowMode",L"2",file))return (int)mode;
    }
    const wchar_t *const obsolete[]={L"RegularEnabled",L"AngledEnabled",L"RegularSmart",L"AngledSmart"};
    for(unsigned i=0;i<4;i++) {
        if(GetPrivateProfileStringW(L"MovingThrows",obsolete[i],L"",value,32,file))
            WritePrivateProfileStringW(L"MovingThrows",obsolete[i],NULL,file);
    }
    return (int)mode;
}
static void changed(const DK2ML_Option *option,void *user) {
    (void)user;
    if(throw_mode<0||throw_mode>2)throw_mode=THROW_MODE_SMART;
    save_movement();
    if(!option || option->value==&enabled) {
        const char *message=enabled?"Throw while moving: ON":"Throw while moving: OFF";
        gameplay_contact_toggle_notice(message);
        if(api && api->Log)api->Log("%s",message);
    }
}
static void throw_toggle_frame(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;
    if(gt_hotkey_poll(&throw_hotkey,api->IsGameFocused()!=0,api->IsGameMenuOpen()!=0)) {
        enabled=!enabled;changed(NULL,NULL);
    }
}

static void spread_changed(const DK2ML_Option *option,void *user) {
    (void)option;(void)user;
    wchar_t value[24];
    swprintf(value,24,L"%.3f",precise_distance);
    WritePrivateProfileStringW(L"ThrowAccuracy",L"PreciseDistance",value,config);
    swprintf(value,24,L"%.3f",max_miss);
    WritePrivateProfileStringW(L"ThrowAccuracy",L"MaxMissAt20m",value,config);
}

static float read_distance(const wchar_t *key,const wchar_t *fallback,float limit) {
    wchar_t value[32],*end;
    GetPrivateProfileStringW(L"ThrowAccuracy",key,fallback,value,32,config);
    float distance=wcstof(value,&end);
    if(end==value || *end || !isfinite(distance)) distance=wcstof(fallback,NULL);
    return fmaxf(0.0f,fminf(distance,limit));
}

void gameplay_moving_throws_reset(void) {
    enabled=true;wait_for_detonation=false;
    throw_mode=THROW_MODE_SMART;
    gt_hotkey_reset(&throw_hotkey);
    precise_distance=3.0f;max_miss=1.2f;
    changed(NULL,NULL);spread_changed(NULL,NULL);
}

static bool throw_mode_item(void *data,int index,const char **out) {
    (void)data;
    if(index<0||index>=3)return false;
    *out=throw_modes[index];return true;
}
static void draw_throw_mode(void) {
    int selected=throw_mode;
    bool picked=false;
    const char *label="Throw mode###throw_mode";
    if(throw_combo_array)
        picked=throw_combo_array(label,&selected,throw_modes,3,-1);
    else if(throw_combo_legacy)
        picked=throw_combo_legacy(label,&selected,throw_mode_item,NULL,3,-1);
    else if(gt_text&&gt_same_line&&(gt_button_plain||gt_button_ex)) {
        /* Retain a working selector on builds with no compatible Combo. */
        char button[80];snprintf(button,sizeof button,"%s###throw_mode",throw_modes[throw_mode]);
        const GT_HotkeyVec size={gt_binding_control_width(),0};
        picked=gt_button_plain?gt_button_plain(button,&size):gt_button_ex(button,&size,0);
        if(picked)selected=(throw_mode+1)%3;
        gt_same_line(0,-1);
        if(gt_align_text)gt_align_text();
        gt_text("Throw mode");
    }
    if(picked&&enabled&&selected>=0&&selected<3&&selected!=throw_mode){
        throw_mode=selected;save_movement();
    }
}
void gameplay_moving_throws_draw(void) {
    if(gt_text&&api)r5k_settings_heading(api,gt_text,"Grenade throws",false);
    if(checkbox && checkbox("Throw while moving###moving_throws_enabled",&enabled)) changed(NULL,NULL);
    gt_draw_binding(&throw_hotkey,"Toggle Moving Throws","gt_throw_binding");
    bool disabled_scope=!enabled && throw_begin_disabled && throw_end_disabled;
    if(disabled_scope)throw_begin_disabled(true);
    if(enabled || disabled_scope) {
        draw_throw_mode();
        if(checkbox && checkbox("Wait for detonation",&wait_for_detonation) && enabled) save_movement();
    }else if(gt_text){
        gt_text("Throw mode: %s (inactive)",throw_modes[throw_mode]);
        gt_text("Wait for detonation: %s (inactive)",wait_for_detonation?"ON":"OFF");
    }
    if(disabled_scope)throw_end_disabled();
    if(throw_mode==THROW_MODE_SMART&&gt_text&&(!smart_native_available||!gameplay_smart_budget_available))
        gt_text("Smart unavailable on this build; stationary fallback.");
    if(gt_text&&api)r5k_settings_heading(api,gt_text,"Grenade Throw Inaccuracy",false);
    if(slider && slider("Precise throw distance",float_type,&precise_distance,&zero,&range_limit,"%.1f m",0))
        spread_changed(NULL,NULL);
    if(slider && slider("Maximum miss radius at 20 m",float_type,&max_miss,&zero,&miss_limit,"%.2f m",0))
        spread_changed(NULL,NULL);
}

static bool hook(const char *name,uintptr_t rva,DK2ML_PreFn pre,DK2ML_PostFn post) {
    void *p=api->ResolveSymbol(name);
    return (uintptr_t)p==image+rva &&
           api->CreateSafeHook(p,pre,post,NULL)==DK2ML_OK && api->EnableHook(p)==DK2ML_OK;
}

static bool hook_release(bool modern,unsigned version,bool v114b) {
    if(v114b) {
        uintptr_t update=(uintptr_t)api->ResolveSymbol("Grenade::Update");
        uintptr_t release=(uintptr_t)api->ResolveSymbol("Grenade::Throw");
        /* The outlined release keeps the same projectile argument contract.
           Verify the state-5 dispatch and launch call before capturing its return. */
        const unsigned char dispatch[]={0x83,0xf8,0x05,0x75,0x08,0x48,0x8b,0xcb,0xe8,0x3b,0,0,0};
        const unsigned char launch[]={0x48,0x89,0x7c,0x24,0x20,0xe8,0x61,0x90,0,0};
        if(update!=image+0x2d00e0 || release!=image+0x2d0150 ||
           memcmp((const void *)(update+0x28),dispatch,sizeof dispatch) ||
           memcmp((const void *)(release+0x85),launch,sizeof launch))return false;
        grenade_launch_return=release+0x8f;
        return hook("GameServer::CreateProjectile",0x2d9240,projectile_pre,release_post);
    }
    if(!modern) return hook("Grenade::Throw",0x2bfd70,release_pre,release_post);
    uintptr_t update=(uintptr_t)api->ResolveSymbol("Grenade::Update");
    const unsigned char launch[]={0x48,0x89,0x7c,0x24,0x20,0xe8,0x2c,0xab,0x00,0x00};
    if(update!=image+(version==114?0x2e8ea0:0x2e86f0) || memcmp((const void *)(update+0xba),launch,sizeof launch)) return false;
    grenade_launch_return=update+0xc4;
    return hook("GameServer::CreateProjectile",version==114?0x2f3a90:0x2f32e0,projectile_pre,release_post);
}
int gameplay_moving_throws_add_option(const DK2ML_API *loader) {
    const wchar_t *dir=loader->GetConfigDir();
    if(!dir || wcslen(dir)+13>=MAX_PATH) return 1;
    swprintf(config,MAX_PATH,L"%lssettings.ini",dir);
    enabled=GetPrivateProfileIntW(L"MovingThrows",L"Enabled",1,config)!=0;
    throw_mode=load_throw_mode(config);
    verbose_trace=GetPrivateProfileIntW(L"MovingThrows",L"Trace",0,config)!=0;
    wait_for_detonation=GetPrivateProfileIntW(L"MovingThrows",L"WaitForDetonation",0,config)!=0;
    gt_hotkey_init(&throw_hotkey,config,L"MovingThrows",L"ToggleKey",L"ToggleModifiers");
    DK2ML_Option option={0};
    option.structSize=sizeof(option);
    option.type=DK2ML_OPTION_BOOL;
    option.label="Throw while moving";
    option.tooltip="Allow troopers to continue moving during grenade throws. Disabling restores normal throwing and detonation waiting. Grenade inaccuracy is unaffected.";
    option.value=&enabled;option.onChange=changed;
    if(loader->AddOption(&option)!=DK2ML_OK) return 1;
    if(!gt_hotkey_add_options(loader,&throw_hotkey,"Moving Throws toggle key","Moving Throws modifiers"))return 1;
    option.type=DK2ML_OPTION_CHOICE;option.choices=throw_modes;option.choiceCount=3;
    option.label="Throw mode";option.value=&throw_mode;
    option.tooltip="Applies to regular and angled throws. Smart checks native trajectories on 114-B and stops before obstructions; unsupported builds fall back to stationary. Moving allows unrestricted movement.";
    if(loader->AddOption(&option)!=DK2ML_OK) return 1;
    option.type=DK2ML_OPTION_BOOL;option.choices=NULL;option.choiceCount=0;
    option.label="Wait for detonation (when enabled)";option.value=&wait_for_detonation;
    option.tooltip="Make troopers wait for their grenade to detonate before continuing their advance.";
    if(loader->AddOption(&option)!=DK2ML_OK) return 1;
    const DK2ML_Option heading={
        .structSize=sizeof(DK2ML_Option),
        .type=DK2ML_OPTION_HEADER,
        .label="Grenade Throw Inaccuracy"
    };
    if(loader->AddOption(&heading)!=DK2ML_OK) return 1;
    precise_distance=read_distance(L"PreciseDistance",L"3.0",range_limit);
    max_miss=read_distance(L"MaxMissAt20m",L"1.2",miss_limit);
    option.type=DK2ML_OPTION_FLOAT;option.min=0.0f;option.max=range_limit;
    option.label="Precise throw distance";option.value=&precise_distance;option.format="%.1f m";
    option.tooltip="Maximum distance at which grenades can be thrown with perfect accuracy.";
    option.onChange=spread_changed;
    if(loader->AddOption(&option)!=DK2ML_OK) return 1;
    option.label="Maximum miss radius at 20 m";option.value=&max_miss;
    option.max=miss_limit;option.format="%.2f m";
    option.tooltip="Determines how far a grenade may land from its intended target at a throwing distance of 20 m. Set to 0 for perfect accuracy at all distances.";
    return loader->AddOption(&option)!=DK2ML_OK;
}

int gameplay_moving_throws_init(const DK2ML_API *loader) {
    api=loader;
    unsigned version=api->GetGameVersion();
    if(version!=112 && version!=113 && version!=114) return 1;
    bool modern=version>=113;
    bool v114b=gameplay_is_114_b(api);
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if(!camera) return 1;
    image=camera-(modern?(v114b?0x187f60:version==114?0x1924d0:0x1920e0):0x187f70);
    server_slot=api->ResolveSymbol("g_pGameServer");
    checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
    slider=(void *)api->ResolveSymbol("ImGui::SliderScalar");
    throw_begin_disabled=(void*)api->ResolveSymbol("ImGui::BeginDisabled");
    throw_end_disabled=(void*)api->ResolveSymbol("ImGui::EndDisabled");
    throw_combo_array=NULL;throw_combo_legacy=NULL;
    if(v114b) {
        /* Match the callback overload already verified by Pause On Contact. */
        void *combo=api->ResolveSymbol("ImGui::Combo");
        static const unsigned char head[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
        unsigned char actual[sizeof head];SIZE_T count=0;
        if((uintptr_t)combo==image+0x3161b0&&
           ReadProcessMemory(GetCurrentProcess(),combo,actual,sizeof actual,&count)&&
           count==sizeof actual&&!memcmp(actual,head,sizeof head))
            throw_combo_legacy=(void*)combo;
    }else if(modern)
        throw_combo_array=(void*)api->ResolveSymbol("?Combo@ImGui@@YA_NPEBDPEAHQEBQEBDHH@Z");
    else
        throw_combo_legacy=(void*)api->ResolveSymbol("ImGui::Combo");
    if(api->Log&&!throw_combo_array&&!throw_combo_legacy)
        api->Log("Moving Throws: compatible dropdown unavailable; using cycling selector.");
    int64_t slider_type=0;
    if(api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&slider_type)!=DK2ML_OK) return 1;
    float_type=(int)slider_type;
    grenade_target_type=(uintptr_t)api->ResolveSymbol("GrenadeTarget_Server::GetType");
    human_type=(uintptr_t)api->ResolveSymbol("Human_Server::GetType");
    action_server_type=(uintptr_t)api->ResolveSymbol("ActionWP_Server::GetType");
    if(!checkbox || !slider || !grenade_target_type || !human_type || !action_server_type ||
       (v114b&&(grenade_target_type!=image+0x29e280||human_type!=image+0x2a2320||
                action_server_type!=image+0x293770)) ||
       (uintptr_t)server_slot!=image+(modern?(v114b?0x103bc18:version==114?0x105f3b8:0x105f398):0xff2838) ||
       api->GetFieldOffset("Human_Server","m_moveFlags")!=0x1fc ||
       api->GetFieldOffset("Human_Server","m_inventory")!=0x12c0 ||
       api->GetFieldOffset("Human_Server","m_commandsQueue")!=0x310 ||
       api->GetFieldOffset("Human_Server","m_actionWaypoints")!=0x1528 ||
       api->GetFieldOffset("Grenade","m_throwOrigin")!=0x40 ||
       api->GetFieldOffset("Grenade","m_target")!=0x50 ||
       api->GetFieldOffset("ActionWP_Server","m_action")!=0x13c) return 1;
    /* Match the same symbolic action contract as QOL's crouch hotkey.
       No hardcoded enum value; unsupported builds retain the old guard. */
    int64_t crouch=0;
    crouch_toggle_action=0;
    if(api->GetEnumValue("eActionType","ACTION_CROUCH_TOGGLE",&crouch)==DK2ML_OK &&
       crouch>0 && crouch<=INT32_MAX && crouch!=1 && crouch!=ACTION_SPRINT &&
       crouch!=11 && crouch!=ACTION_THROW)
        crouch_toggle_action=(uint32_t)crouch;
    if(api->Log)
        api->Log("Moving Throws: queued Crouch Toggle action=%u",crouch_toggle_action);
    if(v114b) {
        int64_t click_event=0;
        run_client_slot=(const uintptr_t *)api->ResolveSymbol("g_pGameClient");
        run_potential_slot=(const uintptr_t *)api->ResolveSymbol("ActionWP_Client::s_potential");
        run_waypoint_type=(uintptr_t)api->ResolveSymbol("ActionWP_Client::GetType");
        refresh_waypoint_visuals=(void *)api->ResolveSymbol("ActionWP_Client::UpdateVisuals");
        if((uintptr_t)run_client_slot!=image+0x1039c60 ||
           (uintptr_t)run_potential_slot!=image+0x100cf58 ||
           run_waypoint_type!=image+0x97740 ||
           (uintptr_t)refresh_waypoint_visuals!=image+0x9c430 ||
           api->GetFieldOffset("GUI::Item","m_userData")!=848 ||
           api->GetFieldOffset("GUI::sUserData","id")!=8 ||
           api->GetFieldOffset("GUI::sEventParams","owner")!=0 ||
           api->GetFieldOffset("GUI::sEventParams","iParam1")!=16 ||
           api->GetFieldOffset("GameCommon","m_entityPool")!=0x2e8 ||
           api->GetFieldOffset("ActionWP_Client","m_action")!=0x1f0 ||
           api->GetFieldOffset("sActionWP","ownerId")!=0x30 ||
           api->GetFieldOffset("sActionWP","gocode")!=0x38 ||
           api->GetFieldOffset("sActionWP","origin")!=0x3c ||
           api->GetFieldOffset("sActionWP","wpIndex")!=0x48 ||
           api->GetEnumValue("GUI::Events::eEventType","GUI_GAME_WAYPOINT_CLICKED",&click_event)!=DK2ML_OK ||
           click_event!=81 ||
           !hook("GameGUI::WaypointMenu_OnEvent",0xe4c30,defer_body_run_pre,NULL)) return 1;
    }
    smart_native_available=v114b && smart_bind();
    if(api->Log)api->Log("Smart Throws: native trajectory=%s shared budget=%s",
        smart_native_available?"ready":"unavailable",gameplay_smart_budget_available?"ready":"unavailable");
    inline_clip_names=modern;
    load_fire_model=NULL;
    if(v114b) {
        bool ready=bind_fire_pose();
        if(api->Log)api->Log("Moving Suppression: ARES fire pose %s",ready?"ready":"unavailable");
    }
    clip_mask_offset=modern?0x40:0x18;
    clip_additive_offset=modern?0x78:0x50;
    if(modern &&
       (api->GetFieldOffset("Entity_Client","m_pAnimManager")!=0x178 ||
        api->GetFieldOffset("Human_Client","m_prevAnims")!=0x100c ||
        api->GetFieldOffset("KHM::CAnimationManager","m_lRunningAnimations")!=0x6c40 ||
        api->GetFieldOffset("KHM::sRunningAnimation","name")!=0 ||
        api->GetFieldOffset("KHM::sRunningAnimation","pMask")!=clip_mask_offset ||
        api->GetFieldOffset("KHM::sRunningAnimation","bAdditive")!=clip_additive_offset)) return 1;
    if(!hook("Human_Server::OnActionWaypointCollision",modern?(v114b?0x2be4a0:version==114?0x2d5a80:0x2d52d0):0x2aee70,collision_pre,collision_post) ||
       (!modern && !hook("ActionWP_Server::DoAction",0x285840,action_pre,action_post)) ||
       !gameplay_hook_waypoint_movement(api,movement_pre,movement_post) ||
       !hook("Human_Server::Net_SerializeStateWrite",modern?(v114b?0x2a53d0:version==114?0x2bca40:0x2bc2a0):0x2956a0,snapshot_pre,movement_post) ||
       !hook("Human_Server::ProcessCmdGrenadeThrow",modern?(v114b?0x2b35b0:version==114?0x2cbec0:0x2cb710):0x2a3d10,throw_command_pre,NULL) ||
       !hook_release(modern,version,v114b) ||
       !hook("ActionWP_Server::ActionGrenade",modern?(v114b?0x2956d0:version==114?0x2a8070:0x2a78d0):0x286010,
             modern?grenade_action_pre:finish_pre,modern?action_post:NULL) ||
       !hook("Human_Client::Update",modern?(v114b?0xaf0e0:version==114?0xaee80:0xaea10):0xb08a0,client_update_pre,client_update_post) ||
       !hook("KHM::CAnimationManager::UpdateAnimation",modern?(v114b?0x224dc0:version==114?0x230d40:0x230570):0x21cb40,blend_pre,blend_post) ||
       api->Subscribe(DK2ML_EVENT_MAP_LOADED,reset,NULL)!=DK2ML_OK ||
       api->Subscribe(DK2ML_EVENT_FRAME,throw_toggle_frame,NULL)!=DK2ML_OK) return 1;
    return 0;
}
