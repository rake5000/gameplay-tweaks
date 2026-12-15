#include <windows.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <wchar.h>
#include <stdlib.h>
#include <limits.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
#include "../gameplay_tweaks/waypoint_movement.h"

DK2ML_PLUGIN_MANIFEST(3,"Moving Suppression","0.8.3","Rake5000","",112);
__declspec(dllexport) const char *DESCRIPTION="Walking area fire until the next action waypoint. Another suppression waypoint retargets. Toggle under Rake5000 Gameplay Tweaks / Suppression.";
static const DK2ML_API *api;
static uintptr_t image,human_type,client_human_type,client_action_type,client_wall_type;
static bool game_113,game_114,game_114_b,game_115;
static bool mg_exemption_available;
static bool enabled=true;
static bool all_firearms=true,previous_all_firearms=true;
static float minimum_distance=1.0f,aim_radius=0.2f;
static int minimum_distance_option=9,aim_radius_option=1,fire_rate_option=5;
static const char *const distance_choices[]={
    "0.1 m","0.2 m","0.3 m","0.4 m","0.5 m","0.6 m","0.7 m","0.8 m","0.9 m",
    "1.0 m","1.1 m","1.2 m","1.3 m","1.4 m","1.5 m","1.6 m","1.7 m","1.8 m","1.9 m",
    "2.0 m","2.1 m","2.2 m","2.3 m","2.4 m","2.5 m"
};
static float near_miss_suppression=4.0f,area_suppression_rate=50.0f;
static int near_miss_option=4,buildup_option=5;
static const char *const buildup_choices[]={
    "25 /sec","30 /sec","35 /sec","40 /sec","45 /sec","50 /sec","55 /sec","60 /sec",
    "65 /sec","70 /sec","75 /sec","80 /sec","85 /sec","90 /sec","95 /sec","100 /sec"
};
static float suppression_fire_rate=5.0f;
static const float maximum_distance=1000.0f;
static wchar_t config[MAX_PATH];
static void *(*create_command)(void *,int,void *,void *);
static void *(*create_priority_command)(void *,int,void *);
static void *process_equip;
static void (*remove_command)(void *,int);
static void (*disable_action)(void *);
static void (*move_origin)(void *);
static void *process_area;
static void (*aim_in_direction)(void *,const void *);
static void *(*create_waypoint_button)(void *,void *,int,void *);
static bool (*imgui_checkbox)(const char *,bool *);
static void (*imgui_text)(const char *,...);
static bool (*imgui_slider)(const char *,int,void *,const void *,const void *,const char *,int);
static int float_type,int_type;
static _Thread_local uintptr_t editing_action;
static _Thread_local uintptr_t firing_human,preview_action;
static _Thread_local uintptr_t drag_human;
#define U32(p,o) (*(uint32_t *)((uintptr_t)(p)+(o)))
#define PTR(p,o) (*(uintptr_t *)((uintptr_t)(p)+(o)))
#define F32(p,o) (*(float *)((uintptr_t)(p)+(o)))
#define ACTIVE 0x5355504du
#define LEGACY_STOP 0x53555053u
#define COMMAND_TAG 0x53555043u
#define EQUIP_TAG 0x53555045u
#define SUPPRESSION 17u
#include "weapon_bindings.h"
typedef struct SuppressionGlobals {
    uintptr_t client,server,library,rate,highlight_radius;
} SuppressionGlobals;
static const SuppressionGlobals globals_112={0xff0ea8,0xff2838,OBJECT_LIBRARY_RVA,SUPPRESSION_RATE_RVA,0xff2570};
static const SuppressionGlobals globals_113={0x105d3f0,0x105f398,0x105ebd8,0x105ebf0,0x105ec04};
static const SuppressionGlobals globals_114={0x105d400,0x105f3b8,0x105ebf8,0x105ec10,0x105ec24};
static const SuppressionGlobals globals_114_b={0x1039c60,0x103bc18,0x103b458,0x103b470,0x103b484};
static const SuppressionGlobals globals_115={0x10ec2b0,0x10ee298,0x10edac8,0x10edae0,0x10edaf4};
static const SuppressionGlobals *globals=&globals_112;
typedef struct MenuScope {
    struct MenuScope *previous;
    uintptr_t action,button_template,buttons,count;
    uint32_t slot;
    bool suppression_seen;
} MenuScope;
static _Thread_local MenuScope *menu_scope;
#include "preview_code.h"
#include "preview_code_113.h"
#include "preview_code_114.h"
#include "preview_code_114_b.h"
#include "preview_code_115.h"
static unsigned char *preview_copy;
static void (*preview_function)(void *,void *,void *);

static float bounded(float value,float fallback,float low,float high) {
    if(!isfinite(value))return fallback;
    return value<low?low:(value>high?high:value);
}
static void normalize_settings(void) {
    minimum_distance_option=(int)roundf(bounded(minimum_distance,1.0f,0.1f,2.5f)*10.0f)-1;
    aim_radius_option=(int)roundf(bounded(aim_radius,0.2f,0.1f,0.9f)*10.0f)-1;
    minimum_distance=(minimum_distance_option+1)/10.0f;
    aim_radius=(aim_radius_option+1)/10.0f;
    near_miss_suppression=roundf(bounded(near_miss_suppression,4.0f,1.0f,10.0f));
    area_suppression_rate=5.0f*roundf(bounded(area_suppression_rate,50.0f,25.0f,100.0f)/5.0f);
    near_miss_option=(int)near_miss_suppression;
    buildup_option=((int)area_suppression_rate-25)/5;
    /* Preserve positive legacy limits as limited, including values below 1. */
    float rate=bounded(suppression_fire_rate,5.0f,0.0f,25.0f);
    fire_rate_option=rate>0?(int)fmaxf(1.0f,roundf(rate)):0;
    suppression_fire_rate=(float)fire_rate_option;
}
/* Keep the native rendering/target-placement routine intact in a guarded,
   relocated copy. Its distance limits point to private data.
   No shared game constant or installed EXE byte is changed. Code is RX and
   the distance floats live in a separate RW page. */
