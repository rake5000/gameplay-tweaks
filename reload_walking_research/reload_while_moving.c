#include <windows.h>
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
DK2ML_PLUGIN_MANIFEST(3, "Reload While Moving", "0.1.8", "Rake5000", "",116);
__declspec(dllexport) const char *DESCRIPTION = "Standing troops keep moving during magazine reloads; crouch walking is supported at planned reload waypoints on DK2 1.16. Running is limited to walking until the reload finishes.";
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
static wchar_t config[MAX_PATH];
static bool (*imgui_checkbox)(const char *,bool *);
static void (*imgui_text)(const char *,...);
static char recovery_message[144];
static bool (*process_reload)(void *, void *);
/* 114-B ActionReload/ActionReloadEnd call this exact native stance queue. */
static void (*queue_crouch)(void *,bool);
/* Scoped to a native waypoint transition, never retained across player orders. */
static _Thread_local uintptr_t running_transition_human;
static _Thread_local uintptr_t running_transition_action;
static _Thread_local bool running_transition_was_moving;
static _Thread_local uintptr_t walking_look_reload;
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
static void reset_facing_watch(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;memset(facing_watch,0,sizeof(facing_watch));
}
static bool has_route_to_walk(uintptr_t h) {
    return U32(h,0x15c)<U32(h,0x180);
}
/* The shared waypoint hooks call these on the simulation thread. */
bool gameplay_reload_preserves_look(uintptr_t h) {
    return eligible_magazine(h);
}

static bool gameplay_can_move_reload(uintptr_t h) {
    return enabled && h && has_route_to_walk(h) && eligible_magazine(h);
}

bool gameplay_reload_allows_look(uintptr_t h) {
    if(!h || !PTR(h,0x1398) || U32(PTR(h,0x1398),0x2c)!=10) return false;
    if(!magazine_reloading(h)) return false;
    for(unsigned i=0;i<64;i++) {
        FacingWatch *watch=&facing_watch[i];
        if(watch->human!=h) continue;
        if(watch->id!=U32(h,0x10) || watch->item!=PTR(h,0x1398)) return false;
        /* Orientation can precede the first movement cleanup after takeover.
           Consume the reload's locks once, before the live look is evaluated. */
        if(cleanup_native_reload_locks(h,watch->reload_locks)) watch->reload_locks=0;
        return true;
    }
    /* Native and direct magazine reloads use the same live look order. */
    return true;
}

