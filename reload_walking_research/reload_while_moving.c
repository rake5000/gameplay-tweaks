#include <windows.h>
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
DK2ML_PLUGIN_MANIFEST(3, "Reload While Moving", "0.1.8", "Rake5000", "", 112);
__declspec(dllexport) const char *DESCRIPTION = "Standing troops keep moving during magazine reloads; crouch walking is supported at planned reload waypoints on 114-B. Running is limited to walking until the reload finishes.";
static const DK2ML_API *api;
static uintptr_t image;
static uintptr_t human_get_type;
static const uintptr_t *server_slot;
static const uintptr_t *input_slot;
static bool enabled = true;
#ifdef RWM_GAMEPLAY_HOTKEY
#include "../gameplay_tweaks/hotkeys.h"
static GT_Hotkey reload_hotkey={.key='R',.modifiers=GT_ALT,.default_key='R',.default_modifiers=GT_ALT};
extern void gameplay_contact_toggle_notice(const char *message);
#endif
static bool crouched_waypoint_reloads;
static wchar_t config[MAX_PATH];
static bool (*imgui_checkbox)(const char *,bool *);
static void (*imgui_text)(const char *,...);
typedef struct {float x,y;} RwmVec2;
static bool (*imgui_button_ex)(const char *,const RwmVec2 *,int);
static bool (*imgui_button)(const char *,const RwmVec2 *);
static char recovery_message[144];
static bool (*process_reload)(void *, void *);
/* 114-B ActionReload/ActionReloadEnd call this exact native stance queue. */
static void (*queue_crouch)(void *,bool);
/* Scoped to a native waypoint transition, never retained across player orders. */
static _Thread_local uintptr_t running_transition_human;
static _Thread_local uintptr_t running_transition_action;
#define U32(p,o) (*(uint32_t *)((uintptr_t)(p)+(o)))
#define PTR(p,o) (*(uintptr_t *)((uintptr_t)(p)+(o)))
#define CUSTOM_RELOAD 0x524c
#define NATIVE_TEMP_CROUCH_RELOAD 2u
static uintptr_t owner(uintptr_t action) {
    uintptr_t server=*server_slot;
    if (!server) return 0;
    uint32_t id=U32(action,0x16c);
    if (id>=65536) return 0;
    return PTR(server,0x2e8+(uintptr_t)id*8);
}
static bool cyclic_loading(uintptr_t item) {
    /* Native Firearm::Reload queries this same named equipment parameter.
       +0x47 is m_shootsBullets, NOT a cyclic-loading flag. */
    uint32_t count=U32(item,0x18);
    uintptr_t params=PTR(item,0x10);
    if(count>4096 || (count && !params)) return true;
    for(uint32_t i=0;i<count;++i) {
        uintptr_t p=params+(uintptr_t)i*0x28;
        if(U32(p,0x20)==0x3ff0ba17u) return *(float *)(p+0x24)!=0.0f;
    }
    return false;
}
static bool eligible_magazine(uintptr_t h) {
    if (!h || U32(h,0x138)!=0 || U32(h,0x1230)!=0) return false;
    uintptr_t item=PTR(h,0x1398);
    if (!item) return false;
    uint32_t state=U32(item,0x2c);
    if (state!=3 && state!=5 && state!=10) return false;
    uintptr_t templ=PTR(item,0x20);
    /* Only firearms using magazines; exclude launchers and cyclic loading. */
    return templ && U32(templ,0x20)==0 && *(uint8_t *)(item+0x47) &&
        !*(uint8_t *)(item+0x44) && !cyclic_loading(item);
}
static bool eligible(uintptr_t h) {
    return eligible_magazine(h) && !(U32(h,0x1fc)&0x20);
}
static bool magazine_reloading(uintptr_t h) {
    return eligible_magazine(h) && U32(PTR(h,0x1398),0x2c)==10;
}
static bool reloading(uintptr_t h) {
    return magazine_reloading(h) && !(U32(h,0x1fc)&0x20);
}
/* Moving reloads must not inherit body-facing ownership from a retired pie.
   Never clear an active pie, anonymous lock, or another action's lock. */
static bool release_retired_pie_view(uintptr_t h) {
    if(!(U32(h,0x1fc)&8)) return false;
    uint32_t id=U32(h,0x200);
    uintptr_t server=*server_slot;
    if(!id || id>=12000 || !server) return false;
    uintptr_t a=PTR(server,0x2e8+(uintptr_t)id*8);
    if(!a || U32(a,0x10)!=id || U32(a,0x16c)!=U32(h,0x10)) return false;
    uint32_t type=U32(a,0x13c);
    if(type<4 || type>6) return false;
    uint32_t count=U32(h,0x1538);uintptr_t actions=PTR(h,0x1530);
    if(count>256 || (count && !actions)) return false;
    bool listed=false;
    for(uint32_t i=0;i<count;++i) if(PTR(actions,(uintptr_t)i*8)==a) listed=true;
    if(listed && !(U32(a,0x170)&1)) return false;
    U32(h,0x1fc)&=~8u;
    U32(h,0x200)=0;
    return true;
}
/* Follow only actual moving reloads, until their normal weapon state ends.
   The identity checks prevent a reused entity/weapon address inheriting work. */