static bool create_preview_copy(void) {
    const unsigned char *original=game_115?preview_original_115:game_114_b?preview_original_114_b:game_113?(game_114?preview_original_114:preview_original_113):preview_original;
    const unsigned char *unwind=game_115?preview_unwind_115:game_114_b?preview_unwind_114_b:game_113?(game_114?preview_unwind_114:preview_unwind_113):preview_unwind;
    const PreviewReloc *relocs=game_115?preview_relocs_115:game_114_b?preview_relocs_114_b:game_113?(game_114?preview_relocs_114:preview_relocs_113):preview_relocs;
    const RUNTIME_FUNCTION *runtime=game_115?preview_runtime_115:game_114_b?preview_runtime_114_b:game_113?(game_114?preview_runtime_114:preview_runtime_113):preview_runtime;
    size_t code_size=game_115?PREVIEW_SIZE_115:game_114_b?PREVIEW_SIZE_114_b:game_113?(game_114?PREVIEW_SIZE_114:PREVIEW_SIZE_113):PREVIEW_SIZE;
    size_t unwind_size=game_115?sizeof preview_unwind_115:game_114_b?sizeof preview_unwind_114_b:game_113?(game_114?sizeof preview_unwind_114:sizeof preview_unwind_113):sizeof preview_unwind;
    size_t reloc_count=game_115?sizeof preview_relocs_115/sizeof *relocs:game_114_b?sizeof preview_relocs_114_b/sizeof *relocs:game_113?(game_114?sizeof preview_relocs_114/sizeof *relocs:sizeof preview_relocs_113/sizeof *relocs):sizeof preview_relocs/sizeof *relocs;
    size_t runtime_count=game_115?sizeof preview_runtime_115/sizeof *runtime:game_114_b?sizeof preview_runtime_114_b/sizeof *runtime:game_113?(game_114?sizeof preview_runtime_114/sizeof *runtime:sizeof preview_runtime_113/sizeof *runtime):sizeof preview_runtime/sizeof *runtime;
    if(memcmp((void *)(image+(game_115?PREVIEW_RVA_115:game_114_b?PREVIEW_RVA_114_b:game_113?(game_114?PREVIEW_RVA_114:PREVIEW_RVA_113):PREVIEW_RVA)),original,code_size))return false;
    uintptr_t anchor=image&~(uintptr_t)0xffff;
    for(unsigned i=0;i<1024 && !preview_copy;++i) {
        uintptr_t distance=0x2000000+(uintptr_t)i*0x10000;
        uintptr_t candidates[2]={anchor+distance,anchor>distance?anchor-distance:0};
        for(unsigned j=0;j<2 && !preview_copy;++j)
            if(candidates[j])preview_copy=VirtualAlloc((void *)candidates[j],8192,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    }
    if(!preview_copy)return false;
    memcpy(preview_copy,original,code_size);
    for(size_t i=0;i<reloc_count;++i) {
        const PreviewReloc *r=&relocs[i];
        uintptr_t target=r->target_rva==UINT32_MAX?(uintptr_t)preview_copy+4096:
            (r->target_rva==UINT32_MAX-1?(uintptr_t)preview_copy+4100:image+r->target_rva);
        int64_t delta=(int64_t)target-(int64_t)((uintptr_t)preview_copy+r->end);
        if(delta<INT32_MIN || delta>INT32_MAX) {VirtualFree(preview_copy,0,MEM_RELEASE);preview_copy=NULL;return false;}
        int32_t displacement=(int32_t)delta;memcpy(preview_copy+r->displacement,&displacement,4);
    }
    *(float *)(preview_copy+4096)=minimum_distance;
    *(float *)(preview_copy+4100)=maximum_distance;
    /* Matching unwind metadata keeps native stack walking/exception handling
       valid inside the copied non-leaf routine. The table and metadata live in
       its persistent data page rather than in unloadable plugin storage. */
    PRUNTIME_FUNCTION function_table=(PRUNTIME_FUNCTION)(preview_copy+4096+32);
    memcpy(function_table,runtime,runtime_count*sizeof *runtime);
    memcpy(preview_copy+PREVIEW_UNWIND_OFFSET,unwind,unwind_size);
    DWORD protection=0;
    if(!VirtualProtect(preview_copy,4096,PAGE_EXECUTE_READ,&protection)) {
        VirtualFree(preview_copy,0,MEM_RELEASE);preview_copy=NULL;return false;
    }
    if(!RtlAddFunctionTable(function_table,(DWORD)runtime_count,(DWORD64)(uintptr_t)preview_copy)) {
        VirtualFree(preview_copy,0,MEM_RELEASE);preview_copy=NULL;return false;
    }
    FlushInstructionCache(GetCurrentProcess(),preview_copy,code_size);
    preview_function=(void *)preview_copy;return true;
}
static bool preview_eligible(uintptr_t a) {
    if(!enabled || !a || U32(a,0x1f0)!=SUPPRESSION)return false;
    uint32_t id=U32(a,0x220);uintptr_t client=PTR(image,globals->client);
    if(!client || !id || id>=12000)return false;
    uintptr_t h=PTR(client,0x2e8+(uintptr_t)id*8);
    return h && U32(h,0x10)==id && PTR(h,0) && PTR(PTR(h,0),8)==client_human_type && U32(h,0x32c)!=0;
}
static uintptr_t client_entity(uint32_t id) {
    uintptr_t client=PTR(image,globals->client);
    uintptr_t p=client && id>0 && id<12000?PTR(client,0x2e8+(uintptr_t)id*8):0;
    return p && U32(p,0x10)==id?p:0;
}
static float parameter(uintptr_t object,uint32_t hash) {
    uint32_t count=U32(object,0x18);uintptr_t values=PTR(object,0x10);
    if(!values || count>2048)return 0;
    for(uint32_t i=0;i<count;++i)if(U32(values+i*0x28,0x20)==hash)return F32(values+i*0x28,0x24);
    return 0;
}
static uint32_t name_hash(const char *name) {
    uint32_t hash=2166136261u;for(;*name;++name)hash=(hash^(unsigned char)*name)*16777619u;return hash;
}
/* The near-miss consumer reads the merged human-float dictionary; area fire
   reads a cached global populated by the XML loader. Override exactly those
   two values after merges and on changes, independent of the movement toggle. */
static void apply_intensity(void) {
    uintptr_t library=PTR(image,globals->library);if(!library)return;
    uint32_t count=U32(library,0x1a0);uintptr_t values=PTR(library,0x198);
    if(!values || count>4096)return;
    uint32_t hash=name_hash("suppressionNearMiss");
    for(uint32_t i=0;i<count;++i) {
        uintptr_t entry=values+(uintptr_t)i*0x38;
        if(U32(entry,0x30)==hash){F32(entry,0x34)=near_miss_suppression;break;}
    }
    F32(image,globals->rate)=area_suppression_rate;
}
static void gameplay_settings_post(DK2ML_Regs *r,void *user) {
    (void)r;(void)user;apply_intensity();
}
static bool native_suppression(uintptr_t t) {
    float value=t?parameter(t,name_hash("suppressArea")):0;
    return isfinite(value) && value>=1;
}
/* Native UI offers suppression only for the primary's suppressArea flag.
   Keep its actual button/serialization, select the equipped firearm, and add
   the missing entry after native utility generation. Never mutate templates. */
static int utility_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=0;
    if(!enabled || !all_firearms || !r->rcx || !r->stack)return DK2ML_CALL_ORIGINAL;
    uintptr_t h=client_entity(U32(r->rcx,0x220));
    if(!h || !PTR(h,0) || PTR(PTR(h,0),8)!=client_human_type || !U32(h,0x32c))return DK2ML_CALL_ORIGINAL;
    /* Native suppression accepts no target or a wall target. */
    if(r->rdx && (!PTR(r->rdx,0) || PTR(PTR(r->rdx,0),8)!=client_wall_type))return DK2ML_CALL_ORIGINAL;
    uint32_t slot=U32(h,0xd80);
    if(slot!=PRIMARY_SLOT && slot!=SIDEARM_SLOT)return DK2ML_CALL_ORIGINAL;
    uintptr_t t=PTR(h,0x430+(uintptr_t)slot*0x58);
    if(!t || U32(t,0x20)!=0 || PTR(t,0x198))return DK2ML_CALL_ORIGINAL;
    MenuScope *scope=calloc(1,sizeof *scope);if(!scope)return DK2ML_CALL_ORIGINAL;
    scope->previous=menu_scope;scope->action=r->rcx;scope->slot=slot;
    scope->button_template=DK2ML_Arg(r,4);scope->buttons=DK2ML_Arg(r,5);scope->count=DK2ML_Arg(r,6);
    if(!scope->button_template || !scope->buttons || !scope->count){free(scope);return DK2ML_CALL_ORIGINAL;}
    r->scratch[0]=(uintptr_t)scope;menu_scope=scope;return DK2ML_CALL_ORIGINAL;
}
static int button_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=0;
    if(menu_scope && r->rdx && U32(r->rdx,0)==SUPPRESSION && r->r9) {
        menu_scope->suppression_seen=true;
        r->scratch[0]=r->r9;r->scratch[1]=U32(r->r9,8);U32(r->r9,8)=menu_scope->slot;
    }
    return DK2ML_CALL_ORIGINAL;
}
static void button_post(DK2ML_Regs *r,void *user) {
    (void)user;if(r->scratch[0])U32(r->scratch[0],8)=(uint32_t)r->scratch[1];
}
static void utility_post(DK2ML_Regs *r,void *user) {
    (void)user;MenuScope *scope=(void *)(uintptr_t)r->scratch[0];if(!scope)return;
    if(!scope->suppression_seen && U32(scope->count,0)<16) {
        uintptr_t defs=PTR(image,UTILITY_DEFS_RVA);uint32_t n=U32(image,UTILITY_COUNT_RVA);
        /* Large mod lists add hundreds of definitions. Bound traversal without
           rejecting a valid list just because its total count is large. */
        if(defs)for(uint32_t i=0;i<n && i<4096;++i) {
            uintptr_t def=defs+(uintptr_t)i*0x10c;
            if(U32(def,0)==SUPPRESSION && U32(def,0x34)==0) {
                unsigned char entry[0x18]={0};U32(entry,8)=scope->slot;
                uintptr_t button=(uintptr_t)create_waypoint_button((void *)scope->button_template,(void *)def,0,entry);
                if(button){PTR(scope->buttons,(uintptr_t)U32(scope->count,0)*8)=button;U32(scope->count,0)++;}
                break;
            }
        }
    }
    menu_scope=scope->previous;free(scope);
}
/* Active suppression shares the moving origin used by active look actions.
   Future plan points retain their original waypoint origin. */
static uintptr_t active_preview_owner(uintptr_t action) {
    if(!preview_eligible(action) || (U32(action,0x224)&3)!=2)return 0;
    return client_entity(U32(action,0x220));
}
static int look_direction_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;
    if(!a || U32(a,0)!=SUPPRESSION || (U32(a,0x34)&3)!=2 || !r->rdx || !r->r8)
        return DK2ML_CALL_ORIGINAL;
    uintptr_t h=client_entity(U32(a,0x30));
    if(!enabled || !h || !PTR(h,0) || PTR(PTR(h,0),8)!=client_human_type || !U32(h,0x32c))
        return DK2ML_CALL_ORIGINAL;
    float x=F32(a,0x14)-F32(h,0x6c),z=F32(a,0x1c)-F32(h,0x74),distance=hypotf(x,z);
    if(!isfinite(distance))return DK2ML_CALL_ORIGINAL;
    F32(r->rdx,0)=distance>0?x/distance:0;F32(r->rdx,4)=0;
    F32(r->rdx,8)=distance>0?z/distance:0;F32(r->r8,0)=distance;
    return DK2ML_SKIP_ORIGINAL;
}
static int preview_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    if(!preview_function || !preview_eligible(r->rcx))return DK2ML_CALL_ORIGINAL;
    *(float *)(preview_copy+4096)=minimum_distance;
    uintptr_t previous=preview_action;preview_action=r->rcx;
    preview_function((void *)r->rcx,(void *)r->rdx,(void *)r->r8);
    preview_action=previous;return DK2ML_SKIP_ORIGINAL;
}
/* Build 113's client update inlines the trajectory generator and only
   runs it on m_grenadeTrajectoryDirty. For an active suppression waypoint
   the plan origin stays fixed even while the owner walks. Refresh the
   cached mesh after the native client update, with a temporary render
   origin. Never move the actual waypoint or modify the target entity. */
