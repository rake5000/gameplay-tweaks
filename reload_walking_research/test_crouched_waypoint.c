#include <assert.h>
#include <stdbool.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
static bool gameplay_is_115(const DK2ML_API *api) { (void)api; return false; }
static bool install_test_hook(const DK2ML_API *api,DK2ML_PreFn pre,DK2ML_PostFn post) {
    (void)api; (void)pre; (void)post; return true;
}
#define INSTALL_WAYPOINT_MOVEMENT install_test_hook
#define RWM_GAMEPLAY_HOTKEY 1
#include "reload_while_moving.c"

static unsigned reload_notices;
void gameplay_contact_toggle_notice(const char *message) {
    assert(strcmp(message,enabled?"Reload while moving: ON":"Reload while moving: OFF")==0);
    reload_notices++;
}

static unsigned reloads,rejected,stands;
static void test_queue_crouch(void *human,bool crouch) {
    assert(!crouch && (U32(human,0x1fc)&0x20));
    assert(U32(PTR(human,0x1398),0x2c)!=10);
    uint32_t tail=U32(human,0x1218);
    assert(tail-U32(human,0x121c)<32);
    U32(human,0x318+(tail&31)*0x78)=8;
    U32(human,0x1218)=tail+1;
    ++stands;
}
static bool reject_reload(void *human,void *command) {
    assert(U32(command,0)==10 && U32(command,8)==0);
    assert(U32(PTR(human,0x1398),0x2c)!=10);
    ++rejected;
    return true; /* Native command completed, but did not start a reload. */
}
static bool begin_guarded_reload(void *human,void *command) {
    assert(U32(command,0)==10 && U32(command,8)==0);
    assert(U32(PTR(human,0x1398),0x2c)==3);
    U32(PTR(human,0x1398),0x2c)=10;
    return true;
}
static bool begin_reload(void *human,void *command) {
    assert(U32(command,0)==10 && U32(command,8)==0);
    assert((U32(human,0x1fc)&0x21)==0x20);
    U32(PTR(human,0x1398),0x2c)=10;
    U32(human,0x1fc)|=0x18;
    reloads++;
    return false;
}