static bool safe_facing_cleanup(uintptr_t h,bool allow_sprint) {
    if(!h || U32(h,0x138)!=0 || U32(h,0x1230)!=0) return false;
    uint32_t head=U32(h,0x121c),n=U32(h,0x1218)-head;
    if(n>32) return false;
    for(uint32_t i=0;i<n;++i) {
        uint32_t type=U32(h,0x318+((head+i)&31)*0x78);
        if(!allow_sprint || (type!=23 && type!=17)) return false;
    }
    uint32_t count=U32(h,0x1538);uintptr_t actions=PTR(h,0x1530);
    if(count>256 || (count && !actions)) return false;
    for(uint32_t i=0;i<count;++i) {
        uintptr_t a=PTR(actions,(uintptr_t)i*8);
        if(!a) return false;
        if((U32(a,0x170)&3)!=2) continue;
        uint32_t type=U32(a,0x13c);
        if(type>=4 && type<=6) continue;
        if(allow_sprint && (type==8 || (type==1 && U32(a,0x188)==CUSTOM_RELOAD))) continue;
        return false;
    }
    return true;
}
static bool cleanup_native_reload_locks(uintptr_t h,uint32_t captured) {
    if(!captured || !safe_facing_cleanup(h,true)) return false;
    uint32_t mask=captured&0x18;
    /* Native reload-end always releases its aim lock. A later pie may own
       the view lock now, in which case that view ownership must survive. */
    if(U32(h,0x200)!=0) mask&=~8u;
    uint32_t before=U32(h,0x1fc);U32(h,0x1fc)=before&~mask;
    return U32(h,0x1fc)!=before;
}
static bool recover_idle_aim(uintptr_t h) {
    if(!eligible(h) || reloading(h) || (U32(h,0x1fc)&0x40) ||
       !safe_facing_cleanup(h,false) || U32(h,0x200)!=0 ||
       (U32(h,0x1fc)&0x18)!=0x18) return false;
    U32(h,0x1fc)&=~0x18u;return true;
}
static void recover_selected(void) {
    if(api->IsReplaying() || api->GetGameState()!=8) {
        strcpy(recovery_message,"Open a live mission and select the affected trooper.");return;
    }
    uintptr_t input=*input_slot,server=*server_slot;
    if(!input || !server) {strcpy(recovery_message,"No selected live trooper.");return;}
    uint32_t id=U32(input,8);uintptr_t h=id>0 && id<12000?PTR(server,0x2e8+(uintptr_t)id*8):0;
    bool repaired=h && PTR(PTR(h,0),8)==human_get_type && U32(h,0x10)==id && recover_idle_aim(h);
    strcpy(recovery_message,repaired?"Released stuck aim. Resume to update the pose.":"No matching idle aim lock on the selected trooper.");
}
typedef struct FacingWatch {
    uintptr_t human,item;
    uint32_t id,reload_locks,stance_tail;
    bool restore_standing;
} FacingWatch;
static FacingWatch facing_watch[64];
static FacingWatch *watch_facing(uintptr_t h) {
    if(!magazine_reloading(h)) return NULL;
    FacingWatch *free_watch=NULL;
    for(unsigned i=0;i<64;++i) {
        FacingWatch *w=&facing_watch[i];
        if(w->human==h) {
            if(w->item==PTR(h,0x1398) && w->id==U32(h,0x10)) return w;
            free_watch=w;break;
        }
        if(!w->human && !free_watch) free_watch=w;
    }
    if(free_watch) *free_watch=(FacingWatch){.human=h,.item=PTR(h,0x1398),.id=U32(h,0x10)};
    return free_watch;
}
/* Native temporary crouch owns only its own stand restoration. The command
   queue's monotonic tail also exposes stance commands already consumed
   before UpdateWaypointsMove. A reset or overwritten history yields to
   the newer player/native order rather than guessing its intent. */
