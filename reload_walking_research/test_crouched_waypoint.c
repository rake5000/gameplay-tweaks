#include <assert.h>
#define RWM_GAMEPLAY_HOTKEY 1
#include "reload_while_moving.c"

static unsigned reload_notices;
void gameplay_contact_toggle_notice(const char *message) {
    assert(strcmp(message,enabled?"Reload while moving: ON":"Reload while moving: OFF")==0);
    reload_notices++;
}

static unsigned reloads;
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
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    crouched_waypoint_reloads=true;
    U32(h,0x180)=31;
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    U32(h,0x180)=105;
    *(float *)(h+0x290)=0;
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    *(float *)(h+0x290)=0.0014f;
    U32(h,0x1218)=1;
    U32(h,0x318)=3;
    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==0);
    assert(reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL);
    assert(U32(h,0x1218)==1 && U32(h,0x121c)==0 && !reloads);
    U32(h,0x121c)=1;

    assert(action_pre(&waypoint,NULL)==DK2ML_CALL_ORIGINAL && waypoint.scratch[0]==h);
    /* 114-B DoAction sets STAND immediately before dispatching ActionReload. */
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
    puts("114-B crouch reload: planned reload keeps crouch gait and route; stationary, parked and busy cases preserve native behavior.");
}