int main(void) {
    _Alignas(8) unsigned char human[0x1600]={0},action[0x190]={0},
        pool[0x300]={0},item[0x50]={0},definition[0x30]={0};
    uintptr_t h=(uintptr_t)human,a=(uintptr_t)action,server=(uintptr_t)pool;
    uintptr_t actions[]={a};
    server_slot=&server;
    PTR(server,0x2f0)=h;
    PTR(h,0x1398)=(uintptr_t)item;
    PTR(item,0x20)=(uintptr_t)definition;
    item[0x47]=1;
    U32(item,0x2c)=5;
    U32(h,0x15c)=31;
    U32(h,0x180)=105;
    U32(h,0x1538)=1;
    PTR(h,0x1530)=(uintptr_t)actions;
    *(float *)(h+0x290)=0.0014f;
    U32(h,0x1fc)=0x20;
    U32(a,0x16c)=1;
    U32(a,0x13c)=1;
    U32(a,0x170)=2;
    process_reload=begin_reload;
    DK2ML_Regs waypoint={.rcx=a},reload={.rcx=a},move={.rcx=h};

    assert(reload_hotkey.key=='R' && reload_hotkey.modifiers==GT_ALT);
    reload_toggle();
    assert(!enabled && reload_notices==1);
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    reload_toggle();
    assert(enabled && reload_notices==2);
    reload_hotkey.key='K';reload_hotkey.modifiers=GT_CTRL;
    reset_module_settings();
    assert(enabled && reload_hotkey.key=='R' && reload_hotkey.modifiers==GT_ALT);
    U32(h,0x180)=31;
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    U32(h,0x180)=105;
    /* An active reload waypoint can have zero instantaneous movement
       speed even though the trooper has a remaining crouch-walking route. */
    *(float *)(h+0x290)=0;
    assert(crouch_walking_at_reload(h,a));
    actions[0]=0;
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    actions[0]=a;
    U32(h,0x1218)=1;
    U32(h,0x318)=3;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==0);
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    assert(U32(h,0x1218)==1 && U32(h,0x121c)==0 && !reloads);
    U32(h,0x121c)=1;

    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==h);
    /* DK2 1.16 DoAction sets STAND immediately before dispatching ActionReload. */
    __asm__ volatile(".byte 0x83,0x8b,0xfc,0x01,0x00,0x00,0x01" : : "b"(h) : "memory","cc");
    assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL && reload.rax==1);
    action_post(&waypoint,NULL);
    assert(reloads==1 && U32(a,0x188)==CUSTOM_RELOAD && U32(a,0x13c)==1);
    assert((U32(h,0x1fc)&0x61)==0x20 && magazine_reloading(h));
    assert(U32(h,0x15c)==31 && U32(h,0x180)==105);
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && U32(h,0x1fc)==0x20);
    assert(end_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL);
    U32(item,0x2c)=5;
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && U32(h,0x1fc)==0x20);
    puts("PASS: planned crouch reload with zero instantaneous speed; exhausted route, wrong action and busy queue preserve native behavior.");

    /* Native auto crouch: take over an already active reload, retain
       crouch and movement, and issue one native stand only when it ends. */
    U32(a,0x188)=NATIVE_TEMP_CROUCH_RELOAD;
    U32(h,0x1fc)=0x39;U32(item,0x2c)=10;
    U32(h,0x121c)=U32(h,0x1218)=3;
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL); /* No restore binding. */
    queue_crouch=test_queue_crouch;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==h);
    assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL && reload.rax==1);
    action_post(&waypoint,NULL);
    assert(reloads==1 && U32(a,0x188)==CUSTOM_RELOAD &&
           U32(h,0x121c)==3 && U32(h,0x1218)==3);
    assert(end_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL);
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && U32(h,0x1fc)==0x20 && !stands);
    /* A later non-stance order and an exhausted route must not lose
       the temporary crouch restoration. Toggle-off must finish it too. */
    U32(a,0x170)=0;
    U32(h,0x318+3*0x78)=17;U32(h,0x121c)=U32(h,0x1218)=4;
    U32(h,0x15c)=105;enabled=false;
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && !stands);
    /* Native restoration uses exit from state 10, not just state 5. */
    U32(item,0x2c)=11;
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && stands==1);
    assert(U32(h,0x1218)==5 && U32(h,0x318+4*0x78)==8);
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && stands==1);
    U32(h,0x1fc)=0;U32(h,0x121c)=5;
    enabled=true;U32(h,0x15c)=31;U32(a,0x170)=2;

    /* Subsequent intentional posture commands own the stance, even
       when the command has already been consumed before movement. */
    for(unsigned type=7;type<=8;type++) {
        U32(a,0x188)=NATIVE_TEMP_CROUCH_RELOAD;U32(a,0x13c)=1;
        U32(h,0x1fc)=0x39;U32(item,0x2c)=10;
        assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==h);
        assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL);
        action_post(&waypoint,NULL);
        assert(end_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL);
        uint32_t tail=U32(h,0x1218);
        U32(h,0x318+(tail&31)*0x78)=type;
        U32(h,0x1218)=U32(h,0x121c)=tail+1;
        U32(h,0x1fc)=type==7?0x20:0;
        assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && stands==1);
        U32(item,0x2c)=5;U32(a,0x170)=0;
        assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && stands==1);
        assert(U32(h,0x1fc)==(type==7?0x20u:0u));
        U32(a,0x170)=2;
    }
    puts("PASS: native temporary crouch moves, restores once and yields to newer stance orders");
    /* Native state 3 has already begun reloading. Release its own stop
       and aim locks without issuing a duplicate reload. */
    U32(a,0x188)=3;U32(h,0x1fc)=0x39;U32(item,0x2c)=10;
    U32(h,0x121c)=U32(h,0x1218)=4;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==h);
    assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL && reload.rax==1);
    action_post(&waypoint,NULL);
    assert(reloads==1 && U32(a,0x188)==CUSTOM_RELOAD && !(U32(h,0x1fc)&1));
    assert(end_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL);
    U32(item,0x2c)=5;U32(a,0x170)=0;
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && U32(h,0x1fc)==0x20);
    U32(a,0x170)=2;

    /* A rejected synthetic crouch reload restores only the provisional
       stop bit and lets native ActionReload and ActionReloadEnd run. */
    U32(a,0x188)=0;U32(h,0x1fc)=0x21;process_reload=reject_reload;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==h);
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    action_post(&waypoint,NULL);
    assert(rejected==1 && U32(a,0x188)==0 && U32(h,0x1fc)==0x21);
    assert(end_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);

    /* A guarded sprint reload that fails must not consume the waypoint
       or replace it with a sprint. A successful one retains run intent. */
    U32(h,0x1fc)=0x41;U32(h,0x204)=70;U32(item,0x2c)=3;
    U32(h,0x1218)=5;U32(h,0x318+4*0x78)=23;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && U32(h,0x121c)==5);
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    action_post(&waypoint,NULL);
    assert(rejected==2 && U32(a,0x188)==0 && U32(a,0x13c)==1 &&
           U32(h,0x1fc)==0x41 && U32(h,0x121c)==4 && U32(h,0x1218)==5);
    assert(end_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    process_reload=begin_guarded_reload;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && U32(h,0x121c)==5);
    assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL && reload.rax==0);
    action_post(&waypoint,NULL);
    assert(U32(a,0x188)==CUSTOM_RELOAD && U32(a,0x13c)==8 &&
           (U32(h,0x1fc)&0x40) && U32(item,0x2c)==10);
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && !(U32(h,0x1fc)&0x40));
    move_post(&move,NULL);
    assert(U32(h,0x1fc)&0x40);
    U32(item,0x2c)=5;
    assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && !move.scratch[0] &&
           (U32(h,0x1fc)&0x40));
    puts("PASS: native state 3 adoption, rejected reload fallback and accepted guarded sprint reload");

    /* 116 runtime regression: collision dispatches ActionReload directly,
       with no DoAction pre/post to clear the reload-owned stop flag. */
    DK2ML_Regs collision={.rcx=h,.rdx=a};
    U32(h,0x15c)=52;U32(h,0x180)=117;
    for(unsigned scenario=0;scenario<4;scenario++) {
        memset(facing_watch,0,sizeof facing_watch);
        U32(a,0x13c)=1;U32(a,0x188)=0;U32(a,0x170)=2;U32(a,0x174)=0;
        U32(h,0x1fc)=scenario==1?0x41:0x40;
        U32(h,0x204)=70;U32(h,0x208)=0;
        U32(h,0x15c)=52;U32(h,0x180)=117;
        U32(item,0x2c)=3;U32(h,0x121c)=1;U32(h,0x1218)=2;
        U32(h,0x318+0x78)=23;
        process_reload=scenario==2?reject_reload:begin_guarded_reload;
        assert(collision_pre(&collision,NULL)==DK2ML_CALL_ORIGINAL);
        assert(running_transition_human==h && running_transition_action==a);
        assert(running_transition_was_moving==(scenario!=1));
        /* Native collision retires the old sprint and sets STAND. */
        U32(h,0x1fc)=1;U32(h,0x204)=0;
        U32(h,0x1218)=U32(h,0x121c)=1;
        U32(h,0x15c)=scenario==3?117:60;
        if(scenario==2) {
            assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
            assert(U32(a,0x13c)==1 && U32(a,0x188)==0 && (U32(h,0x1fc)&1));
        } else {
            assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL && reload.rax==0);
            assert(U32(a,0x13c)==8 && U32(a,0x188)==CUSTOM_RELOAD);
            assert(U32(h,0x1fc)==(scenario==0?0x40u:0x41u));
            assert(U32(item,0x2c)==10);
        }
        collision_post(&collision,NULL);
        assert(!running_transition_human && !running_transition_action && !running_transition_was_moving);
        if(scenario==0) {
            assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && !(U32(h,0x1fc)&0x41));
            move_post(&move,NULL);
            assert(U32(h,0x1fc)==0x40);
            U32(item,0x2c)=5;
            assert(move_pre(&move,NULL)==DK2ML_CALL_ORIGINAL && !move.scratch[0]);
            assert(U32(h,0x1fc)==0x40);
        }
    }
    puts("PASS: direct collision sprint reload releases only its own stop; rejected reload, prior stop and route end are preserved");

    // Check action identity and inventory membership before reading weapon state.
    uintptr_t waypoint_vtable[]={0,123};
    PTR(a,0)=(uintptr_t)waypoint_vtable;
    U32(h,0x10)=U32(a,0x16c)=1;
    U32(a,0x10)=2; U32(a,0x170)=2; U32(a,0x188)=CUSTOM_RELOAD;
    U32(h,0x1fc)=0; U32(h,0x1230)=0;
    PTR(h,0x1398)=1;
    U32(a,0x13c)=1;
    assert(!gameplay_reload_completed_run(h,123));
    U32(a,0x13c)=8;
    assert(!gameplay_reload_completed_run(h,123));
    PTR(h,0x1398)=PTR(h,0x12c0+8)=(uintptr_t)item;
    U32(item,0x2c)=10;
    assert(!gameplay_reload_completed_run(h,123));
    U32(item,0x2c)=5;
    assert(gameplay_reload_completed_run(h,123)==2);
    puts("PASS: completed reload visual sync requires a live owned magazine and Run marker");

    memset(facing_watch,0,sizeof facing_watch);
    U32(h,0x1218)=U32(h,0x121c)=0;
    U32(h,0x15c)=2; U32(h,0x180)=8;
    U32(h,0x1fc)=0x18; U32(h,0x200)=2;
    U32(a,0x13c)=6;
    U32(item,0x2c)=10;
    assert(gameplay_can_move_reload(h));
    FacingWatch *watch=watch_facing(h);
    assert(watch);
    watch->reload_locks=0x10;
    assert(gameplay_reload_allows_look(h));
    assert(!watch->reload_locks && U32(h,0x1fc)==8 && U32(h,0x200)==2);
    U32(h,0x1fc)|=0x10;
    U32(item,0x2c)=5;
    finish_facing_watch(h);
    assert(!gameplay_reload_allows_look(h) && U32(h,0x1fc)==0x18);
    _Alignas(8) unsigned char pie[0x190]={0};
    uintptr_t route[]={(uintptr_t)pie,a};
    PTR(h,0x1530)=(uintptr_t)route;
    U32(h,0x1538)=2;
    U32(pie,0x13c)=6; U32(pie,0x170)=2;
    U32(a,0x13c)=1; U32(a,0x188)=0; U32(a,0x170)=0;
    U32(h,0x200)=0; U32(h,0x1fc)=0; U32(item,0x2c)=3;
    process_reload=begin_guarded_reload;
    collision_pre(&collision,NULL);
    assert(walking_look_reload==a);
    route[0]=a; route[1]=(uintptr_t)pie;
    U32(a,0x170)=2; U32(h,0x1fc)=1;
    assert(reload_pre(&reload,NULL)==DK2ML_SKIP_ORIGINAL && !(U32(h,0x1fc)&1));
    collision_post(&collision,NULL);
    assert(!walking_look_reload && gameplay_reload_allows_look(h));

    enabled=false;
    U32(item,0x2c)=10;
    assert(!gameplay_can_move_reload(h) && gameplay_reload_preserves_look(h));
    assert(gameplay_reload_allows_look(h));
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);

}