static void observe_stance_orders(FacingWatch *w,uintptr_t h) {
    if(!w->restore_standing)return;
    uint32_t tail=U32(h,0x1218),n=tail-w->stance_tail;
    if((U32(h,0x1fc)&0x60)!=0x20 || n>32) {
        w->restore_standing=false;return;
    }
    for(uint32_t i=0;i<n;++i) {
        uint32_t type=U32(h,0x318+((w->stance_tail+i)&31)*0x78);
        /* CmdQueueCrouch(true/false) creates native commands 7/8. */
        if(type==7 || type==8) {w->restore_standing=false;break;}
    }
    w->stance_tail=tail;
}
/* Temporary #33 tracing. No posture, command or waypoint writes. */
static bool reload_trace;
static unsigned reload_trace_records;
static _Thread_local bool reload_trace_synthetic;
enum { TRACE_WAYPOINT, TRACE_TAKEOVER_PRE, TRACE_TAKEOVER_POST, TRACE_END,
       TRACE_COMMAND_PRE, TRACE_COMMAND_POST, TRACE_MOVEMENT, TRACE_SITE_COUNT,
       RELOAD_TRACE_LIMIT=512 };
typedef struct ReloadTrace {
    uintptr_t human,item;
    uint32_t id,flags,weapon,head,tail,cmd[3],action,state,synthetic,active;
    uint32_t route_index,route_count,first_action;
    uint32_t quantity,capacity,closed_bolt;
    float speed,target_speed;
} ReloadTrace;
static ReloadTrace reload_trace_seen[64][TRACE_SITE_COUNT];
static void trace_reload(unsigned site,uintptr_t h,uintptr_t a) {
    static const char *const names[]={"waypoint-pre","takeover-before","takeover-after",
        "waypoint-end","command-pre","command-post","movement"};
    if(!reload_trace || !api || !api->Log || !h ||
       reload_trace_records>=RELOAD_TRACE_LIMIT) return;
    uint32_t id=U32(h,0x10);
    uintptr_t server=server_slot?*server_slot:0;
    if(!server || !id || id>=12000 || PTR(server,0x2e8+(uintptr_t)id*8)!=h ||
       U32(h,0x138)!=0 || U32(h,0x1230)!=0) return;
    ReloadTrace *seen=reload_trace_seen[id%64u];
    if(site==TRACE_MOVEMENT && (seen[TRACE_MOVEMENT].human!=h ||
       seen[TRACE_MOVEMENT].id!=id || !seen[TRACE_MOVEMENT].active)) return;
    ReloadTrace v;
    memset(&v,0,sizeof v);
    v.human=h;v.id=id;v.item=PTR(h,0x1398);v.weapon=UINT32_MAX;
    for(unsigned i=0;v.item && i<27;++i) {
        if(PTR(h,0x12c0+i*8)==v.item) {
            v.weapon=U32(v.item,0x2c);
            if(site!=TRACE_MOVEMENT && eligible_magazine(h)) {
                v.quantity=U32(v.item,0x3c)&0xffffu;
                v.capacity=*(const uint16_t *)(v.item+0x4a);
                v.closed_bolt=*(const uint8_t *)(v.item+0x46);
            }
            break;
        }
    }
    v.flags=U32(h,0x1fc);v.head=U32(h,0x121c);v.tail=U32(h,0x1218);
    uint32_t n=v.tail-v.head;
    for(unsigned i=0;i<3;++i)
        v.cmd[i]=n<=32 && i<n?U32(h,0x318+((v.head+i)&31)*0x78):UINT32_MAX;
    v.state=UINT32_MAX;
    if(a && U32(a,0x16c)==id) {
        v.action=U32(a,0x10);v.state=U32(a,0x188);
    }
    /* Speed and route are useful at decisions, but changing every movement
       tick must not exhaust the existing bounded trace. */
    if(site!=TRACE_MOVEMENT) {
        v.route_index=U32(h,0x15c);v.route_count=U32(h,0x180);
        v.speed=*(const float *)(h+0x290);v.target_speed=*(const float *)(h+0x298);
        uintptr_t actions=PTR(h,0x1530);
        uint32_t count=U32(h,0x1538);
        if(actions && count && count<=256 && PTR(actions,0))
            v.first_action=U32(PTR(actions,0),0x10);
    }
    v.synthetic=(unsigned)reload_trace_synthetic;
    v.active=1;
    if(site==TRACE_MOVEMENT && v.weapon!=10 && !(v.flags&0x20)) v.active=0;
    if(site!=TRACE_MOVEMENT) {
        /* Observe subsequent movement/stance changes, even for native auto reload. */
        ReloadTrace *watch=&seen[TRACE_MOVEMENT];
        if(watch->human!=h || watch->id!=id || !watch->active) {
            memset(watch,0,sizeof *watch);watch->human=h;watch->id=id;watch->active=1;
        }
    }
    if(!memcmp(&seen[site],&v,sizeof v)) return;
    seen[site]=v;
    ++reload_trace_records;
    api->Log("RELOAD-POSTURE %s enabled=%u synthetic=%u human=%u action=%u state=0x%x flags=0x%x weapon=%u queue=%u/%u cmds=%u,%u,%u route=%u/%u first=%u speed=%.6f target=%.6f ammo=%u/%u closedBolt=%u",
             names[site],(unsigned)enabled,v.synthetic,id,v.action,v.state,
             v.flags,v.weapon,v.head,v.tail,v.cmd[0],v.cmd[1],v.cmd[2],
             v.route_index,v.route_count,v.first_action,(double)v.speed,(double)v.target_speed,
             v.quantity,v.capacity,v.closed_bolt);
    if(reload_trace_records==RELOAD_TRACE_LIMIT)
        api->Log("RELOAD-POSTURE trace cap reached; restart mission for fresh trace");
}
static int trace_process_reload_pre(DK2ML_Regs *r,void *u) {
    (void)u;r->scratch[0]=r->rcx;
    trace_reload(TRACE_COMMAND_PRE,r->rcx,0);
    return DK2ML_CALL_ORIGINAL;
}
static void trace_process_reload_post(DK2ML_Regs *r,void *u) {
    (void)u;
    trace_reload(TRACE_COMMAND_POST,r->scratch[0],0);
}
static void reset_facing_watch(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;memset(facing_watch,0,sizeof(facing_watch));
    memset(reload_trace_seen,0,sizeof reload_trace_seen);
    reload_trace_records=0;
}
static bool has_route_to_walk(uintptr_t h) {
    return U32(h,0x15c)<U32(h,0x180);
}
static bool crouch_walking_at_reload(uintptr_t h,uintptr_t a) {
    if(!crouched_waypoint_reloads || !eligible_magazine(h) ||
       (U32(h,0x1fc)&0x60)!=0x20 || (U32(a,0x170)&3)!=2 ||
       !has_route_to_walk(h)) return false;
    uintptr_t actions=PTR(h,0x1530);
    uint32_t count=U32(h,0x1538);
    return count>0 && count<=256 && actions && PTR(actions,0)==a;
}
static void finish_facing_watch(uintptr_t h) {
    for(unsigned i=0;i<64;++i) {
        FacingWatch *w=&facing_watch[i];
        if(w->human!=h) continue;
        if(w->id!=U32(h,0x10) || (!enabled && !w->reload_locks && !w->restore_standing)) {
            w->human=0;return;
        }
        observe_stance_orders(w,h);
        if(w->item!=PTR(h,0x1398) || !magazine_reloading(h)) {
            cleanup_native_reload_locks(h,w->reload_locks);
            if(enabled) release_retired_pie_view(h);
            /* No waypoint pointer survives takeover. Restore through the
               same native command as ActionReloadEnd, after reload ends. */
            if(w->restore_standing && w->item==PTR(h,0x1398) && queue_crouch &&
               U32(h,0x138)==0 && U32(h,0x1230)==0 && (U32(h,0x1fc)&0x60)==0x20) {
                uint32_t queued=U32(h,0x1218)-U32(h,0x121c);
                if(queued==32)return; /* Retry when the native queue has room. */
                if(queued<32) {
                    w->restore_standing=false;
                    queue_crouch((void *)h,false);
                    if(reload_trace && api && api->Log)
                        api->Log("RELOAD-POSTURE restore-stand human=%u",w->id);
                }
            }
            w->human=0;
        } else if(enabled && !(U32(h,0x1fc)&1) && has_route_to_walk(h) &&
                  U32(h,0x200)==0 && cleanup_native_reload_locks(h,w->reload_locks)) {
            w->reload_locks=0;
        }
        return;
    }
}
static int collision_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    r->scratch[0]=running_transition_human;r->scratch[1]=running_transition_action;
    running_transition_human=0;running_transition_action=0;
    uintptr_t h=r->rcx,a=r->rdx;
    if(enabled && a && U32(a,0x13c)==1 && U32(a,0x174)==0 &&
       owner(a)==h && eligible(h) && (U32(h,0x1fc)&0x40) &&
       U32(h,0x204)==70 && U32(h,0x208)==0) {
        running_transition_human=h;running_transition_action=a;
    }
    r->scratch[2]=running_transition_human;r->scratch[3]=running_transition_action;
    return DK2ML_CALL_ORIGINAL;
}
static void collision_post(DK2ML_Regs *r,void *u) {
    (void)u;uintptr_t h=r->scratch[2],a=r->scratch[3];
    /* Native collision can defer DoAction until the end of Human::Update.
       Preserve running only when this exact reload was actually triggered. */
    if(h && U32(a,0x13c)==1 && (U32(a,0x170)&3)==2 &&
       U32(h,0x1218)==U32(h,0x121c) && eligible(h)) {
        U32(h,0x1fc)|=0x40;U32(h,0x204)=70;U32(h,0x208)=0;
    }
    running_transition_human=r->scratch[0];running_transition_action=r->scratch[1];
}
static void changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(config[0]) WritePrivateProfileStringW(L"Plugin",L"Enabled",enabled?L"1":L"0",config);
}
#ifdef RWM_GAMEPLAY_HOTKEY
static void reload_toggle(void) {
    enabled=!enabled;
    changed(NULL,NULL);
    const char *message=enabled?"Reload while moving: ON":"Reload while moving: OFF";
    gameplay_contact_toggle_notice(message);
    if(api && api->Log)api->Log("%s",message);
}
static void reload_toggle_frame(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;
    if(gt_hotkey_poll(&reload_hotkey,api->IsGameFocused()!=0,api->IsGameMenuOpen()!=0))
        reload_toggle();
}
#endif
#ifndef RWM_SETTINGS_TITLE
#define RWM_SETTINGS_TITLE "Reload While Moving"
#define RWM_RELOAD_LABEL "Enable moving reloads"
#endif
static void draw_module_settings(void) {
    r5k_settings_heading(api,imgui_text,RWM_SETTINGS_TITLE,false);
#ifdef RWM_GAMEPLAY_HOTKEY
    if(imgui_checkbox(RWM_RELOAD_LABEL "###reload_moving_enabled",&enabled))changed(NULL,NULL);
    gt_draw_binding(&reload_hotkey,"Toggle Reload While Moving","gt_reload_binding");
#else
    if(imgui_checkbox(RWM_RELOAD_LABEL,&enabled))changed(NULL,NULL);
#endif
#ifdef RWM_DRAW_RELATED_SETTINGS
    RWM_DRAW_RELATED_SETTINGS();
#endif
    /* Retain the recovery routine for diagnostics, without a menu button. */
    (void)recover_selected;
}
static void reset_module_settings(void){
 enabled=true;changed(NULL,NULL);
#ifdef RWM_GAMEPLAY_HOTKEY
 gt_hotkey_reset(&reload_hotkey);
#endif
#ifdef RWM_RESET_RELATED_SETTINGS
 RWM_RESET_RELATED_SETTINGS();
#endif
}
static const R5K_ResettableSettingsModule settings_module={
 {sizeof(R5K_ResettableSettingsModule),RWM_SETTINGS_TITLE,draw_module_settings},reset_module_settings
};
/* Scope movement release to this exact native action invocation. */
static int action_pre(DK2ML_Regs *r,void *u) {
    (void)u; uintptr_t a=r->rcx;
    r->scratch[0]=0; r->scratch[3]=0;
    if (!enabled || U32(a,0x13c)!=1 || U32(a,0x174)!=0) return DK2ML_CALL_ORIGINAL;
    uintptr_t h=owner(a);
    bool crouch_walking=crouch_walking_at_reload(h,a);
    if (!crouch_walking && !eligible(h)) return DK2ML_CALL_ORIGINAL;
    /* Other queued operations retain their normal ordering. */
    uint32_t tail=U32(h,0x1218),head=U32(h,0x121c);
    if(tail!=head) {
        uintptr_t cmd=h+0x318+(head&31)*0x78;
        if(tail-head!=1 || U32(cmd,0)!=23 || !(U32(h,0x1fc)&0x40)) return DK2ML_CALL_ORIGINAL;
        /* The sole persistent sprint command otherwise prevents DoAction from
           reaching the reload. Consume that command, retaining native run intent. */
        U32(h,0x121c)=head+1; r->scratch[3]=(uint64_t)head+1;
    }
    r->scratch[0]=h; r->scratch[1]=crouch_walking?0:U32(h,0x1fc)&1; r->scratch[2]=a;
    return DK2ML_CALL_ORIGINAL;
}
static void action_post(DK2ML_Regs *r,void *u) {
    (void)u;
    uintptr_t h=r->scratch[0],a=r->scratch[2];
    if(!h) return;
    if(U32(a,0x188)==CUSTOM_RELOAD) {
        if(!r->scratch[1]) U32(h,0x1fc)&=~1u;
    } else if(r->scratch[3] && U32(h,0x121c)==(uint32_t)r->scratch[3]) {
        /* If native processing deferred this action, put its sprint command back. */
        U32(h,0x121c)=(uint32_t)(r->scratch[3]-1);
    }
}
static int reload_pre(DK2ML_Regs *r,void *u) {
    (void)u; uintptr_t a=r->rcx;
    if(reload_trace) trace_reload(TRACE_WAYPOINT,owner(a),a);
    if(!enabled || U32(a,0x174)!=0) return DK2ML_CALL_ORIGINAL;
    uintptr_t h=owner(a);
    bool crouch_walking=crouch_walking_at_reload(h,a);
    if((!crouch_walking && !eligible(h)) || U32(h,0x1218)!=U32(h,0x121c)) return DK2ML_CALL_ORIGINAL;
    /* State 2 has already queued and performed the temporary crouch.
       Adopt its active reload only if we can preserve native restoration. */
    bool temporary_crouch=crouched_waypoint_reloads && U32(a,0x188)==NATIVE_TEMP_CROUCH_RELOAD;
    FacingWatch *w=NULL;
    if(temporary_crouch &&
       (!crouch_walking || !queue_crouch || !(w=watch_facing(h))))
        return DK2ML_CALL_ORIGINAL;
    /* Use the game's normal reload handler, including voice, timing and network event.
       A local non-waiting command avoids injecting stop/resume or crouch commands. */
    uint64_t command[15]={0};
    *(uint32_t *)command=10;
    bool resume_running=(U32(h,0x1fc)&0x40)!=0 ||
        (running_transition_human==h && running_transition_action==a);
    uint32_t state=U32(a,0x188);
    uint32_t inherited_locks=state>=1 && state<=3 && U32(h,0x200)==0?(U32(h,0x1fc)&0x18):0;
    /* DoAction may already have set the stop flag for this waypoint.
       Start the magazine reload with the crouch gait still active. */
    uint32_t stop=U32(h,0x1fc)&1u;
    if(crouch_walking) U32(h,0x1fc)&=~1u;
    uint32_t previous_flags=U32(h,0x1fc);
    uintptr_t item=PTR(h,0x1398);
    trace_reload(TRACE_TAKEOVER_PRE,h,a);
    /* Native state 3 may already own a running magazine reload. Do not
       submit a second command in that case. */
    if(!magazine_reloading(h)) {
        bool previous_synthetic=reload_trace_synthetic;
        reload_trace_synthetic=true;
        process_reload((void *)h,command);
        reload_trace_synthetic=previous_synthetic;
    }
    /* Command completion is not reload acceptance (e.g. full magazine).
       Leave the waypoint native unless the same magazine is reloading. */
    if(PTR(h,0x1398)!=item || !magazine_reloading(h)) {
        if(crouch_walking) U32(h,0x1fc)=(U32(h,0x1fc)&~1u)|stop;
        trace_reload(TRACE_TAKEOVER_POST,h,a);
        return DK2ML_CALL_ORIGINAL;
    }
    if(U32(h,0x200)==0) inherited_locks|=U32(h,0x1fc)&~previous_flags&0x18;
    U32(a,0x188)=CUSTOM_RELOAD;
    trace_reload(TRACE_TAKEOVER_POST,h,a);
    release_retired_pie_view(h);
    if(!w)w=watch_facing(h);
    if(w) {
        w->reload_locks|=inherited_locks;
        if(temporary_crouch) {
            w->restore_standing=true;
            w->stance_tail=U32(h,0x1218);
        }
    }
    if(resume_running) {
        /* Replace the completed reload action with a native running action.
           It keeps the engine's sprint-toggle/cancellation lifecycle alive.
           ProcessCmdSprinting is held until the weapon finishes reloading. */
        U32(a,0x13c)=8;
        U32(h,0x1fc)|=0x40;U32(h,0x204)=70;U32(h,0x208)=0;
    }
    DK2ML_SetResult(r,resume_running?0:1);
    return DK2ML_SKIP_ORIGINAL;
}
static int end_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    if(reload_trace) trace_reload(TRACE_END,owner(r->rcx),r->rcx);
    if(U32(r->rcx,0x188)!=CUSTOM_RELOAD) return DK2ML_CALL_ORIGINAL;
    DK2ML_SetResult(r,1); return DK2ML_SKIP_ORIGINAL;
}
#ifdef INSTALL_WAYPOINT_MOVEMENT
uint32_t gameplay_reload_completed_run(uintptr_t h,uintptr_t waypoint_type) {
    if(!enabled || !h || !waypoint_type) return 0;
    uintptr_t actions=PTR(h,0x1530);
    uint32_t count=U32(h,0x1538);
    if(!actions || !count || count>256) return 0;
    uintptr_t a=PTR(actions,0);
    if(!a || !PTR(a,0) || PTR(PTR(a,0),8)!=waypoint_type ||
       U32(a,0x16c)!=U32(h,0x10) || U32(a,0x13c)!=8 ||
       (U32(a,0x170)&3)!=2 || U32(a,0x188)!=CUSTOM_RELOAD) return 0;
    /* SetEquippedItem takes the pointer from the human's native inventory.
       Check ownership before reading weapon state on the client update path. */
    uintptr_t item=PTR(h,0x1398);
    if(!item) return 0;
    for(unsigned slot=0;slot<27;slot++) {
        if(PTR(h,0x12c0+slot*8)==item)
            return eligible(h) && U32(item,0x2c)!=10 ? U32(a,0x10) : 0;
    }
    return 0;
}
#endif
/* Native sprint intent stays intact outside the movement calculation. Nothing is
   restored on a later frame, so a new walk/stop order cannot be overwritten. */