static bool crouch_walking_at_reload(uintptr_t h,uintptr_t a) {
    if(!eligible_magazine(h) ||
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
    r->scratch[2]=running_transition_was_moving;
    r->scratch[3]=walking_look_reload;
    walking_look_reload=0;
    running_transition_human=0;running_transition_action=0;
    running_transition_was_moving=false;
    uintptr_t h=r->rcx,a=r->rdx;
    /* This callback precedes the shared queue swap. Remember only a moving
       look followed immediately by the colliding reload, for this call. */
    if(h && a && U32(a,0x13c)==1 && U32(a,0x174)==0 && !(U32(h,0x1fc)&0x41) &&
       gameplay_can_move_reload(h) && U32(h,0x1538)>=2 && PTR(h,0x1530)) {
        uintptr_t list=PTR(h,0x1530),look=PTR(list,0);
        if(PTR(list,8)==a && look && U32(look,0x13c)>=4 && U32(look,0x13c)<=6 &&
           (U32(look,0x170)&3)==2 && U32(look,0x174)==0)
            walking_look_reload=a;
    }
    if(enabled && a && U32(a,0x13c)==1 && U32(a,0x174)==0 &&
       owner(a)==h && eligible(h) && (U32(h,0x1fc)&0x40) &&
       U32(h,0x204)==70 && U32(h,0x208)==0) {
        running_transition_human=h;running_transition_action=a;
        running_transition_was_moving=!(U32(h,0x1fc)&1u) && has_route_to_walk(h);
    }
    return DK2ML_CALL_ORIGINAL;
}
static void collision_post(DK2ML_Regs *r,void *u) {
    (void)u;uintptr_t h=running_transition_human,a=running_transition_action;
    /* Native collision can defer DoAction until the end of Human::Update.
       Preserve running only when this exact reload was actually triggered. */
    if(h && U32(a,0x13c)==1 && (U32(a,0x170)&3)==2 &&
       U32(h,0x1218)==U32(h,0x121c) && eligible(h)) {
        U32(h,0x1fc)|=0x40;U32(h,0x204)=70;U32(h,0x208)=0;
    }
    running_transition_human=r->scratch[0];running_transition_action=r->scratch[1];
    running_transition_was_moving=r->scratch[2]!=0;
    walking_look_reload=r->scratch[3];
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
    if(!enabled || U32(a,0x174)!=0) return DK2ML_CALL_ORIGINAL;
    uintptr_t h=owner(a);
    bool crouch_walking=crouch_walking_at_reload(h,a);
    if((!crouch_walking && !eligible(h)) || U32(h,0x1218)!=U32(h,0x121c)) {
        return DK2ML_CALL_ORIGINAL;
    }
    /* State 2 has already queued and performed the temporary crouch.
       Adopt its active reload only if we can preserve native restoration. */
    bool temporary_crouch=U32(a,0x188)==NATIVE_TEMP_CROUCH_RELOAD;
    FacingWatch *w=NULL;
    if(temporary_crouch &&
       (!crouch_walking || !queue_crouch || !(w=watch_facing(h)))) {
        return DK2ML_CALL_ORIGINAL;
    }
    /* Use the game's normal reload handler, including voice, timing and network event.
       A local non-waiting command avoids injecting stop/resume or crouch commands. */
    uint64_t command[15]={0};
    *(uint32_t *)command=10;
    bool collision_run=running_transition_human==h && running_transition_action==a;
    bool resume_running=(U32(h,0x1fc)&0x40)!=0 || collision_run;
    bool release_collision_stop=collision_run && running_transition_was_moving && has_route_to_walk(h);
    uint32_t state=U32(a,0x188);
    uint32_t inherited_locks=state>=1 && state<=3 && U32(h,0x200)==0?(U32(h,0x1fc)&0x18):0;
    /* DoAction may already have set the stop flag for this waypoint.
       Start the magazine reload with the crouch gait still active. */
    uint32_t stop=U32(h,0x1fc)&1u;
    if(crouch_walking) U32(h,0x1fc)&=~1u;
    uint32_t previous_flags=U32(h,0x1fc);
    uintptr_t item=PTR(h,0x1398);
    /* Native state 3 may already own a running magazine reload. Do not
       submit a second command in that case. */
    if(!magazine_reloading(h)) process_reload((void *)h,command);
    /* Command completion is not reload acceptance (e.g. full magazine).
       Leave the waypoint native unless the same magazine is reloading. */
    if(PTR(h,0x1398)!=item || !magazine_reloading(h)) {
        if(crouch_walking) U32(h,0x1fc)=(U32(h,0x1fc)&~1u)|stop;
        return DK2ML_CALL_ORIGINAL;
    }
    uint32_t acquired=U32(h,0x1fc)&~previous_flags;
    inherited_locks|=acquired&(U32(h,0x200)==0 ? 0x18u : 0x10u);
    if(walking_look_reload==a && has_route_to_walk(h)) U32(h,0x1fc)&=~1u;
    U32(a,0x188)=CUSTOM_RELOAD;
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
        /* Collision can invoke ActionReload directly, without our DoAction
           post hook. Release only the stop acquired by this reload on a
           previously moving route, and only after the reload was accepted. */
        if(release_collision_stop) U32(h,0x1fc)&=~1u;
        U32(h,0x1fc)|=0x40;U32(h,0x204)=70;U32(h,0x208)=0;
    }
    DK2ML_SetResult(r,resume_running?0:1);
    return DK2ML_SKIP_ORIGINAL;
}
static int end_pre(DK2ML_Regs *r,void *u) {
    (void)u;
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
    if(!enabled || !reloading(h) || !(U32(h,0x1fc)&0x40)) return DK2ML_CALL_ORIGINAL;
    /* The native sprint command owns these modifiers (70,0). Fail closed if
       another action/mod has replaced them. */
    if(U32(h,0x204)!=70 || U32(h,0x208)!=0) return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=h;
    U32(h,0x1fc)&=~0x40u; U32(h,0x204)=0;
    return DK2ML_CALL_ORIGINAL;
}
static void move_post(DK2ML_Regs *r,void *u) {
    (void)u;uintptr_t h=r->scratch[0];
    if(!h) return;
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
    if(!gameplay_is_115(api))return 1;
    imgui_checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
    imgui_text=(void (*)(const char *,...))api->ResolveSymbol("ImGui::Text");
    if(!imgui_checkbox||!imgui_text)return 1;
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if(!camera) return 1;
    image=camera-(0x1a67e0);
    human_get_type=(uintptr_t)api->ResolveSymbol("Human_Server::GetType");
    server_slot=api->ResolveSymbol("g_pGameServer");
    input_slot=api->ResolveSymbol("g_pGameInput");
    if(human_get_type!=image+(0x2dbda0) ||
       (uintptr_t)server_slot!=image+(0x1110df8) ||
       (uintptr_t)input_slot!=image+(0x10e4870)) return 1;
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
    if((uintptr_t)process_reload!=image+(0x2ec960)) return 1;
    {
        void *target=api->ResolveSymbol("Human_Server::CmdQueueCrouch");
        static const unsigned char head[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x44,0x8b,0x81,0x18,0x12,0,0};
        static const struct {uintptr_t site;unsigned char bytes[5];} calls[]={
            {0x2cf3dd,{0xe8,0xee,0xc2,0x01,0x00}},
            {0x2cf56e,{0xe8,0x5d,0xc1,0x01,0x00}},
            {0x2cf6a5,{0xe8,0x26,0xc0,0x01,0x00}}
        };
        bool valid=(uintptr_t)target==image+0x2eb6d0&&!memcmp(target,head,sizeof head);
        for(unsigned i=0;i<sizeof calls/sizeof *calls;i++)
            valid=valid&&!memcmp((void *)(image+calls[i].site),calls[i].bytes,sizeof calls[i].bytes);
        if(!valid)return 1;
        queue_crouch=(void *)target;
    }
    const wchar_t *dir=api->GetConfigDir();
    if(dir && wcslen(dir)+13<MAX_PATH) {
        swprintf(config,MAX_PATH,L"%lssettings.ini",dir);
        enabled=GetPrivateProfileIntW(L"Plugin",L"Enabled",1,config)!=0;
    }
    DK2ML_Option o={0};o.structSize=sizeof(o);o.type=DK2ML_OPTION_HEADER;o.label=RWM_SETTINGS_TITLE;
    if(api->AddOption(&o)!=DK2ML_OK) return 1;
    o.type=DK2ML_OPTION_BOOL;o.label=RWM_RELOAD_LABEL;o.tooltip="Keep troopers moving during magazine reloads, including crouch-walking at planned reload waypoints. Sprinting slows to walking. Reloads with go codes behave normally.";o.value=&enabled;o.onChange=changed;
    if(api->AddOption(&o)!=DK2ML_OK) return 1;
#ifdef RWM_GAMEPLAY_HOTKEY
    gt_hotkey_init(&reload_hotkey,config,L"Plugin",L"ToggleKey",L"ToggleModifiers");
    if(!gt_hotkey_add_options(api,&reload_hotkey,"Reload While Moving toggle key","Reload While Moving modifiers"))return 1;
    if(api->Subscribe(DK2ML_EVENT_FRAME,reload_toggle_frame,NULL)!=DK2ML_OK)return 1;
#endif
    if(api->PublishInterface("Rake5000.Settings.ReloadWhileMoving",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 1;
    if(!hook("Human_Server::OnActionWaypointCollision",0x2fa380,collision_pre,collision_post) ||
       !hook("ActionWP_Server::DoAction",0x2cb050,action_pre,action_post) ||
       !hook("ActionWP_Server::ActionReload",0x2cf330,reload_pre,NULL) ||
       !hook("ActionWP_Server::ActionReloadEnd",0x2cf620,end_pre,NULL) ||
#ifdef INSTALL_WAYPOINT_MOVEMENT
       !INSTALL_WAYPOINT_MOVEMENT(api,move_pre,move_post) ||
#else
       !hook("Human_Server::UpdateWaypointsMove",0x2e40e0,move_pre,move_post) ||
#endif
       !hook("Human_Server::ProcessCmdSprinting",0x2f24f0,sprint_pre,NULL) ||
       !hook("Human_Server::Net_SerializeStateWrite",0x2dfb50,snapshot_pre,snapshot_post)) return 1;
    if(api->Subscribe(DK2ML_EVENT_MAP_LOADED,reset_facing_watch,NULL)!=DK2ML_OK) return 1;
    return 0;
}