typedef struct ActiveArc {
    uintptr_t action,owner,target;
    uint32_t owner_id,target_id,buffer,slot;
    float x,z,tx,ty,tz,radius;
} ActiveArc;
static ActiveArc active_arcs[12000];
static ActiveArc *arc_entry(uintptr_t a) {
    if(!a)return NULL;
    uint32_t id=U32(a,0x10);
    return id && id<12000?&active_arcs[id]:NULL;
}
static bool active_arc_sample(uintptr_t a,ActiveArc *sample) {
    uintptr_t h=active_preview_owner(a);
    if(!h || !PTR(a,0) || PTR(PTR(a,0),8)!=client_action_type ||
       client_entity(U32(a,0x10))!=a)return false;
    uintptr_t target=PTR(a,0x248);
    uint32_t slot=U32(a,0x21c),buffer=U32(a,0x264);
    if(!target || slot>=27 || (int32_t)buffer<0)return false;
    uintptr_t weapon=PTR(h,0x430+(uintptr_t)slot*0x58);
    if(!weapon || U32(weapon,0x20)!=0)return false;
    *sample=(ActiveArc){.action=a,.owner=h,.target=target,.owner_id=U32(h,0x10),
        .target_id=U32(target,0x10),.buffer=buffer,.slot=slot,
        .x=F32(h,0x6c),.z=F32(h,0x74),.tx=F32(target,0x6c),
        .ty=F32(target,0x70),.tz=F32(target,0x74),.radius=aim_radius};
    return isfinite(sample->x) && isfinite(sample->z) && isfinite(sample->tx) &&
           isfinite(sample->ty) && isfinite(sample->tz);
}
static bool arc_unchanged(const ActiveArc *old,const ActiveArc *now) {
    return old->action==now->action && old->owner==now->owner &&
           old->target==now->target && old->owner_id==now->owner_id &&
           old->target_id==now->target_id && old->buffer==now->buffer &&
           old->slot==now->slot && old->x==now->x && old->z==now->z &&
           old->tx==now->tx && old->ty==now->ty && old->tz==now->tz &&
           old->radius==now->radius;
}
static int arc_update_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;
    r->scratch[0]=a;
    r->scratch[1]=a?*(uint8_t *)(a+0x268):0;
    ActiveArc *old=arc_entry(a);
    if(old && old->action==a && !active_preview_owner(a)){
        /* The native renderer owns the mesh once the active state ends. */
        *(uint8_t *)(a+0x268)=1;
        old->action=0;
    }
    return DK2ML_CALL_ORIGINAL;
}
static void arc_update_post(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->scratch[0];
    ActiveArc *old=arc_entry(a),now;
    if(!old || !preview_copy || !preview_function || !active_arc_sample(a,&now)){
        if(old && old->action==a)old->action=0;
        return;
    }
    if(!r->scratch[1] && arc_unchanged(old,&now))return;
    /* The copied routine writes only its preview geometry/cache and two
       output vectors. The network waypoint and target stay authoritative.
       Placement minimum must not move an already placed target. */
    uint32_t x=U32(a,0x6c),z=U32(a,0x74);
    float previous_min=F32(preview_copy,4096);
    uintptr_t previous_action=preview_action;
    float position[3]={0},direction[3]={0};
    F32(a,0x6c)=now.x;F32(a,0x74)=now.z;
    F32(preview_copy,4096)=0.0f;preview_action=a;
    preview_function((void *)a,position,direction);
    preview_action=previous_action;F32(preview_copy,4096)=previous_min;
    U32(a,0x6c)=x;U32(a,0x74)=z;
    *old=now;
}
static int cone_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;
    if(!preview_eligible(a))return DK2ML_CALL_ORIGINAL;
    uintptr_t origin=active_preview_owner(a);if(!origin)origin=a;
    float x=F32(origin,0x6c)-F32(a,0x204),z=F32(origin,0x74)-F32(a,0x20c);
    float distance=hypotf(x,z);
    if(!isfinite(distance))return DK2ML_CALL_ORIGINAL;
    float ratio=distance>0?fminf(aim_radius/distance,1.0f):1.0f;
    DK2ML_SetResultFloat(r,asinf(ratio)*114.591552734375f);return DK2ML_SKIP_ORIGINAL;
}
/* This temporary radius is read only by the native UI highlight call. Actual
   suppression-effect calculations keep the game's original global radius. */
static int highlight_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=0;
    if(preview_action!=r->rcx || !preview_eligible(r->rcx))return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=image+globals->highlight_radius;r->scratch[1]=U32(image,globals->highlight_radius);
    F32(image,globals->highlight_radius)=aim_radius;return DK2ML_CALL_ORIGINAL;
}
static void highlight_post(DK2ML_Regs *r,void *user) {
    (void)user;if(r->scratch[0])U32(r->scratch[0],0)=(uint32_t)r->scratch[1];
}
static void refresh_previews(void) {
    uintptr_t client=PTR(image,globals->client);if(!client)return;
    for(uint32_t id=1;id<12000;++id) {
        uintptr_t a=PTR(client,0x2e8+(uintptr_t)id*8);
        if(a && PTR(a,0) && PTR(PTR(a,0),8)==client_action_type && preview_eligible(a))
            *(uint8_t *)(a+0x268)=1;
    }
}

static uintptr_t entity(uint32_t id) {
    uintptr_t server=PTR(image,globals->server);
    return server && id>0 && id<12000?PTR(server,0x2e8+(uintptr_t)id*8):0;
}
static bool identity(uintptr_t p,uint32_t id) {
    return p && entity(id)==p && U32(p,0x10)==id;
}
static uintptr_t owner(uintptr_t a) {
    uintptr_t h=entity(U32(a,0x16c));
    return h && PTR(h,0) && PTR(PTR(h,0),8)==human_type &&
        identity(h,U32(a,0x16c))?h:0;
}
static uintptr_t first_action(uintptr_t h) {
    uint32_t n=U32(h,0x1538);uintptr_t actions=PTR(h,0x1530);
    return n && n<=256 && actions?PTR(actions,0):0;
}
static bool managed(uintptr_t a) {return a && U32(a,0x188)==ACTIVE;}
/* Only ordinary mouse-drag movement can append at a completed path. Explicit
   clearing/deletion calls never enter this scope and keep native semantics. */
static int drag_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=drag_human;drag_human=0;
    uintptr_t captured=r->rdx?client_entity(U32(r->rdx,0x28)):0,h=0;
    if(enabled && captured && PTR(captured,0)) {
        uintptr_t type=PTR(PTR(captured,0),8);
        if(type==client_human_type)h=captured;
        else if(type==client_action_type && active_preview_owner(captured))
            h=client_entity(U32(captured,0x220));
    }
    if(h && U32(h,0x32c)) {
        uintptr_t server_h=entity(U32(h,0x10));
        if(server_h && PTR(server_h,0) && PTR(PTR(server_h,0),8)==human_type) {
            uintptr_t a=first_action(server_h);
            if(managed(a) && owner(a)==server_h && U32(a,0x13c)==SUPPRESSION &&
               (U32(a,0x170)&3)==2)drag_human=h;
        }
    }
    return DK2ML_CALL_ORIGINAL;
}
static void drag_post(DK2ML_Regs *r,void *user) {
    (void)user;drag_human=r->scratch[0];
}
static int path_edit_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t h=r->rcx;
    if(enabled && h && h==drag_human && (uint32_t)r->rdx==0) {
        uint32_t count=U32(h,0xdc8),current=U32(h,0xda4);
        if(count>1 && count<100000 && current>=count-1)
            r->rdx=count-1;
    }
    return DK2ML_CALL_ORIGINAL;
}
static bool walking_actor(uintptr_t h) {
    if(!h || U32(h,0x138)!=0 || !(F32(h,0x28)>0) ||
       U32(h,0x1230)!=0 || (U32(h,0x1fc)&0x60))return false;
    return true;
}
static bool firearm(uintptr_t item) {
    uintptr_t t=item?PTR(item,0x20):0;
    return t && U32(t,0x20)==0 && !PTR(t,0x198);
}
static bool walking_primary(uintptr_t h) {
    if(!walking_actor(h))return false;
    uintptr_t item=PTR(h,0x1398);
    if(!item || (item!=PTR(h,0x12c0+PRIMARY_SLOT*8) &&
       (!all_firearms || item!=PTR(h,0x12c0+SIDEARM_SLOT*8))))return false;
    uint32_t state=U32(item,0x2c);
    /* All native firearm states, including ready/aim/reload transitions. */
    return firearm(item) && state>=3 && state<=11;
}
static uint32_t firing_slot(uintptr_t h) {
    return all_firearms && PTR(h,0x1398)==PTR(h,0x12c0+SIDEARM_SLOT*8)?SIDEARM_SLOT:PRIMARY_SLOT;
}
/* Unsupported guns use conservative repeated single shots. Keep the native
   suppression attack, recoil, ammunition, readiness and cycling machinery.
   Existing supported guns and custom suppression sequences are preserved. */