static int move_pre(DK2ML_Regs *r,void *u) {
    (void)u; uintptr_t h=r->rcx; r->scratch[0]=0;
    finish_facing_watch(h);
    trace_reload(TRACE_MOVEMENT,h,0);
    if(!enabled || !reloading(h) || !(U32(h,0x1fc)&0x40)) return DK2ML_CALL_ORIGINAL;
    /* The native sprint command owns these modifiers (70,0). Fail closed if
       another action/mod has replaced them. */
    if(U32(h,0x204)!=70 || U32(h,0x208)!=0) return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=h;
    U32(h,0x1fc)&=~0x40u; U32(h,0x204)=0;
    return DK2ML_CALL_ORIGINAL;
}
static void move_post(DK2ML_Regs *r,void *u) {
    (void)u;uintptr_t h=r->scratch[0];if(!h) return;
    float *speed=(float *)(h+0x290), target=*(float *)(h+0x298);
    if(*speed>target && target>=0) *speed=target;
    U32(h,0x1fc)|=0x40;U32(h,0x204)=70;
}
static int sprint_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    /* An existing sprint command must not cancel the weapon's active reload. */
    if(enabled && reloading(r->rcx)) {
        DK2ML_SetResult(r,0);return DK2ML_SKIP_ORIGINAL;
    }
    return DK2ML_CALL_ORIGINAL;
}
static int snapshot_pre(DK2ML_Regs *r,void *u) {
    (void)u;r->scratch[0]=0;
    if(enabled && reloading(r->rcx) && (U32(r->rcx,0x1fc)&0x40)) {
        r->scratch[0]=r->rcx;U32(r->rcx,0x1fc)&=~0x40u;
    }
    return DK2ML_CALL_ORIGINAL;
}
static void snapshot_post(DK2ML_Regs *r,void *u) {
    (void)u;if(r->scratch[0]) U32(r->scratch[0],0x1fc)|=0x40;
}
static bool hook(const char *name,uintptr_t rva,DK2ML_PreFn pre,DK2ML_PostFn post) {
    void *p=api->ResolveSymbol(name);
    return (uintptr_t)p==image+rva && api->CreateSafeHook(p,pre,post,NULL)==DK2ML_OK && api->EnableHook(p)==DK2ML_OK;
}
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;api=loader;
    unsigned version=api->GetGameVersion();
#ifdef INSTALL_WAYPOINT_MOVEMENT
    if(version!=112 && version!=113 && version!=114)return 1;
#else
    if(version!=112)return 1;
#endif
    bool modern=version>=113;
#ifdef INSTALL_WAYPOINT_MOVEMENT
    bool v114b=gameplay_is_114_b(api);
#else
    bool v114b=false;
#endif
    crouched_waypoint_reloads=v114b;
    imgui_checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
    imgui_text=(void (*)(const char *,...))api->ResolveSymbol("ImGui::Text");
    imgui_button=modern&&!v114b?(void *)api->ResolveSymbol("ImGui::Button"):NULL;
    imgui_button_ex=modern&&!v114b?NULL:(void *)api->ResolveSymbol("ImGui::ButtonEx");
    if(!imgui_checkbox||!imgui_text||(!imgui_button&&!imgui_button_ex))return 1;
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if(!camera) return 1;
    image=camera-(modern?(v114b?0x187f60:version==114?0x1924d0:0x1920e0):0x187f70);
    human_get_type=(uintptr_t)api->ResolveSymbol("Human_Server::GetType");
    server_slot=api->ResolveSymbol("g_pGameServer");
    input_slot=api->ResolveSymbol("g_pGameInput");
    if(human_get_type!=image+(modern?(v114b?0x2a2320:version==114?0x2b7f70:0x2b77d0):0x292bd0) ||
       (uintptr_t)server_slot!=image+(modern?(v114b?0x103bc18:version==114?0x105f3b8:0x105f398):0xff2838) ||
       (uintptr_t)input_slot!=image+(modern?(v114b?0x100f700:version==114?0x1032ea0:0x1032e90):0xfe8a68)) return 1;
    if(api->GetFieldOffset("Human_Server","m_moveFlags")!=0x1fc ||
       api->GetFieldOffset("Human_Server","m_pEquippedItem")!=0x1398 ||
       api->GetFieldOffset("Human_Server","m_humanType")!=0x138 ||
       api->GetFieldOffset("Human_Server","m_lookLockOwner")!=0x200 ||
       api->GetFieldOffset("Human_Server","m_moveSpeed")!=0x290 ||
       api->GetFieldOffset("Human_Server","m_targetMoveSpeed")!=0x298 ||
       api->GetFieldOffset("Human_Server","m_inventory")!=0x12c0 ||
       api->GetFieldOffset("Human_Server","m_commandsQueue")!=0x310 ||
       api->GetFieldOffset("Human_Server","m_actionWaypoints")!=0x1528 ||
       api->GetFieldOffset("Equipment","m_state")!=0x2c ||
       api->GetFieldOffset("GameInput","m_selectedEntityId")!=8 ||
       api->GetFieldOffset("ActionWP_Server","m_action")!=0x13c ||
       api->GetFieldOffset("Firearm","m_shootsBullets")!=0x47 ||
       api->GetFieldOffset("Firearm","m_isCurrentlyCyclicReloading")!=0x44) return 1;
    process_reload=(void *)api->ResolveSymbol("Human_Server::ProcessCmdFirearmReload");
    if((uintptr_t)process_reload!=image+(modern?(v114b?0x2b0760:version==114?0x2c90f0:0x2c8950):0x2a0f90)) return 1;
    /* Verified in archived exact 114-B: ActionReload+0x99 and
       ActionReloadEnd+0x7e pass human in RCX, false in EDX to 0x2af710.
       The existing exact-build gate covers this native entry. */
    queue_crouch=v114b?(void *)(image+0x2af710):NULL;
    const wchar_t *dir=api->GetConfigDir();
    if(dir && wcslen(dir)+13<MAX_PATH) {
        swprintf(config,MAX_PATH,L"%lssettings.ini",dir);
        enabled=GetPrivateProfileIntW(L"Plugin",L"Enabled",1,config)!=0;
    }
    DK2ML_Option o={0};o.structSize=sizeof(o);o.type=DK2ML_OPTION_HEADER;o.label=RWM_SETTINGS_TITLE;
    if(api->AddOption(&o)!=DK2ML_OK) return 1;
    o.type=DK2ML_OPTION_BOOL;o.label=RWM_RELOAD_LABEL;o.tooltip=crouched_waypoint_reloads?"Keep troopers moving during magazine reloads, including crouch-walking at planned reload waypoints. Sprinting slows to walking. Reloads with go codes behave normally.":"Keep standing troopers moving during magazine reloads. Sprinting slows to walking. Reloads with go codes behave normally.";o.value=&enabled;o.onChange=changed;
    if(api->AddOption(&o)!=DK2ML_OK) return 1;