static int sequence_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=r->rcx;return DK2ML_CALL_ORIGINAL;
}
static void sequence_post(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t h=firing_human,t=r->scratch[0];
    if(!enabled || !all_firearms || !h || !t || PTR(t,0) || U32(t,0x28)!=2 ||
       !(*(uint8_t *)(t+0x4b)&2) || U32(t,0xa0)==0)return;
    uintptr_t item=PTR(h,0x1398),a=first_action(h);
    if(!item || !managed(a) || owner(a)!=h)return;
    uintptr_t weapon=PTR(item,0x20);
    if(!weapon || U32(weapon,0x20)!=0 || native_suppression(weapon) || U32(weapon,0x1f8)!=0)return;
    U32(t,0xb0)=U32(t,0xb4)=1;
}
static bool owned_command(uintptr_t c,uint32_t id) {
    return U32(c,0)==4 && U32(c,8)==COMMAND_TAG && U32(c,0x64)==id &&
        PTR(c,0x68)==(uintptr_t)process_area;
}
static bool owned_equip(uintptr_t c,uint32_t id) {
    return U32(c,0)==0 && U32(c,8)==EQUIP_TAG && U32(c,0x64)==id &&
        PTR(c,0x68)==(uintptr_t)process_equip;
}
static bool has_equip(uintptr_t h,uint32_t id) {
    uint32_t head=U32(h,0x121c),n=U32(h,0x1218)-head;
    if(n>32)return false;
    for(uint32_t i=0;i<n;++i)if(owned_equip(h+0x318+((head+i)&31)*0x78,id))return true;
    return false;
}
static uintptr_t find_command(uintptr_t h,uint32_t id) {
    uint32_t head=U32(h,0x121c),n=U32(h,0x1218)-head;
    if(n>32)return 0;
    for(uint32_t i=0;i<n;++i) {
        uintptr_t c=h+0x318+((head+i)&31)*0x78;
        if(owned_command(c,id))return c;
    }
    return 0;
}
static void cancel_command(uintptr_t h,uint32_t id) {
    uint32_t head=U32(h,0x121c),n=U32(h,0x1218)-head;
    if(n>32)return;
    for(uint32_t i=n;i>0;--i) {
        uintptr_t c=h+0x318+((head+i-1)&31)*0x78;
        if(owned_command(c,id) || owned_equip(c,id))remove_command((void *)(h+0x310),(int)i-1);
    }
}
static bool fixed_target(uintptr_t a) {
    return isfinite(F32(a,0x150)) && isfinite(F32(a,0x154)) && isfinite(F32(a,0x158));
}
/* Use the original native command callback and firearm state machine, but do
   not queue CmdSuppressArea's movement, posture, view-lock or weapon swaps. */
static int action_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;uint32_t stage=U32(a,0x188);
    if(U32(a,0x13c)!=SUPPRESSION)return DK2ML_CALL_ORIGINAL;
    if((U32(a,0x170)&3)!=2)return DK2ML_CALL_ORIGINAL;
    uintptr_t h=owner(a);
    if(!h)return DK2ML_CALL_ORIGINAL;
    /* Old saved v0.1 plans must start/retarget rather than retain toggle semantics. */
    if(stage==LEGACY_STOP) {U32(a,0x188)=0;stage=0;}
    if(stage!=0 && stage!=ACTIVE)return DK2ML_CALL_ORIGINAL;
    if(!enabled || !walking_actor(h) || U32(a,0x174) || first_action(h)!=a || !fixed_target(a)) {
        if(stage!=ACTIVE)return DK2ML_CALL_ORIGINAL;
        disable_action((void *)a);return DK2ML_SKIP_ORIGINAL;
    }
    uint32_t selected=U32(a,0x168);
    if(selected!=PRIMARY_SLOT && selected!=SIDEARM_SLOT)selected=firing_slot(h);
    uintptr_t item=PTR(h,0x12c0+(uintptr_t)selected*8);
    if((selected==SIDEARM_SLOT && !all_firearms) || !firearm(item)) {
        if(stage!=ACTIVE)return DK2ML_CALL_ORIGINAL;
        disable_action((void *)a);return DK2ML_SKIP_ORIGINAL;
    }
    uint32_t id=U32(a,0x10);
    if(stage==0) {
        U32(a,0x168)=selected;
        U32(a,0x188)=ACTIVE;
        *(uint8_t *)(a+0x139)=1;
    }
    move_origin((void *)a);
    uintptr_t command=find_command(h,id);
    if(command && (PTR(h,0x1398)!=item || U32(item,0x2c)<3)) {
        disable_action((void *)a);return DK2ML_SKIP_ORIGINAL;
    }
    uint32_t n=U32(h,0x1218)-U32(h,0x121c);
    if(n>=32)return DK2ML_SKIP_ORIGINAL;
    if(PTR(h,0x1398)!=item || U32(item,0x2c)<3) {
        if(!has_equip(h,id)) {
            uintptr_t c=(uintptr_t)create_priority_command((void *)h,0,process_equip);
            if(c){U32(c,8)=EQUIP_TAG;U32(c,0x58)=selected;U32(c,0x64)=id;}
        }
        return DK2ML_SKIP_ORIGINAL;
    }
    uint32_t state=U32(item,0x2c);
    if(state>11)return DK2ML_SKIP_ORIGINAL;
    if(state==8 || state==10 || state==11) {
        return DK2ML_SKIP_ORIGINAL;
    }
    if(!command) {
        uintptr_t c=n?(uintptr_t)create_priority_command((void *)h,4,process_area):
            (uintptr_t)create_command((void *)h,4,process_area,NULL);
        if(!c)return DK2ML_SKIP_ORIGINAL;
        U32(c,8)=COMMAND_TAG;U32(c,0x58)=selected;U32(c,0x64)=id;
        *(uint8_t *)(c+0x60)=0; /* Remain interruptible like the old area command. */
        memcpy((void *)(c+0x10),(void *)(a+0x150),12);
    }
    return DK2ML_SKIP_ORIGINAL;
}
/* Native deletion can be entered while collision logic briefly treats the
   ongoing action as a look action. Restore its real type before end dispatch. */
static int disable_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;
    if(managed(a) && U32(a,0x13c)==6)U32(a,0x13c)=SUPPRESSION;
    return DK2ML_CALL_ORIGINAL;
}
static int end_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;uint32_t stage=U32(a,0x188);
    if(stage!=ACTIVE && stage!=LEGACY_STOP && a!=editing_action)return DK2ML_CALL_ORIGINAL;
    uintptr_t h=owner(a);
    if(h && stage==ACTIVE) {
        cancel_command(h,U32(a,0x10));
    }
    /* This plugin never acquires native view/aim locks. Do not clear another
       action's locks through the ordinary stationary suppression end handler. */
    DK2ML_SetResult(r,1);return DK2ML_SKIP_ORIGINAL;
}
/* Reuse native look-action handover: it advances at the next action's actual
   path anchor, deletes the old action, and preserves native stacking rules.
   The real type is restored before deletion and on every non-triggering exit. */
static int collision_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=r->scratch[1]=r->scratch[2]=r->scratch[3]=0;
    uintptr_t h=r->rcx,next=r->rdx;
    if(!h || !next)return DK2ML_CALL_ORIGINAL;
    uintptr_t a=first_action(h);
    if(!managed(a) || a==next || U32(a,0x13c)!=SUPPRESSION ||
       (U32(a,0x170)&3)!=2 || U32(a,0x174) || owner(a)!=h ||
       U32(h,0x1538)<2 || PTR(PTR(h,0x1530),8)!=next)return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=a;r->scratch[1]=U32(a,0x10);
    U32(a,0x13c)=6;
    return DK2ML_CALL_ORIGINAL;
}
static void collision_post(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->scratch[0];
    if(identity(a,(uint32_t)r->scratch[1]) && U32(a,0x13c)==6)U32(a,0x13c)=SUPPRESSION;
}
/* The native area command requires actual aim dot desired aim > .9999 before
   even reaching its normal target-area focus test. Moving around a fixed point
   continually changes desired aim, starving fire until movement slows.
   For our tagged command only, neutralize that settling gate for the duration
   of the call. Keep actual aim unchanged: the downstream half-metre target-area
   focus test, firearm readiness, burst timing and firing checks still run.
   Then restore desired aim and submit the real point direction to the native
   interpolator. No movement speed, actual aim, or shared constants are spoofed. */