#ifdef RWM_GAMEPLAY_HOTKEY
    gt_hotkey_init(&reload_hotkey,config,L"Plugin",L"ToggleKey",L"ToggleModifiers");
    if(!gt_hotkey_add_options(api,&reload_hotkey,"Reload While Moving toggle key","Reload While Moving modifiers"))return 1;
    if(api->Subscribe(DK2ML_EVENT_FRAME,reload_toggle_frame,NULL)!=DK2ML_OK)return 1;
#endif
    if(api->PublishInterface("Rake5000.Settings.ReloadWhileMoving",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 1;
    if(!hook("Human_Server::OnActionWaypointCollision",modern?(v114b?0x2be4a0:version==114?0x2d5a80:0x2d52d0):0x2aee70,collision_pre,collision_post) ||
       !hook("ActionWP_Server::DoAction",modern?(v114b?0x294f60:version==114?0x2a7870:0x2a70d0):0x285840,action_pre,action_post) ||
       !hook("ActionWP_Server::ActionReload",modern?(v114b?0x298000:version==114?0x2ac450:0x2abcb0):0x288a00,reload_pre,NULL) ||
       !hook("ActionWP_Server::ActionReloadEnd",modern?(v114b?0x2981e0:version==114?0x2ac720:0x2abf80):0x288d60,end_pre,NULL) ||
#ifdef INSTALL_WAYPOINT_MOVEMENT
       !INSTALL_WAYPOINT_MOVEMENT(api,move_pre,move_post) ||
#else
       !hook("Human_Server::UpdateWaypointsMove",0x298580,move_pre,move_post) ||
#endif
       !hook("Human_Server::ProcessCmdSprinting",modern?(v114b?0x2b61f0:version==114?0x2ce770:0x2cdfc0):0x2a6bd0,sprint_pre,NULL) ||
       !hook("Human_Server::Net_SerializeStateWrite",modern?(v114b?0x2a53d0:version==114?0x2bca40:0x2bc2a0):0x2956a0,snapshot_pre,snapshot_post)) return 1;
    if(api->Subscribe(DK2ML_EVENT_MAP_LOADED,reset_facing_watch,NULL)!=DK2ML_OK) return 1;
    reload_trace=v114b && hook("Human_Server::ProcessCmdFirearmReload",0x2b0760,
                               trace_process_reload_pre,trace_process_reload_post);
    if(v114b && api->Log)api->Log("RELOAD-POSTURE diagnostics %s",reload_trace?"enabled":"unavailable");
    api->Log("Reload While Moving 0.1.8 ready; enabled=%u",enabled);
    return 0;
}