static int area_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=0;uintptr_t h=r->rcx,c=r->rdx;
    if(!enabled || !h || !c || !walking_primary(h))return DK2ML_CALL_ORIGINAL;
    uintptr_t a=first_action(h);
    if(!managed(a) || (U32(a,0x170)&3)!=2 || owner(a)!=h ||
       !owned_command(c,U32(a,0x10)) || !fixed_target(a))return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=h;r->scratch[1]=firing_human;r->scratch[3]=(uint64_t)U32(a,0x10)<<32;
    firing_human=h;
    if((U32(h,0x1fc)&0x18) || !isfinite(F32(h,0x240)) || !isfinite(F32(h,0x244)) || !isfinite(F32(h,0x248)))return DK2ML_CALL_ORIGINAL;
    memcpy(&r->scratch[2],(void *)(h+0x24c),8);r->scratch[3]|=U32(h,0x254)|(UINT64_C(1)<<63);
    memcpy((void *)(h+0x24c),(void *)(h+0x240),12);
    U32(h,0x1fc)|=0x10;
    return DK2ML_CALL_ORIGINAL;
}
static void area_post(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t h=r->scratch[0];if(!h)return;
    firing_human=r->scratch[1];
    if(!(r->scratch[3]&(UINT64_C(1)<<63)))return;
    memcpy((void *)(h+0x24c),&r->scratch[2],8);U32(h,0x254)=(uint32_t)r->scratch[3];
    U32(h,0x1fc)&=~0x10u;
    uintptr_t a=first_action(h);
    if(!enabled || !managed(a) || U32(a,0x10)!=(uint32_t)((r->scratch[3]>>32)&0x7fffffff) || !fixed_target(a))return;
    float direction[3]={F32(a,0x150)-F32(h,0x6c),0,F32(a,0x158)-F32(h,0x74)};
    if(isfinite(direction[0]) && isfinite(direction[2]) &&
       direction[0]*direction[0]+direction[2]*direction[2]>0.000001f)
        aim_in_direction((void *)h,direction);
}
/* state.radius is passed into the real firearm spread calculation. Restrict
   the override to the local target object of our native area-fire invocation;
   restore it before returning to the command. The 1.14 area command sets
   the area-fire flag at +0x53; 1.12/1.13 use +0x4b. */
static int shot_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=0;uintptr_t t=r->rdx;
    if(!enabled || !firing_human || r->rcx!=firing_human || !t || PTR(t,0)!=0 ||
       !(*(uint8_t *)(t+(game_114?0x53:0x4b))&2) || U32(t,0x28)!=2)return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=t;r->scratch[1]=U32(t,0x38);F32(t,0x38)=aim_radius;
    return DK2ML_CALL_ORIGINAL;
}
static void shot_post(DK2ML_Regs *r,void *user) {
    (void)user;if(r->scratch[0])U32(r->scratch[0],0x38)=(uint32_t)r->scratch[1];
}
/* Native Firearm::Fire fires one round (possibly multiple pellets) and sets
   the firing-state recovery interval. Extend only this invocation's cooldown
   after a successful managed suppression shot; never shorten a slower gun's
   interval or alter shared ammo/weapon/attack parameters. */
/* Verified 114-B Equipment_Template hashes: category +0x68, internal name +0x30.
   Case-sensitive FNV-1a. The reviewed exact IDs cover handheld MGs classified
   as rifle by Workshop mods; retain the rifle-only fallback. Mounted/vehicle
   weapons are outside scope, including the two known mounted lmg definitions. */
static bool machine_gun_template(uintptr_t weapon_template) {
    if(!mg_exemption_available)return false;
    const uint32_t name=U32(weapon_template,0x30);
    switch(U32(weapon_template,0x68)) {
    case 0x4F577AAFu: /* lmg */
    case 0x583134D3u: /* uslmg */
    case 0x25DD5DD3u: /* opforlmg */
    case 0xA54814EEu: /* gpmg */
    case 0x748930D8u: /* AfrLMG */
        return name!=0x2BD4DCF0u && name!=0x0BA01F7Fu;
    case 0x0BB9A971u: /* rifle */
        switch(name) {
        case 0xEE48C8D2u: /* M240L */
        case 0x2CAFF253u: /* M249SPW */
        case 0x500B143Fu: /* M249Sup */
        case 0x10AA82A2u: /* M249SPW CIA BOps */
        case 0x9E582012u: /* M249SPW Sup CIA BOps */
        case 0xE4C7F0C9u: /* MG338 */
        case 0x675E2B63u: /* MG338Sup */
        case 0xE01876CDu: /* MK48 */
        case 0x8642F957u: /* MK48Sup */
        case 0xA5B1AED0u: /* MK48 CIA BOps */
        case 0x22C7DD74u: /* MK48 Sup CIA BOps */
        case 0x1441AF6Bu: /* PKP CIA BOps */
        case 0x4A4B8FDAu: /* RP46_MG */
        /* Project ARES: reviewed handheld MGs and MK17 L-Conversion. */
        case 0xFAFC371Du: /* reg_LAMG */
        case 0xE2B5753Au: /* reg_LAMG_Sup */
        case 0x4B1E082Du: /* reg_M240 */
        case 0x9CDF148Au: /* reg_MK17CON556 */
        case 0x6C55FFF9u: /* reg_MK17CON556_Sup */
        case 0x88960931u: /* reg_MK46_mod0 */
        case 0xA754980Eu: /* reg_MK46_mod0_Sup */
        case 0x8796079Eu: /* reg_MK46_mod1 */
        case 0xBC611F0Du: /* reg_MK46_mod1_Sup */
        case 0xF6947997u: /* reg_MK48_mod0 */
        case 0xF5947804u: /* reg_MK48_mod1 */
        case 0xD604A091u: /* sfg_LAMG */
        case 0x54B10BEEu: /* sfg_LAMG_Sup */
        case 0x4C79DC2Du: /* sfg_MK46_mod0 */
        case 0xE00B890Au: /* sfg_MK46_mod0_Sup */
        case 0x802CEC7Bu: /* sfg_MK48_mod0 */
        case 0x7F2CEAE8u: /* sfg_MK48_mod1 */
        /* Nowheraki Ground Forces / NGF Asset Pack. */
        case 0x5DAB1EC3u: /* Nowheraki_Army_HK21E_NGF */
        case 0x7C246C68u: /* Nowheraki_Army_PKM_NGF */
        case 0xA6BAD4F0u: /* Nowheraki_Army_RP46_NGF */
        case 0x7A30AB16u: /* Nowheraki_Army_RPD_NGF */
        case 0x450B77D8u: /* Nowheraki_Army_RPK_Drum_NGF */
        case 0x6869181Fu: /* Nowheraki_Army_RPK_NGF */
        case 0x16786593u: /* Russian_RPD_Assault_NGF */
        case 0x2602597Au: /* Ultranationalists_PKP_NGF */
            return true;
        default: return false;
        }
    default: return false;
    }
}
static int fire_rate_pre(DK2ML_Regs *r,void *user) {
    (void)user;r->scratch[0]=0;
    if(!enabled || suppression_fire_rate<=0 || !firing_human ||
       r->rcx!=PTR(firing_human,0x1398))return DK2ML_CALL_ORIGINAL;
    uintptr_t a=first_action(firing_human),item=r->rcx;
    if(!managed(a) || owner(a)!=firing_human || !item)return DK2ML_CALL_ORIGINAL;
    const uintptr_t weapon_template=PTR(item,0x20);
    if(!weapon_template || U32(weapon_template,0x20)!=0 || PTR(weapon_template,0x198))return DK2ML_CALL_ORIGINAL;
    /* InitBullets initializes m_magSizeBullets (uint16_t). Capacity, not
       remaining rounds or the separate projectile capacity at +0x4c,
       must meet the threshold before any MG exemption can apply. */
    if(mg_exemption_available && *(const uint16_t *)(item+0x4a)>=40u &&
       machine_gun_template(weapon_template))return DK2ML_CALL_ORIGINAL;
    r->scratch[0]=item;r->scratch[1]=(uint32_t)ceilf(1000.0f/suppression_fire_rate);
    return DK2ML_CALL_ORIGINAL;
}
static void fire_rate_post(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t item=r->scratch[0];
    if(!item || !(uint8_t)r->rax)return;
    uint32_t state=U32(item,0x2c),minimum=(uint32_t)r->scratch[1];
    if((state==9 || state==5) && U32(item,0x38)<minimum) {
        U32(item,0x38)=minimum;
        if(state==5){U32(item,0x2c)=9;U32(item,0x30)=5;U32(item,0x34)=0;}
    }
}
/* Let the native area command continuously aim at its fixed world point.
   Path-facing would otherwise overwrite that aim on every curved path leg. */
static int orientation_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t h=r->rcx,a=first_action(h);
    if(enabled && managed(a) && (U32(a,0x170)&3)==2 && owner(a)==h &&
       walking_primary(h) && find_command(h,U32(a,0x10)))return DK2ML_SKIP_ORIGINAL;
    return DK2ML_CALL_ORIGINAL;
}
/* Build 113's menu and path-facing routines were inlined. The bridges operate
   only at the two guarded native sites, and leave all other paths untouched. */
#define SUPPRESSION_113_DEFS_RVA 0x1065888u
#define SUPPRESSION_113_COUNT_RVA 0x1065890u
bool suppression_113_should_skip_orientation(uintptr_t h) {
    if(!h)return false;
    DK2ML_Regs regs={.rcx=h};
    return orientation_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL;
}
bool suppression_113_append_button(uintptr_t h,uintptr_t button_template,uintptr_t *buttons,uint32_t *count) {
    if(!enabled || !all_firearms || !h || !button_template || !buttons || !count ||
       *count>=16 || !PTR(h,0) || PTR(PTR(h,0),8)!=client_human_type ||
       !U32(h,0x32c) || client_entity(U32(h,0x10))!=h)return false;
    uint32_t slot=U32(h,0xd80);
    if(slot!=PRIMARY_SLOT && slot!=SIDEARM_SLOT)return false;
    uintptr_t weapon=PTR(h,0x430+(uintptr_t)slot*0x58);
    if(!weapon || U32(weapon,0x20)!=0 || PTR(weapon,0x198))return false;
    uintptr_t defs=PTR(image,game_115?0x10f4778:game_114_b?0x1042b18:game_114?0x10658a8:SUPPRESSION_113_DEFS_RVA);
    uint32_t n=U32(image,game_115?0x10f4780:game_114_b?0x1042b20:game_114?0x10658b0:SUPPRESSION_113_COUNT_RVA);
    if(!defs)return false;
    for(uint32_t i=0;i<n && i<4096;++i) {
        uintptr_t def=defs+(uintptr_t)i*0x10c;
        if(U32(def,0)!=SUPPRESSION || U32(def,0x34)!=0)continue;
        unsigned char entry[0x18]={0};U32(entry,8)=slot;
        uintptr_t button=(uintptr_t)create_waypoint_button((void *)button_template,(void *)def,0,entry);
        if(!button)return false;
        buttons[(*count)++]=button;
        return true;
    }
    return false;
}
/* Collision in 113 inlines DoAction, including its standing flag and
   action-table dispatch. Reuse the same pre-hook before those effects.
   The bridge resumes the original block on rejection and skips only the
   inlined dispatch on acceptance, preserving native collision continuation. */
bool suppression_113_collision_dispatch(uintptr_t a,uintptr_t h) {
    if(!a || !h || U32(a,0x13c)!=SUPPRESSION)return false;
    if(owner(a)!=h)return false;
    DK2ML_Regs regs={.rcx=a};
    return action_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL;
}
#include "native_113.h"
#include "native_114_b.h"
#include "native_115.h"
#ifdef GAMEPLAY_SUITE_BUILD
void gameplay_clear_code_edit_pre(DK2ML_Regs *regs);
void gameplay_clear_code_edit_post(DK2ML_Regs *regs);
#endif
static int changed_action_pre(DK2ML_Regs *r,void *user) {
    (void)user;uintptr_t a=r->rcx;
#ifdef GAMEPLAY_SUITE_BUILD
    if(game_114_b||game_115)gameplay_clear_code_edit_pre(r);
#endif
    r->scratch[0]=editing_action;
    if(managed(a)) {
        editing_action=a;
        uintptr_t h=owner(a);if(h)cancel_command(h,U32(a,0x10));
        U32(a,0x188)=0;
    } else if(U32(a,0x188)==LEGACY_STOP) {editing_action=a;U32(a,0x188)=0;}
    return DK2ML_CALL_ORIGINAL;
}
static void changed_action_post(DK2ML_Regs *r,void *user) {
    (void)user;editing_action=r->scratch[0];
#ifdef GAMEPLAY_SUITE_BUILD
    if(game_114_b||game_115)gameplay_clear_code_edit_post(r);
#endif
}
/* 1.12 Net_ReceiveEvent tail-calls OnClientChangedAction for event 0x15;
   in 1.13 the same handler is inlined in Net_ReceiveEvent. Scope the legacy
   restart logic to that event only, before native serialization copies state. */
static int changed_event_pre_113(DK2ML_Regs *r,void *user) {
    r->scratch[1]=(uint32_t)r->r8==0x15 && r->rcx;
    if(r->scratch[1])return changed_action_pre(r,user);
    return DK2ML_CALL_ORIGINAL;
}
static void changed_event_post_113(DK2ML_Regs *r,void *user) {
    if(r->scratch[1])changed_action_post(r,user);
}
static void cancel_all_managed(void) {
    for(uint32_t id=1;id<12000;++id) {
        uintptr_t h=entity(id);
        if(!h || !PTR(h,0) || PTR(PTR(h,0),8)!=human_type || U32(h,0x10)!=id)continue;
        uintptr_t a=first_action(h);
        if(managed(a) && (U32(a,0x170)&3)==2 && owner(a)==h)disable_action((void *)a);
    }
}
static void changed(const DK2ML_Option *o,void *user) {
    (void)o;(void)user;
    normalize_settings();refresh_previews();apply_intensity();
    if(!enabled || (previous_all_firearms && !all_firearms))cancel_all_managed();
    previous_all_firearms=all_firearms;
    if(config[0]) {
        wchar_t value[32];
        WritePrivateProfileStringW(L"Plugin",L"Enabled",enabled?L"1":L"0",config);
        WritePrivateProfileStringW(L"Plugin",L"AllFirearms",all_firearms?L"1":L"0",config);
        swprintf(value,32,L"%.3f",minimum_distance);WritePrivateProfileStringW(L"Targeting",L"MinimumDistanceMeters",value,config);
        swprintf(value,32,L"%.3f",aim_radius);WritePrivateProfileStringW(L"Targeting",L"AimRadiusMeters",value,config);
        swprintf(value,32,L"%.3f",near_miss_suppression);WritePrivateProfileStringW(L"Intensity",L"SuppressionNearMiss",value,config);
        swprintf(value,32,L"%.3f",area_suppression_rate);WritePrivateProfileStringW(L"Intensity",L"SuppressiveFireSuppressionPerSecond",value,config);
        swprintf(value,32,L"%.3f",suppression_fire_rate);WritePrivateProfileStringW(L"Firing",L"SuppressionRoundsPerSecond",value,config);
    }
}
static void targeting_changed(const DK2ML_Option *o,void *user) {
    (void)o;(void)user;
    minimum_distance=(minimum_distance_option+1)/10.0f;
    aim_radius=(aim_radius_option+1)/10.0f;
    suppression_fire_rate=(float)fire_rate_option;
    changed(NULL,NULL);
}
static void intensity_changed(const DK2ML_Option *o,void *user) {
    (void)o;(void)user;
    near_miss_suppression=(float)near_miss_option;
    area_suppression_rate=25.0f+5.0f*buildup_option;
    changed(NULL,NULL);
}
static void draw_settings(void) {
    r5k_settings_heading(api,imgui_text,"Moving Suppression",false);
    if(imgui_checkbox("Enable moving suppression",&enabled))changed(NULL,NULL);
    if(imgui_checkbox("Allow suppressive fire with all firearms",&all_firearms))changed(NULL,NULL);
    const float min_low=0.1f,min_high=2.5f,radius_low=0.1f,radius_high=0.9f;
    if(imgui_slider("Minimum target distance (m)",float_type,&minimum_distance,&min_low,&min_high,"%.1f m",0))changed(NULL,NULL);
    if(imgui_slider("Aiming-area radius (m)",float_type,&aim_radius,&radius_low,&radius_high,"%.1f m",0))changed(NULL,NULL);
    const int rate_low=0,rate_high=25;
    if(imgui_slider("Suppression fire-rate limit (rounds/sec)",int_type,&fire_rate_option,&rate_low,&rate_high,"%d",0))targeting_changed(NULL,NULL);
    imgui_text(mg_exemption_available?"0 = unlimited. Recognized handheld MGs with 40+ round magazines are exempt.":
               "0 = unlimited. Machine gun exemption unavailable on this build. Normal fire is unchanged.");
    imgui_text("Suppression ends at the next action waypoint; another suppression retargets.");
    imgui_text("Equip a firearm first. Unsupported guns use repeated single shots.");
    r5k_settings_heading(api,imgui_text,"Increased Suppression",false);
    imgui_text("Global suppression intensity (both sides; independent of Moving Suppression).");
    const int near_min=1,near_max=10,buildup_min=0,buildup_max=15;
    if(imgui_slider("Near-miss suppression (base game: 2)",int_type,&near_miss_option,&near_min,&near_max,"%d",0))
        intensity_changed(NULL,NULL);
    if(imgui_slider("Suppressive-fire buildup (base game: 25/sec)",int_type,&buildup_option,&buildup_min,&buildup_max,buildup_choices[buildup_option],0))
        intensity_changed(NULL,NULL);
}
static void reset_module_settings(void){
 enabled=all_firearms=true;
 minimum_distance=1.0f;aim_radius=0.2f;
 near_miss_suppression=4.0f;area_suppression_rate=50.0f;suppression_fire_rate=5.0f;
 changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule settings_module={
 {sizeof(R5K_ResettableSettingsModule),"Moving Suppression",draw_settings},reset_module_settings
};
static bool hook(const char *name,uintptr_t rva,DK2ML_PreFn pre,DK2ML_PostFn post) {
    void *p=api->ResolveSymbol(name);
    return (uintptr_t)p==image+rva && api->CreateSafeHook(p,pre,post,NULL)==DK2ML_OK && api->EnableHook(p)==DK2ML_OK;
}
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;api=loader;
    unsigned version=api->GetGameVersion();
    if(version!=112 && version!=113 && version!=114 && version!=115)return 1;
    game_113=version>=113;game_114=version==114;game_114_b=gameplay_is_114_b(api);game_115=version==115;
    if(game_115&&!gameplay_is_115(api))return 1;
    globals=game_115?&globals_115:game_114_b?&globals_114_b:game_114?&globals_114:game_113?&globals_113:&globals_112;
    /* Use the inspected 114-B and 115 category/hash layouts. Preserve
       the existing limiter if the field lookup or build guard fails. */
    mg_exemption_available=(game_114_b||game_115) &&
        api->GetFieldOffset("Equipment_Template","category")==0x60 &&
        api->GetFieldOffset("Equipment","m_pTemplate")==0x20 &&
        api->GetFieldOffset("Firearm","m_magSizeBullets")==0x4a;
    api->Log("Moving Suppression: machine gun exemption=%s",mg_exemption_available?"ready":"unavailable");
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if(!camera)return 1;
    image=camera-(game_113?(game_115?0x19ed10:game_114_b?0x187f60:game_114?0x1924d0:0x1920e0):0x187f70);
    human_type=(uintptr_t)api->ResolveSymbol("Human_Server::GetType");
    client_human_type=(uintptr_t)api->ResolveSymbol("Human_Client::GetType");
    client_action_type=(uintptr_t)api->ResolveSymbol("ActionWP_Client::GetType");
    client_wall_type=(uintptr_t)api->ResolveSymbol("Wall_Client::GetType");
    int64_t primary_slot=0,sidearm_slot=0,raising_state=0,reload_finish_state=0;
    if(api->GetEnumValue("Inventory::eType","PRIMARY_WEAPON",&primary_slot)!=DK2ML_OK ||
       api->GetEnumValue("Inventory::eType","SECONDARY_WEAPON",&sidearm_slot)!=DK2ML_OK ||
       api->GetEnumValue("eEquipmentState","FIREARM_STATE_GUARDED_TO_READIED",&raising_state)!=DK2ML_OK ||
       api->GetEnumValue("eEquipmentState","FIREARM_STATE_RELOADING_TO_READIED",&reload_finish_state)!=DK2ML_OK ||
       raising_state!=4 || reload_finish_state!=11 ||
       primary_slot!=PRIMARY_SLOT || sidearm_slot!=SIDEARM_SLOT ||
       client_wall_type!=image+(game_113?(game_115?0xd10e0:game_114_b?0xc46c0:game_114?0xc98c0:0xc9450):CLIENT_WALL_TYPE_RVA))return 1;
    if(human_type!=image+(game_113?(game_115?0x2ce0e0:game_114_b?0x2a2320:game_114?0x2b7f70:0x2b77d0):0x292bd0) ||
       api->GetFieldOffset("Human_Server","m_moveFlags")!=0x1fc ||
       api->GetFieldOffset("Human_Server","m_pEquippedItem")!=0x1398 ||
       api->GetFieldOffset("Human_Server","m_commandsQueue")!=0x310 ||
       api->GetFieldOffset("ActionWP_Server","m_action")!=0x13c ||
       api->GetFieldOffset("sActionWP","state")!=0x4c ||
       api->GetFieldOffset("Human_Server::sCommand","pCallback")!=0x68 ||
       api->GetFieldOffset("Human_Server::sCommand","target")!=0x64 ||
       api->GetFieldOffset("ActionWP_Client","m_action")!=0x1f0 ||
       api->GetFieldOffset("ActionWP_Client","m_grenadeTrajectoryDirty")!=0x268 ||
       api->GetFieldOffset("Human_Client","m_ownerMask")!=0x32c ||
       api->GetFieldOffset("Human_Client","m_equippedInventorySlot")!=0xd80 ||
       api->GetFieldOffset("EqpFirearm_Template","attackTypesSuppressiveFire")!=0x1e8 ||
       api->GetFieldOffset("ObjectLibrary","m_humanFloatParams")!=0x190 ||
       api->GetFieldOffset("Equipment","m_state")!=0x2c ||
       api->GetFieldOffset("Equipment","m_stateDuration")!=0x38 ||
       api->GetFieldOffset("AI::sFirearmTarget","state")!=0x10 ||
       api->GetFieldOffset("AI::sFirearmTarget::sState","radius")!=0x28)return 1;
    create_command=(void *)api->ResolveSymbol("Human_Server::CreateQueueCommand");
    create_priority_command=(void *)api->ResolveSymbol("Human_Server::CreateQueueHighPrioCommand");
    process_equip=api->ResolveSymbol("Human_Server::ProcessCmdItemEquip");
    remove_command=(void *)api->ResolveSymbol("StaticQueue<Human_Server::sCommand,32>::Remove");
    process_area=api->ResolveSymbol("Human_Server::ProcessCmdAreaSuppression");
    aim_in_direction=(void *)api->ResolveSymbol("Human_Server::CmdAimInDirection");
    imgui_checkbox=(void *)api->ResolveSymbol("ImGui::Checkbox");
    imgui_text=(void *)api->ResolveSymbol("ImGui::Text");
    imgui_slider=(void *)api->ResolveSymbol("ImGui::SliderScalar");
    int64_t enum_float=0;
    if(!imgui_slider || api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&enum_float)!=DK2ML_OK)return 1;
    float_type=(int)enum_float;
    int64_t enum_int;
    if(api->GetEnumValue("ImGuiDataType_","ImGuiDataType_S32",&enum_int)!=DK2ML_OK)return 1;
    int_type=(int)enum_int;
    disable_action=(void *)api->ResolveSymbol("ActionWP_Server::Disable");
    move_origin=(void *)api->ResolveSymbol("ActionWP_Server::MoveToOwnerOrigin");
    create_waypoint_button=(void *)api->ResolveSymbol("CreateWaypointUIButton");
    if((uintptr_t)create_command!=image+(game_113?(game_115?0x2dce60:game_114_b?0x2af080:game_114?0x2c7670:0x2c6ed0):0x29f910) || (uintptr_t)create_priority_command!=image+(game_113?(game_115?0x2dd0c0:game_114_b?0x2af270:game_114?0x2c78c0:0x2c7120):0x29fb30) ||
       (uintptr_t)process_equip!=image+(game_113?(game_115?0x2df310:game_114_b?0x2b1090:game_114?0x2c9ac0:0x2c9320):0x2a1910) || (uintptr_t)remove_command!=image+(game_113?(game_115?0x2ed8a0:game_114_b?0x2bf790:game_114?0x2d7120:0x2d6970):0x2b0220) ||
       (uintptr_t)process_area!=image+(game_113?(game_115?0x2e0db0:game_114_b?0x2b2c30:game_114?0x2cb370:0x2cabd0):0x2a34c0) || (uintptr_t)disable_action!=image+(game_113?(game_115?0x2bd2e0:game_114_b?0x294dd0:game_114?0x2a76f0:0x2a6f50):0x285680) ||
       (uintptr_t)move_origin!=image+(game_113?(game_115?0x2c2280:game_114_b?0x2989c0:game_114?0x2acfb0:0x2ac810):0x289680) || (uintptr_t)aim_in_direction!=image+(game_113?(game_115?0x2dcbe0:game_114_b?0x2aed20:game_114?0x2c71b0:0x2c6a10):0x29f610) ||
       !imgui_checkbox || !imgui_text || (uintptr_t)create_waypoint_button!=image+(game_113?(game_115?0x10b800:game_114_b?0xfb020:game_114?0x109820:0x1092f0):0xfb4b0) ||
       client_human_type!=image+(game_113?(game_115?0xb2c90:game_114_b?0xaa3b0:game_114?0xaade0:0xaa980):0xab830) || client_action_type!=image+(game_113?(game_115?0x9bfe0:game_114_b?0x97740:game_114?0x93840:0x933e0):0x98050))return 1;
    if(game_114_b&&!suppression_validate_114_b())return 1;
    if(game_115&&!suppression_validate_115())return 1;
    const wchar_t *dir=api->GetConfigDir();
    if(dir && wcslen(dir)+13<MAX_PATH) {
        swprintf(config,MAX_PATH,L"%lssettings.ini",dir);
        enabled=GetPrivateProfileIntW(L"Plugin",L"Enabled",1,config)!=0;
        all_firearms=GetPrivateProfileIntW(L"Plugin",L"AllFirearms",1,config)!=0;
        wchar_t value[48];
        GetPrivateProfileStringW(L"Targeting",L"MinimumDistanceMeters",L"1.0",value,48,config);minimum_distance=wcstof(value,NULL);
        GetPrivateProfileStringW(L"Targeting",L"AimRadiusMeters",L"0.2",value,48,config);aim_radius=wcstof(value,NULL);
        GetPrivateProfileStringW(L"Intensity",L"SuppressionNearMiss",L"4.0",value,48,config);near_miss_suppression=wcstof(value,NULL);
        GetPrivateProfileStringW(L"Intensity",L"SuppressiveFireSuppressionPerSecond",L"50.0",value,48,config);area_suppression_rate=wcstof(value,NULL);
        GetPrivateProfileStringW(L"Firing",L"SuppressionRoundsPerSecond",L"5.0",value,48,config);suppression_fire_rate=wcstof(value,NULL);
    }
    normalize_settings();
    previous_all_firearms=all_firearms;
    DK2ML_Option o={0};o.structSize=sizeof(o);o.type=DK2ML_OPTION_HEADER;o.label="Moving Suppression";
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.type=DK2ML_OPTION_BOOL;o.label="Allow suppressive fire with all firearms";o.value=&all_firearms;o.onChange=changed;
    o.tooltip="Allow suppression with any equipped firearm, including pistols, rather than only weapons that normally support suppressive fire. Requires moving suppression.";
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.type=DK2ML_OPTION_BOOL;o.label="Enable moving suppression";o.value=&enabled;o.onChange=changed;
    o.tooltip="Allow troopers to advance while suppressing an area until they reach their next action waypoint. Start suppression without sprinting, crouching or a go code.";
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.type=DK2ML_OPTION_CHOICE;o.label="Minimum target distance (m)";o.tooltip="Prevent suppression targets from being placed too close to the firing trooper. Existing waypoints are unaffected.";
    o.value=&minimum_distance_option;o.choices=distance_choices;o.choiceCount=sizeof distance_choices/sizeof *distance_choices;o.onChange=targeting_changed;
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.label="Aiming-area radius (m)";o.tooltip="Determines how widely shots are distributed around the suppression target, independently of the area affected by suppression.";
    o.value=&aim_radius_option;o.choiceCount=9;
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.type=DK2ML_OPTION_INT;o.choices=NULL;o.choiceCount=0;
    o.label="Suppression fire-rate limit (rounds/sec)";o.tooltip=mg_exemption_available?"Limit suppressive fire to conserve ammunition. Recognized handheld MGs with magazine capacity of at least 40 rounds are exempt. Set to 0 for unlimited fire rate. Normal fire is unaffected.":"Limit suppressive fire to conserve ammunition. Machine gun exemption is unavailable on this build. Set to 0 for unlimited fire rate. Normal fire is unaffected.";
    o.value=&fire_rate_option;o.min=0;o.max=25;
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o=(DK2ML_Option){.structSize=sizeof o,.type=DK2ML_OPTION_HEADER,.label="Increased Suppression"};
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.type=DK2ML_OPTION_INT;o.label="Near-miss suppression (base game: 2)";
    o.tooltip="Determines how strongly characters react to bullets passing nearby. Applies to both sides.";
    o.value=&near_miss_option;o.min=1;o.max=10;o.onChange=intensity_changed;
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    o.type=DK2ML_OPTION_CHOICE;o.label="Suppressive-fire buildup (base game: 25/sec)";
    o.tooltip="Determines how quickly characters become suppressed by suppressive fire, including stationary suppression. Applies to both sides.";
    o.value=&buildup_option;o.choices=buildup_choices;o.choiceCount=sizeof buildup_choices/sizeof *buildup_choices;
    if(api->AddOption(&o)!=DK2ML_OK)return 1;
    if(api->PublishInterface("Rake5000.Settings.MovingSuppression",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 1;
    if(!create_preview_copy())return 1;
    if(!hook("ActionWP_Server::DoAction",(game_113?(game_115?0x2bd460:game_114_b?0x294f60:game_114?0x2a7870:0x2a70d0):0x285840),action_pre,NULL) ||
       !hook("ActionWP_Server::Disable",(game_113?(game_115?0x2bd2e0:game_114_b?0x294dd0:game_114?0x2a76f0:0x2a6f50):0x285680),disable_pre,NULL) ||
       !hook("ActionWP_Server::ActionSuppressionEnd",(game_113?(game_115?0x2bea90:game_114_b?0x295f00:game_114?0x2a9390:0x2a8bf0):0x286910),end_pre,NULL) ||
       !hook("Human_Server::OnActionWaypointCollision",(game_113?(game_115?0x2ec200:game_114_b?0x2be4a0:game_114?0x2d5a80:0x2d52d0):0x2aee70),collision_pre,collision_post) ||
       ((!game_113||game_114_b||game_115) && !hook("Human_Server::UpdateOrientationOnWaypoints",game_115?0x2d6ff0:game_114_b?0x2a8fe0:0x299380,orientation_pre,NULL)) ||
       !hook("Human_Server::ProcessCmdAreaSuppression",(game_113?(game_115?0x2e0db0:game_114_b?0x2b2c30:game_114?0x2cb370:0x2cabd0):0x2a34c0),area_pre,area_post) ||
       !hook("AI::Human_TryShootingFirearm",(game_113?(game_115?0x2a8990:game_114_b?0x2832b0:game_114?0x290ec0:0x290730):0x272be0),shot_pre,shot_post) ||
       !hook("Firearm::Fire",(game_113?(game_115?0x2fe2f0:game_114_b?0x2ce180:game_114?0x2e6b50:0x2e63a0):0x2bddc0),fire_rate_pre,fire_rate_post) ||
       !hook("AI::sFirearmTarget::ResetAttackSequence",(game_113?(game_115?0x2a82d0:game_114_b?0x282b20:game_114?0x290b90:0x290400):0x272430),sequence_pre,sequence_post) ||
       (!game_113 && !hook("FillUtilityOptions",0xfb7a0,utility_pre,utility_post)) ||
       !hook("CreateWaypointUIButton",(game_113?(game_115?0x10b800:game_114_b?0xfb020:game_114?0x109820:0x1092f0):0xfb4b0),button_pre,button_post) ||
       !hook("ObjectLibrary::MergeGameplaySettings",(game_113?(game_115?0x26da60:game_114_b?0x249f80:game_114?0x25a780:0x25a2d0):0x23faa0),NULL,gameplay_settings_post) ||
       !hook("sActionWP::GetLookAtDir",(game_113?(game_115?0x205100:game_114_b?0x1e7ba0:game_114?0x1f5c00:0x1f5430):0x1e2a00),look_direction_pre,NULL) ||
       !hook("GameInput::Button1_Drag",(game_113?(game_115?0x142320:game_114_b?0x131330:game_114?0x139aa0:0x139980):0x132c00),drag_pre,drag_post) ||
       !hook("Human_Client::StartPathEdit",(game_113?(game_115?0xc1510:game_114_b?0xb7870:game_114?0xb91e0:0xb8d70):0xb9860),path_edit_pre,NULL) ||
       !hook("ActionWP_Client::UpdateSuppressionTrajectory",(game_113?(game_115?0xa4c00:game_114_b?0x9ee10:game_114?0x9c320:0x9bec0):0x9ffd0),preview_pre,NULL) ||
       (game_113 && !hook("ActionWP_Client::Update",game_115?0x9f2f0:game_114_b?0x9a0d0:game_114?0x96750:0x962f0,arc_update_pre,arc_update_post)) ||
       !hook("ActionWP_Client::GetSuppressiveFireConeAngle",(game_113?(game_115?0xa5f70:game_114_b?0x9fdc0:game_114?0x9d450:0x9cff0):0xa0fc0),cone_pre,NULL) ||
       !hook("ActionWP_Client::UpdateGrenadeHighlight",(game_113?(game_115?0xa5270:game_114_b?0x9f430:game_114?0x9c940:0x9c4e0):0xa0610),highlight_pre,highlight_post) ||
       !(game_113&&!game_114_b?hook("ActionWP_Server::Net_ReceiveEvent",game_115?0x2bc390:game_114?0x2a6850:0x2a60b0,changed_event_pre_113,changed_event_post_113):
          hook("ActionWP_Server::OnClientChangedAction",game_114_b?0x294790:0x285000,changed_action_pre,changed_action_post)))return 1;
    if(game_115 ? !suppression_install_native_115() : game_114_b ? !suppression_install_native_114_b() : (game_113&&!suppression_install_native_113()))return 1;
    apply_intensity();
    api->Log("Moving Suppression 0.8.3 ready; enabled=%u; all firearms=%u; target range=%.2f-%.0fm, aim radius=%.2fm; near miss=%.1f, area suppression=%.1f/sec; fire-rate cap=%.1f rounds/sec (0=unlimited)",enabled,all_firearms,minimum_distance,maximum_distance,aim_radius,near_miss_suppression,area_suppression_rate,suppression_fire_rate);
    return 0;
}
