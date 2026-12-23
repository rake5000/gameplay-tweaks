#define WIN32_LEAN_AND_MEAN
#ifdef PORT_HOST_SYNTAX
#include "tests/windows_stub.h"
#else
#include <windows.h>
#endif
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <wchar.h>
#include <stdlib.h>
#include "sdk/include/dk2ml.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"

typedef bool (*lane_fn)(void *, uint64_t, float, bool);
typedef void (*guard_fn)(void *, bool);
static lane_fn native_lane;
static guard_fn native_guard;
static unsigned char **server_slot;
static unsigned char **human_head_slot, **human_sentinel_slot;
typedef int (*filter_fn)(void *,uint32_t,void *);
typedef struct {
    float origin[3],direction[3],distance;
    uint32_t flags;int ignore_entity;uint32_t padding;
    filter_fn filter;void *userdata;
} WallQuery;
typedef struct {
    float distance;uint32_t padding;void *entity;
    float position[3],normal[3];bool blocking,overlap;unsigned char tail[6];
} WallResult;
_Static_assert(sizeof(WallQuery)==0x38,"Native raycast query layout");
_Static_assert(sizeof(WallResult)==0x30,"Native raycast result layout");
static bool (*native_raycast)(void *,WallQuery *,WallResult *);
static filter_fn native_filter_humans;
typedef struct {float x,y,z;} FfpSightVec;
static bool (*native_line_of_sight)(const FfpSightVec *,const FfpSightVec *,float,const void *,unsigned,bool);
static unsigned char **world_slot;
static bool read_at(const void *,void *,SIZE_T);
static float f32(const void *,size_t);
static int wall_filter(void *entity,uint32_t flags,void *userdata) {
    (void)userdata;
    if((flags&0x0a)!=0x0a)return 0;
    return native_filter_humans(entity,flags,NULL)==2?2:0;
}
static bool solid_cover_separates(unsigned char *shooter,const unsigned char *buddy) {
    unsigned char *world=NULL,*collision=NULL;
    if(!world_slot||!native_raycast||!native_filter_humans||
       !read_at(world_slot,&world,8)||!world||!read_at(world+0x10,&collision,8)||!collision)return false;
    WallQuery q={0};WallResult result={0};
    q.origin[0]=f32(shooter,0x6c);q.origin[1]=f32(shooter,0x70)+1.47f;q.origin[2]=f32(shooter,0x74);
    q.direction[0]=f32(buddy,0x6c)-q.origin[0];
    q.direction[1]=f32(buddy,0x70)+1.47f-q.origin[1];
    q.direction[2]=f32(buddy,0x74)-q.origin[2];
    float length=sqrtf(q.direction[0]*q.direction[0]+q.direction[1]*q.direction[1]+q.direction[2]*q.direction[2]);
    if(!(length>0.04f))return false;
    for(unsigned i=0;i<3;i++)q.direction[i]/=length;
    q.distance=length;q.flags=0x0a;q.ignore_entity=-1;q.filter=wall_filter;
    return native_raycast(collision,&q,&result)&&result.blocking&&!result.overlap;
}
static bool friendly_in_sight(const unsigned char *shooter,const unsigned char *buddy) {
    FfpSightVec origin={f32(shooter,0x6c),f32(shooter,0x70)+1.8f,f32(shooter,0x74)};
    FfpSightVec direction={f32(buddy,0x6c)-origin.x,0,f32(buddy,0x74)-origin.z};
    float length=sqrtf(direction.x*direction.x+direction.z*direction.z);
    if(!(length>0.04f))return true;
    direction.x/=length;
    direction.z/=length;
    return native_line_of_sight(&origin,&direction,360.0f,buddy,8,true);
}
// Author: Rake5000.
static bool module_enabled=true;
static void reset_runtime_holds(void);
static float safe_zone_radius=1.0f,*native_close_radius;
/* Live tunables: only extra lane margin and idle obstruction behavior. */
static float additional_lane_clearance=0.40f;
static float idle_obstruction_scan_range=10.0f;
/* Integer twentieths of a metre, shared by loading, UI and exported setters. */
static int radius_ticks(float v,int minimum,int fallback) {
    if(!isfinite(v))return fallback;
    if(v<=minimum/20.0f)return minimum;
    if(v>=1.0f)return 20;
    return (int)floorf(v*20.0f+0.5f);
}
static float valid_lane_clearance(float v) {return radius_ticks(v,0,8)/20.0f;}
static float valid_scan_range(float v) {if(!isfinite(v))return 10.0f;if(v<1.0f)return 1.0f;if(v>30.0f)return 30.0f;return v;}

static wchar_t settings_file[1024];
static float valid_safe_radius(float value) {return radius_ticks(value,5,20)/20.0f;}
static void write_meters_decimal(wchar_t out[32],float value);
static void load_settings(const wchar_t *path) {
    wchar_t text[32];
    module_enabled=GetPrivateProfileIntW(L"FriendlyFiringLanes",L"Enabled",1,path)!=0;
    if(wcslen(path)<1024)wcscpy(settings_file,path);
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"SafeZoneRadiusMeters",L"1.0",text,32,path);
    wchar_t *radius_end;float radius=(float)wcstod(text,&radius_end);
    bool radius_invalid=radius_end==text||*radius_end||!isfinite(radius);
    safe_zone_radius=valid_safe_radius(radius_invalid?1.0f:radius);
    if(radius_invalid||radius!=safe_zone_radius){
        write_meters_decimal(text,safe_zone_radius);
        WritePrivateProfileStringW(L"FriendlyFiringLanes",L"SafeZoneRadiusMeters",text,path);
    }
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"AdditionalLaneClearanceMeters",L"0.400",text,32,path);
    wchar_t *end_clearance;float clearance=(float)wcstod(text,&end_clearance);
    bool clearance_invalid=end_clearance==text||*end_clearance||!isfinite(clearance);
    additional_lane_clearance=valid_lane_clearance(clearance_invalid?0.4f:clearance);
    if(clearance_invalid||clearance!=additional_lane_clearance){
        write_meters_decimal(text,additional_lane_clearance);
        WritePrivateProfileStringW(L"FriendlyFiringLanes",L"AdditionalLaneClearanceMeters",text,path);
    }
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"IdleObstructionScanRangeMeters",L"10.000",text,32,path);
    wchar_t *end_scan;float scan=(float)wcstod(text,&end_scan);
    idle_obstruction_scan_range=valid_scan_range(end_scan==text||*end_scan?10.0f:scan);
}
__declspec(dllexport) bool Rake5000FFP_GetEnabled(void) {return module_enabled;}
__declspec(dllexport) bool Rake5000FFP_SetEnabled(bool value) {
    if(!settings_file[0]||!WritePrivateProfileStringW(L"FriendlyFiringLanes",L"Enabled",value?L"1":L"0",settings_file))return false;
    if(value!=module_enabled) {
        module_enabled=value;reset_runtime_holds();
        if(native_close_radius)*native_close_radius=value?safe_zone_radius:0.7f;
    }
    return true;
}
/* Avoid importing swprintf from UCRTBASE.dll. On modern Windows, swprintf
 * is a header/inline wrapper, not a DLL export. Our earlier hand-authored
 * import library incorrectly listed it and caused Windows loader error 127.
 * These two settings values are bounded integers once scaled by 1000. */
static void write_unsigned_decimal(wchar_t out[32],unsigned value) {
    wchar_t digits[16];size_t n=0,i;
    do {digits[n++]=(wchar_t)(L'0'+value%10);value/=10;} while(value);
    for(i=0;i<n;i++)out[i]=digits[n-1-i];
    out[n]=0;
}
static void write_meters_decimal(wchar_t out[32],float value) {
    unsigned milli=(unsigned)floorf(value*1000.0f+0.5f);
    write_unsigned_decimal(out,milli/1000);
    size_t n=wcslen(out);
    out[n++]=L'.';out[n++]=(wchar_t)(L'0'+(milli/100)%10);
    out[n++]=(wchar_t)(L'0'+(milli/10)%10);
    out[n++]=(wchar_t)(L'0'+milli%10);out[n]=0;
}
static void write_radius_decimal(wchar_t out[32],float value) {
    unsigned milli=(unsigned)floorf(value*1000.0f+0.5f);
    out[0]=(wchar_t)(L'0'+milli/1000);
    out[1]=L'.';
    out[2]=(wchar_t)(L'0'+(milli/100)%10);
    out[3]=(wchar_t)(L'0'+(milli/10)%10);
    out[4]=(wchar_t)(L'0'+milli%10);
    out[5]=0;
}
__declspec(dllexport) float Rake5000FFP_GetSafeZoneRadius(void) {return safe_zone_radius;}
__declspec(dllexport) bool Rake5000FFP_SetSafeZoneRadius(float value) {
    if(!isfinite(value)||!settings_file[0])return false;
    value=valid_safe_radius(value);wchar_t text[32];write_radius_decimal(text,value);
    if(!WritePrivateProfileStringW(L"FriendlyFiringLanes",L"SafeZoneRadiusMeters",text,settings_file))return false;
    if(value!=safe_zone_radius) {
        safe_zone_radius=value;if(native_close_radius)*native_close_radius=module_enabled?value:0.7f;
    }
    return true;
}
__declspec(dllexport) float Rake5000FFP_GetSafeZoneDelay(void) {return 0.0f;}
__declspec(dllexport) bool Rake5000FFP_SetSafeZoneDelay(float seconds) {return seconds==0.0f;}
/* New options persist to the original INI and take effect on the next AI update.
 * They do not install, remove, or reorder any hooks. */
__declspec(dllexport) float Rake5000FFP_GetAdditionalLaneClearance(void) {return additional_lane_clearance;}
__declspec(dllexport) bool Rake5000FFP_SetAdditionalLaneClearance(float meters) {
    if(!isfinite(meters)||!settings_file[0])return false;
    meters=valid_lane_clearance(meters);wchar_t text[32];write_meters_decimal(text,meters);
    if(!WritePrivateProfileStringW(L"FriendlyFiringLanes",L"AdditionalLaneClearanceMeters",text,settings_file))return false;
    additional_lane_clearance=meters;
    return true;
}
__declspec(dllexport) float Rake5000FFP_GetIdleObstructionScanRange(void) {return idle_obstruction_scan_range;}
__declspec(dllexport) bool Rake5000FFP_SetIdleObstructionScanRange(float meters) {
    if(!isfinite(meters)||!settings_file[0])return false;
    meters=valid_scan_range(meters);wchar_t text[32];write_meters_decimal(text,meters);
    if(!WritePrivateProfileStringW(L"FriendlyFiringLanes",L"IdleObstructionScanRangeMeters",text,settings_file))return false;
    if(meters!=idle_obstruction_scan_range) {
        idle_obstruction_scan_range=meters;reset_runtime_holds();
    }
    return true;
}
__declspec(dllexport) float Rake5000FFP_GetIdleReleaseDelay(void) {return 0.0f;}
__declspec(dllexport) bool Rake5000FFP_SetIdleReleaseDelay(float seconds) {return seconds==0.0f;}
static float *allocate_radius_near(const void *site) {
    uintptr_t cursor=((uintptr_t)site+0xffff)&~(uintptr_t)0xffff;
    uintptr_t limit=(uintptr_t)site+0x70000000;
    while(cursor<limit) {
        MEMORY_BASIC_INFORMATION region;
        if(!VirtualQuery((void *)cursor,&region,sizeof(region)))break;
        uintptr_t end=(uintptr_t)region.BaseAddress+region.RegionSize;
        if(region.State==MEM_FREE&&cursor+4096<=end) {
            float *result=VirtualAlloc((void *)cursor,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);
            if(result)return result;
        }
        if(end<=cursor)break;cursor=(end+0xffff)&~(uintptr_t)0xffff;
    }
    return NULL;
}
static const DK2ML_API *api;
static bool read_at(const void *p,void *v,SIZE_T n) {
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),p,v,n,&got)&&got==n;
}
static int i32(const void *p,size_t o) {int v;memcpy(&v,(const char *)p+o,4);return v;}
static float f32(const void *p,size_t o) {float v;memcpy(&v,(const char *)p+o,4);return v;}
static void *ptr(const void *p,size_t o) {void *v;memcpy(&v,(const char *)p+o,8);return v;}
static void putptr(void *p,size_t o,void *v) {memcpy((char *)p+o,&v,8);}
static void putint(void *p,size_t o,int v) {memcpy((char *)p+o,&v,4);}

// The existing native lane helper only reads these proxy fields. Give it one
// eligible entity at a time, without modifying the real shooter's view list.
// Enumerate the native human roster: m_entitiesInView excludes friendlies.
static bool is_hvt_template(const unsigned char *definition) {
    unsigned char hvt=0;
    return definition && read_at(definition+0x37d,&hvt,1) && hvt!=0;
}
typedef enum { LANE_SHOT, LANE_IDLE } LaneMode;
static void *find_blocker_mode(unsigned char *human,unsigned char *shot,LaneMode mode) {
    if(!module_enabled)return NULL;
    unsigned char *aim=ptr(shot,0),*server=NULL;
    if (!aim || i32(human,0x138)!=0 || (shot[0x4b]&3)) return NULL;
    if (!read_at(server_slot,&server,8)||!server) return NULL;
    unsigned char *node=NULL,*sentinel=NULL;
    if (!read_at(human_head_slot,&node,8)||!read_at(human_sentinel_slot,&sentinel,8)) return NULL;
    unsigned char proxy[0x14c0]={0};
    memcpy(proxy+0x6c,human+0x6c,12);
    int one=0;putptr(proxy,0x14b0,&one);putint(proxy,0x14b8,1);
    uint64_t endpoint;float xy[2]={f32(aim,0x6c),f32(aim,0x74)};
    memcpy(&endpoint,xy,8);
    float tx=xy[0]-f32(human,0x6c),tz=xy[1]-f32(human,0x74);
    float length_squared=tx*tx+tz*tz;
    void *first_blocker=NULL;
    for (int j=0;node && node!=sentinel && j<65536;j++) {
        unsigned char *other=NULL;unsigned char row[0x200];
        if (!read_at(node+0x18,&other,8)||!other||!read_at(other,row,sizeof(row))) break;
        node=ptr(row,0x120);
        if (other==human) continue;
        one=i32(row,0x10);
        unsigned char *indexed=NULL;
        if (one<0||one>1000000||!read_at(server+0x2e8+(size_t)one*8,&indexed,8)||indexed!=other) continue;
        int category=i32(row,0x138);
        bool hvt=mode==LANE_SHOT && category==1 && is_hvt_template(ptr(row,0x20));
        if ((!hvt && (category!=0 || other==aim)) || !(f32(row,0x28)>0)) continue;
        // A low HVT can clear a shot at another target. A direct shot
        // still needs protection, regardless of stance or captive state.
        if (hvt && other!=aim && (i32(row,0x1fc)&0x20)) continue;
        putint(proxy,0x138,category);
        float dx=f32(row,0x6c)-f32(human,0x6c);
        float dy=f32(row,0x70)-f32(human,0x70);
        float dz=f32(row,0x74)-f32(human,0x74);
        float distance_squared=dx*dx+dy*dy+dz*dz;
        if(hvt) {if(other!=aim && distance_squared<0.7f*0.7f)continue;}
        else if(distance_squared<safe_zone_radius*safe_zone_radius)continue;
        if(first_blocker)continue;
        if (mode==LANE_IDLE && distance_squared>idle_obstruction_scan_range*idle_obstruction_scan_range) continue;
        if (mode==LANE_IDLE && !friendly_in_sight(human,other)) continue;
        if (mode==LANE_SHOT && solid_cover_separates(human,row)) continue;
        if (other==aim) {first_blocker=other;continue;}
        // Always preserve normal body obstruction. The extra 0.4m only applies
        // at least 0.85m ahead along this particular shot, avoiding the inflated
        // start cap that otherwise blocks nearby teammates alongside/behind us.
        if (native_lane(proxy,endpoint,0.0f,false)) {first_blocker=other;continue;}
        if (hvt) continue;
        float forward_dot=dx*tx+dz*tz;
        if (length_squared>0 && forward_dot>0 &&
            forward_dot*forward_dot>=0.7225f*length_squared &&
            native_lane(proxy,endpoint,additional_lane_clearance,false)) first_blocker=other;
    }
    return first_blocker;
}
static void *find_blocker(unsigned char *human,unsigned char *shot) {return find_blocker_mode(human,shot,LANE_SHOT);}
typedef struct {
    void *human,*weapon;
    int id;
    uint32_t last_scan;
    bool active,blocked;
} IdleHold;
static IdleHold idle_holds[256];
static void reset_runtime_holds(void) {memset(idle_holds,0,sizeof(idle_holds));}
static void map_loaded(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;reset_runtime_holds();
}
/* Holds outlive native entities during plan/map reloads. Never dereference a
 * cached human/brain until its current server index and ownership agree.
 * ReadProcessMemory also handles an entity being torn down before MAP_LOADED. */
static bool idle_hold_is_current(const IdleHold *hold,void *weapon) {
    unsigned char *server=NULL,*indexed=NULL,*brain=NULL,*current_weapon=NULL,*owner=NULL;
    int id=-1;float health=0;void *target=NULL;
    if(hold->id<0||hold->id>1000000||!hold->human||
       !read_at(server_slot,&server,8)||!server||
       !read_at(server+0x2e8+(size_t)hold->id*8,&indexed,8)||indexed!=hold->human||
       !read_at(indexed+0x10,&id,4)||id!=hold->id||
       !read_at(indexed+0x28,&health,4)||!(health>0)||
       !read_at(indexed+0x1398,&current_weapon,8)||current_weapon!=weapon||
       !read_at(indexed+0x14c0,&brain,8)||!brain||
       !read_at(brain+8,&owner,8)||owner!=indexed||
       !read_at(brain+0x58,&target,8))return false;
    return target==NULL;
}
static bool idle_hold_in_effect(const IdleHold *hold,uint32_t now) {
    return hold->active && hold->blocked && (uint32_t)(now-hold->last_scan)<=50u;
}
static void update_idle_hold(IdleHold *hold,bool blocked,uint32_t now) {
    hold->active=hold->blocked=blocked;
    hold->last_scan=now;
}
static bool suppress_idle_ready(void *weapon,uint32_t now) {
    if(!module_enabled)return false;
    int state=0;
    if(!weapon||!read_at((unsigned char *)weapon+0x2c,&state,4))return false;
    if(state!=3&&state!=4&&state!=5&&state!=6&&state!=11)return false;
    for(unsigned i=0;i<256;i++) {
        IdleHold *h=&idle_holds[i];
        if(h->weapon!=weapon||!idle_hold_in_effect(h,now))continue;
        if(idle_hold_is_current(h,weapon))return true;
        *h=(IdleHold){0};
    }
    return false;
}
static bool ready_should_be_suppressed(void *weapon) {
    unsigned char *server=NULL;
    uint32_t now=0;
    return module_enabled&&read_at(server_slot,&server,8)&&server&&
        read_at(server+8,&now,4)&&suppress_idle_ready(weapon,now);
}
static bool refresh_idle_hold(unsigned char *human,unsigned char *brain,unsigned char *weapon,uint32_t now) {
    if(!module_enabled || !human || !brain || !weapon ||
       i32(human,0x138)!=0 || !(f32(human,0x28)>0) || ptr(brain,0x58)) return false;
    const void *definition=ptr(weapon,0x20);
    if(!definition || i32(definition,0x20)!=0)return false;
    int state=i32(weapon,0x2c);
    if (state!=3&&state!=4&&state!=5&&state!=6&&state!=11) return false;
    float x=f32(human,0x240),z=f32(human,0x248),length=sqrtf(x*x+z*z);
    if (!(length>0.0001f)) return false;
    unsigned char aim[0x80]={0},shot[0xd8]={0};
    float ax=f32(human,0x6c)+idle_obstruction_scan_range*x/length,az=f32(human,0x74)+idle_obstruction_scan_range*z/length;
    memcpy(aim+0x6c,&ax,4);memcpy(aim+0x74,&az,4);putptr(shot,0,aim);
    int id=i32(human,0x10);IdleHold *hold=&idle_holds[(unsigned)id%256];
    if(hold->human!=human||hold->id!=id||hold->weapon!=weapon)
        *hold=(IdleHold){.human=human,.weapon=weapon,.id=id};
    update_idle_hold(hold,find_blocker_mode(human,shot,LANE_IDLE)!=NULL,now);
    return hold->active;
}
static void idle_safety(unsigned char *human,unsigned char *brain,uint32_t now) {
    unsigned char *weapon=human?ptr(human,0x1398):NULL;
    if(refresh_idle_hold(human,brain,weapon,now)) {
        int state=i32(weapon,0x2c);
        if(state!=6&&state!=3)native_guard(weapon,true);
    }
}
/* ModLoader port of FFP v0.26. Original gameplay behavior is unchanged at defaults.
 * Do NOT install the old ReShade FFP add-on or settings provider together with this DLL.
 */
DK2ML_PLUGIN_MANIFEST(3,"Friendly Fire Prevention","0.27.8","Rake5000","",116);
static unsigned char *game_image;
typedef struct RadiusSite {
    unsigned char *address;
    unsigned char original[8], installed[8];
    bool patched;
} RadiusSite;
static RadiusSite radius_sites[3];
static bool ui_enabled;
static float ui_radius,ui_lane_clearance,ui_scan_range;
static int ui_radius_choice,ui_clearance_choice;
static const char *const radius_choices[]={"0.25 m","0.30 m","0.35 m","0.40 m","0.45 m","0.50 m","0.55 m","0.60 m","0.65 m","0.70 m","0.75 m","0.80 m","0.85 m","0.90 m","0.95 m","1.00 m"};
static const char *const clearance_choices[]={"0.00 m","0.05 m","0.10 m","0.15 m","0.20 m","0.25 m","0.30 m","0.35 m","0.40 m","0.45 m","0.50 m","0.55 m","0.60 m","0.65 m","0.70 m","0.75 m","0.80 m","0.85 m","0.90 m","0.95 m","1.00 m"};

static bool write_radius_instruction(unsigned char *address,const unsigned char bytes[8]) {
    DWORD old,ignored;
    if(!VirtualProtect(address,8,PAGE_EXECUTE_READWRITE,&old))return false;
    memcpy(address,bytes,8);
    VirtualProtect(address,8,old,&ignored);
    FlushInstructionCache(GetCurrentProcess(),address,8);
    return true;
}

static void restore_radius_instruction(void) {
    for(unsigned i=0;i<sizeof radius_sites/sizeof *radius_sites;i++) {
        RadiusSite *site=&radius_sites[i];
        if(site->patched && !memcmp(site->address,site->installed,8) &&
           write_radius_instruction(site->address,site->original))site->patched=false;
    }
    // Keep the allocation alive while game threads could still reference it.
}

static unsigned prepare_radius_sites(void) {
    static const uintptr_t rva=0x2b48be,stock_radius=0x8b45c8;
    static const unsigned char load[]={0xf3,0x0f,0x10,0x05};
    float stock;
    if(!read_at(game_image+stock_radius,&stock,sizeof stock)||stock!=0.7f)return false;
    RadiusSite *site=&radius_sites[0];
    site->address=game_image+rva;
    if(site->patched || !read_at(site->address,site->original,8) ||
       memcmp(site->original,load,sizeof load))return false;
    int32_t displacement;
    memcpy(&displacement,site->original+4,4);
    if((int64_t)rva+8+displacement!=(int64_t)stock_radius)return false;
    return 1;
}

static bool install_radius_instruction(void) {
    unsigned count=prepare_radius_sites();
    if(!count)return false;
    native_close_radius=allocate_radius_near(radius_sites[0].address+8);
    if(!native_close_radius)return false;
    *native_close_radius=module_enabled?safe_zone_radius:0.7f;
    for(unsigned i=0;i<count;i++) {
        RadiusSite *site=&radius_sites[i];
        int64_t distance=(int64_t)(uintptr_t)native_close_radius-(int64_t)(uintptr_t)(site->address+8);
        if(distance<INT32_MIN || distance>INT32_MAX) {
            VirtualFree(native_close_radius,0,MEM_RELEASE);
            native_close_radius=NULL;
            return false;
        }
        int32_t displacement=(int32_t)distance;
        memcpy(site->installed,site->original,8);
        memcpy(site->installed+4,&displacement,4);
    }
    for(unsigned i=0;i<count;i++) {
        RadiusSite *site=&radius_sites[i];
        if(!write_radius_instruction(site->address,site->installed)) {
            restore_radius_instruction();
            return false;
        }
        site->patched=true;
    }
    return true;
}

static int bullet_filter_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    /* R8 is the shooting faction in the native bullet raycast callback. */
    if(!module_enabled || (uint32_t)r->r8!=0 || !r->rcx)return DK2ML_CALL_ORIGINAL;
    const unsigned char *hit=(const void *)(uintptr_t)r->rcx;
    const unsigned char *vtable=ptr(hit,0);
    if(vtable && ptr(vtable,8)==game_image+(0x2dbda0) &&
       i32(hit,0x138)==1 && is_hvt_template(ptr(hit,0x20))) {
        r->rax=0; /* Ignore this hit and continue the raycast. */
        return DK2ML_SKIP_ORIGINAL;
    }
    return DK2ML_CALL_ORIGINAL;
}
static _Thread_local unsigned char *ready_brain;
static _Thread_local void *blocked_shot_weapon;
static bool refresh_stale_idle_ready(unsigned char *human,unsigned char *weapon) {
    if(!human||!weapon)return false;
    int state=i32(weapon,0x2c);
    if(state!=3&&state!=6)return false;
    int id=i32(human,0x10);
    IdleHold *hold=&idle_holds[(unsigned)id%256];
    if(!hold->active||!hold->blocked||hold->human!=human||hold->id!=id||
       hold->weapon!=weapon||!idle_hold_is_current(hold,weapon))return false;
    unsigned char *server=NULL;
    uint32_t now;
    return read_at(server_slot,&server,8)&&server&&read_at(server+8,&now,4)&&
           refresh_idle_hold(human,ptr(human,0x14c0),weapon,now);
}
static int shoot_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    r->scratch[0]=(uintptr_t)blocked_shot_weapon;
    blocked_shot_weapon=NULL;
    unsigned char *human=(void *)(uintptr_t)r->rcx,*shot=(void *)(uintptr_t)r->rdx;
    if(!module_enabled || !human || !shot)return DK2ML_CALL_ORIGINAL;
    void *weapon=ptr(human,0x1398);
    const void *definition=weapon?ptr(weapon,0x20):NULL;
    if(!definition || i32(definition,0x20)!=0)return DK2ML_CALL_ORIGINAL;
    int state=i32(weapon,0x2c);
    if(state!=3 && state!=4 && state!=5 && state!=6 && state!=11)return DK2ML_CALL_ORIGINAL;
    void *blocker=find_blocker(human,shot);
    if(!blocker)return DK2ML_CALL_ORIGINAL;
    if(i32(blocker,0x138)==1 || !friendly_in_sight(human,blocker)) {
        // Only a readied weapon can fire here. Let the native readiness
        // transitions run with the original target state and no guard request.
        if(state==5) {
            // The skipping hook does not receive its post callback.
            blocked_shot_weapon=(void *)(uintptr_t)r->scratch[0];
            r->rax=0;
            return DK2ML_SKIP_ORIGINAL;
        }
        return DK2ML_CALL_ORIGINAL;
    }
    // Preserve native obstruction and the teammate readiness hold.
    putint(shot,0x28,6);
    putptr(shot,0x30,blocker);
    if(state!=6)native_guard(weapon,true);
    blocked_shot_weapon=weapon;
    return DK2ML_CALL_ORIGINAL;
}
static void shoot_post(DK2ML_Regs *r,void *u) {
    (void)u;
    blocked_shot_weapon=(void *)(uintptr_t)r->scratch[0];
}
/* Outlined ReadyAim receives the human, whose equipped item is at +0x1398. */
static int ready_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    if(!module_enabled||!r->rcx)return DK2ML_CALL_ORIGINAL;
    void *weapon=ptr((void *)(uintptr_t)r->rcx,0x1398);
    if(!weapon)return DK2ML_CALL_ORIGINAL;
    if(weapon==blocked_shot_weapon||ready_should_be_suppressed(weapon))
        return DK2ML_SKIP_ORIGINAL;
    // A moving idle actor can request ReadyAim between scans. Revalidate an
    // expired blocked hold before the native command can start raising again.
    if(refresh_stale_idle_ready((void *)(uintptr_t)r->rcx,weapon))
        return DK2ML_SKIP_ORIGINAL;
    return DK2ML_CALL_ORIGINAL;
}
static int think_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    r->scratch[0]=(uintptr_t)ready_brain;
    ready_brain=(void *)(uintptr_t)r->rcx;
    return DK2ML_CALL_ORIGINAL;
}
static void think_post(DK2ML_Regs *r,void *u) {
    (void)u;
    ready_brain=(void *)(uintptr_t)r->scratch[0];
}
static int idle_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    r->scratch[0]=r->rcx; /* RCX may be clobbered by the original routine. */
    return DK2ML_CALL_ORIGINAL;
}
static void idle_post(DK2ML_Regs *r,void *u) {
    (void)u;
    unsigned char *brain=(unsigned char *)(uintptr_t)r->scratch[0],*server=NULL;
    if(brain && read_at(server_slot,&server,8)&&server)
        idle_safety(ptr(brain,8),brain,(uint32_t)i32(server,8));
}
static bool hook_at(uintptr_t rva,DK2ML_PreFn pre,DK2ML_PostFn post) {
    void *at=game_image+rva;
    return api->CreateSafeHook(at,pre,post,NULL)==DK2ML_OK && api->EnableHook(at)==DK2ML_OK;
}
static void ui_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetEnabled(ui_enabled))api->Log("FFP: failed to save Enabled");
    ui_enabled=Rake5000FFP_GetEnabled();
}
static void radius_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetSafeZoneRadius(ui_radius))api->Log("FFP: failed to save SafeZoneRadiusMeters");
    ui_radius=Rake5000FFP_GetSafeZoneRadius();
    ui_radius_choice=radius_ticks(ui_radius,5,20)-5;
}
static void clearance_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetAdditionalLaneClearance(ui_lane_clearance))api->Log("FFP: failed to save AdditionalLaneClearanceMeters");
    ui_lane_clearance=Rake5000FFP_GetAdditionalLaneClearance();
    ui_clearance_choice=radius_ticks(ui_lane_clearance,0,8);
}
static void radius_choice_changed(const DK2ML_Option *o,void *u) {
    ui_radius=(ui_radius_choice+5)/20.0f;radius_changed(o,u);
}
static void clearance_choice_changed(const DK2ML_Option *o,void *u) {
    ui_lane_clearance=ui_clearance_choice/20.0f;clearance_changed(o,u);
}
static void scan_range_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetIdleObstructionScanRange(ui_scan_range))api->Log("FFP: failed to save IdleObstructionScanRangeMeters");
    ui_scan_range=Rake5000FFP_GetIdleObstructionScanRange();
}
static bool (*imgui_checkbox)(const char*,bool*);
static void (*imgui_text)(const char*,...);
static bool (*imgui_slider)(const char*,int,void*,const void*,const void*,const char*,int);
static int imgui_float_type,imgui_int_type=-1,imgui_no_input;
static void draw_shared_settings(void) {
    if(!imgui_checkbox||!imgui_slider||!imgui_text)return;
    r5k_settings_heading(api,imgui_text,"Friendly Fire Prevention",false);
    ui_enabled=module_enabled;
    if(imgui_checkbox("Enabled##ffp",&ui_enabled))ui_changed(NULL,NULL);
    ui_radius=safe_zone_radius;
    ui_lane_clearance=additional_lane_clearance;
    if(imgui_int_type>=0&&imgui_no_input){
        const int low=0,radius_high=15,clearance_high=20;
        ui_radius_choice=radius_ticks(ui_radius,5,20)-5;
        ui_clearance_choice=radius_ticks(ui_lane_clearance,0,8);
        if(imgui_slider("Safe-to-shoot radius##ffp",imgui_int_type,&ui_radius_choice,&low,&radius_high,radius_choices[ui_radius_choice],imgui_no_input))
            radius_choice_changed(NULL,NULL);
        if(imgui_slider("Clearance around friendlies##ffp",imgui_int_type,&ui_clearance_choice,&low,&clearance_high,clearance_choices[ui_clearance_choice],imgui_no_input))
            clearance_choice_changed(NULL,NULL);
    }else{
        /* Older ImGui: setters still enforce the identical discrete values. */
        const float low=0.25f,high=1.0f,margin_low=0.0f;
        if(imgui_slider("Safe-to-shoot radius##ffp",imgui_float_type,&ui_radius,&low,&high,"%.2f m",0))
            radius_changed(NULL,NULL);
        if(imgui_slider("Clearance around friendlies##ffp",imgui_float_type,&ui_lane_clearance,&margin_low,&high,"%.2f m",0))
            clearance_changed(NULL,NULL);
    }
    const float scan_low=1.0f,scan_high=30.0f;
    ui_scan_range=idle_obstruction_scan_range;
    if(imgui_slider("Weapon-lowering range##ffp",imgui_float_type,&ui_scan_range,&scan_low,&scan_high,"%.1f m",0))
        scan_range_changed(NULL,NULL);
    imgui_text("Changes apply immediately. Disabled restores native behavior.");
}
static void reset_module_settings(void){
 ui_enabled=true;ui_radius=1.0f;ui_lane_clearance=0.40f;
 ui_scan_range=10.0f;
 ui_changed(NULL,NULL);radius_changed(NULL,NULL);
 clearance_changed(NULL,NULL);scan_range_changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule settings_provider={
 {sizeof(R5K_ResettableSettingsModule),"Friendly Fire Prevention",draw_shared_settings},reset_module_settings
};
static void register_shared_settings(void) {
    imgui_checkbox=(void *)api->ResolveSymbol("ImGui::Checkbox");
    imgui_text=(void *)api->ResolveSymbol("ImGui::Text");
    imgui_slider=(void *)api->ResolveSymbol("ImGui::SliderScalar");
    int64_t f=0;
    if(!imgui_checkbox||!imgui_text||!imgui_slider||
       api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&f)!=DK2ML_OK) {
        api->Log("FFP: shared-menu provider unavailable; ModLoader options remain available");return;
    }
    imgui_float_type=(int)f;
    int64_t integer=0,no_input=0;
    if(api->GetEnumValue("ImGuiDataType_","ImGuiDataType_S32",&integer)==DK2ML_OK)imgui_int_type=(int)integer;
    if(api->GetEnumValue("ImGuiSliderFlags_","ImGuiSliderFlags_NoInput",&no_input)==DK2ML_OK)imgui_no_input=(int)no_input;
    if(api->PublishInterface("Rake5000.Settings.FriendlyFiringLanes",1,&settings_provider)!=DK2ML_OK)
        api->Log("FFP: shared-menu provider could not register (old settings DLL still installed?)");
}

static bool check_game_build(void) {
    /* Validate readable x64 image structure, not an exact release fingerprint.
     * The helpers and patch bytes actually used are checked below. */
    void *camera=api->ResolveSymbol("GameClient::UpdateCamera");
    MEMORY_BASIC_INFORMATION region;
    if(!camera||!VirtualQuery(camera,&region,sizeof region))return false;
    unsigned char *im=region.AllocationBase;
    IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!im||!read_at(im,&dos,sizeof dos)||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<=0||
       !read_at(im+dos.e_lfanew,&nt,sizeof nt)||nt.Signature!=IMAGE_NT_SIGNATURE||
       nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)return false;
    if(!api->GetGameVersion||api->GetGameVersion()!=116||
       nt.FileHeader.TimeDateStamp!=0x6b2bada8||nt.OptionalHeader.SizeOfImage!=0x1586000||
       camera!=im+0x1a67e0||api->ResolveSymbol("g_pGameClient")!=im+0x110ede0||
       api->ResolveSymbol("g_pGameServer")!=im+0x1110df8||
       api->ResolveSymbol("g_pGameInput")!=im+0x10e4870)return false;
    game_image=im;
    return true;
}
static bool resolve_115_helpers(void) {
    static const struct {const char *name;uintptr_t rva;} symbols[]={
        {"AI::Human_TryShootingFirearm",0x2b5f50},
        {"AI::BrainPlayer::Think",0x2c84e0},
        {"AI::BrainPlayer::DoIdle",0x2c7cf0},
        {"AI::Human_TryCrouchedReloadingIfEmpty",0x2b2d60},
        {"Human_Server::CmdFirearmReadyAim",0x2eacb0},
        {"FilterOutBulletCollisions",0x30bc50},
        {"AI::Human_HasFriendliesInLOF",0x2b3410},
        {"AI::Human_GetLOS",0x2b4680},
        {"GameCommon::HasLineOfSight",0x241c80},
        {"g_overtheshoulderrange",0x8b45c8},
        {"Firearm::Guard",0x30bb50},
        {"CollisionWorld::RaycastClosestHit",0x214410},
        {"FilterOutHumans",0x239060},
        {"Human_Server::GetType",0x2dbda0},
        {"Human_Server::typeList",0x8bdbb8},
        {"g_pGameServer",0x1110df8},
        {"g_pGameCommon",0x110ff50}
    };
    for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)
        if(api->ResolveSymbol(symbols[i].name)!=game_image+symbols[i].rva)return false;
    static const unsigned char ready_head[]={0x48,0x83,0xec,0x08,0x48,0x8b,0x91,0x98,0x13,0x00,0x00,0x48,0x85,0xd2};
    static const unsigned char idle_head[]={0x48,0x89,0x5c,0x24,0x18,0x56,0x48,0x83,0xec,0x40,0x48,0x8b,0x05,0xf7,0x90,0xe4,0x00};
    static const unsigned char idle_call[]={0xe8,0x61,0xec,0xff,0xff};
    static const unsigned char idle_tail[]={0xe9,0xe5,0xac,0xfe,0xff};
    if(memcmp(game_image+0x2eacb0,ready_head,sizeof ready_head)||
       memcmp(game_image+0x2c7cf0,idle_head,sizeof idle_head)||
       memcmp(game_image+0x2c908a,idle_call,sizeof idle_call)||
       memcmp(game_image+0x2c8076,idle_tail,sizeof idle_tail)||
       api->GetFieldOffset("Human_Server","m_pEquippedItem")!=0x1398||
       api->GetFieldOffset("Human_Server","m_pBrain")!=0x14c0||
       api->GetFieldOffset("Human_Server","m_moveFlags")!=0x1fc||
       api->GetFieldOffset("Equipment","m_state")!=0x2c||
       api->GetFieldOffset("AI::sFirearmTarget","state")!=0x10)return false;
    native_lane=(lane_fn)(game_image+0x2b3410);
    native_guard=(guard_fn)(game_image+0x30bb50);
    native_raycast=(bool (*)(void *,WallQuery *,WallResult *))(game_image+0x214410);
    native_filter_humans=(filter_fn)(game_image+0x239060);
    native_line_of_sight=(bool (*)(const FfpSightVec *,const FfpSightVec *,float,const void *,unsigned,bool))(game_image+0x241c80);
    server_slot=(unsigned char **)(game_image+0x1110df8);
    world_slot=(unsigned char **)(game_image+0x110ff50);
    human_head_slot=(unsigned char **)(game_image+0x8bdbc0);
    human_sentinel_slot=(unsigned char **)(game_image+0x8bdbb8);
    return true;
}

static bool settings_path(wchar_t *out,size_t capacity,const wchar_t *dir) {
    static const wchar_t filename[]=L"DK2FriendlyFiringLanes.ini";
    if(!dir||!dir[0])return false;
    size_t count=wcslen(dir);
    bool separator=dir[count-1]!=L'\\'&&dir[count-1]!=L'/';
    if(count+wcslen(filename)+(separator?1:0)>=capacity)return false;
    wcscpy(out,dir);
    if(separator)wcscat(out,L"\\");
    wcscat(out,filename);
    return true;
}
static bool load_configuration(void) {
    wchar_t target[1024],legacy[1024];
    if(!api->GetConfigDir||!settings_path(target,1024,api->GetConfigDir()))return false;
    DWORD attributes=GetFileAttributesW(target);
    if(attributes==INVALID_FILE_ATTRIBUTES){
        if(GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
        if(!api->GetGameDir||!settings_path(legacy,1024,api->GetGameDir()))return false;
        attributes=GetFileAttributesW(legacy);
        if(attributes!=INVALID_FILE_ATTRIBUTES){
            if(attributes&FILE_ATTRIBUTE_DIRECTORY)return false;
            /* No replacement: a newer settings file always takes precedence.
               COPY_ALLOWED also handles a game installed on a different drive. */
            if(!MoveFileExW(legacy,target,MOVEFILE_COPY_ALLOWED)){
                api->Log("FFP: could not migrate %ls to %ls (error %u)",legacy,target,(unsigned)GetLastError());
                return false;
            }
            api->Log("FFP: migrated settings to %ls",target);
        }else{
            DWORD error=GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND&&error!=ERROR_PATH_NOT_FOUND)return false;
        }
    }else if(attributes&FILE_ATTRIBUTE_DIRECTORY)return false;
    load_settings(target);
    return true;
}
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;
    api=loader;
    if(!api||api->apiVersion<3)return 1;
    if(!check_game_build()||!resolve_115_helpers()){
        api->Log("FFP: game build/helper check failed; refusing to patch");return 2;
    }
    if(!load_configuration()){
        api->Log("FFP: could not resolve or migrate settings file");return 3;
    }
    ui_enabled=module_enabled;
    ui_radius=safe_zone_radius;
    ui_lane_clearance=additional_lane_clearance;
    ui_radius_choice=radius_ticks(ui_radius,5,20)-5;
    ui_clearance_choice=radius_ticks(ui_lane_clearance,0,8);
    ui_scan_range=idle_obstruction_scan_range;
    if(!install_radius_instruction()){
        api->Log("FFP: native radius operand changed; refusing to patch");return 4;
    }
    /* The shared shoot hook MUST NOT check the original 15-byte prologue:
       Moving Suppression may already be installed by ModLoader here. */
    if(!hook_at(0x2b5f50,shoot_pre,shoot_post) ||
       !hook_at(0x2c7cf0,idle_pre,idle_post) ||
       !hook_at(0x2eacb0,ready_pre,NULL) ||
       !hook_at(0x2c84e0,think_pre,think_post) ||
       !hook_at(0x30bc50,bullet_filter_pre,NULL)){
        restore_radius_instruction();
        api->Log("FFP: failed to install one or more safe hooks");return 5;
    }
    DK2ML_Option opt={0};
    opt.structSize=sizeof opt; opt.type=DK2ML_OPTION_HEADER; opt.label="Friendly Fire Prevention";
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.type=DK2ML_OPTION_BOOL;opt.label="Enabled";opt.tooltip="Prevent troopers from firing through teammates and HVTs.";
    opt.value=&ui_enabled;opt.onChange=ui_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.type=DK2ML_OPTION_CHOICE;opt.label="Safe-to-shoot radius (m)";
    opt.tooltip="Teammates within this distance of the shooter do not block firing, allowing troopers to shoot while standing close together.";
    opt.value=&ui_radius_choice;opt.choices=radius_choices;opt.choiceCount=16;opt.onChange=radius_choice_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.label="Clearance around friendlies (m)";
    opt.tooltip="Additional safety margin around teammates to prevent shots from passing too close to them.";
    opt.value=&ui_clearance_choice;opt.choices=clearance_choices;opt.choiceCount=21;opt.onChange=clearance_choice_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.type=DK2ML_OPTION_FLOAT;opt.choices=NULL;opt.choiceCount=0;
    opt.label="Weapon-lowering range (m)";
    opt.tooltip="How far ahead idle troopers check for friendlies before lowering their weapons. The firing safety check uses its own range.";
    opt.value=&ui_scan_range;opt.min=1.0f;opt.max=30.0f;opt.format="%.1f m";opt.onChange=scan_range_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    if(api->Subscribe(DK2ML_EVENT_MAP_LOADED,map_loaded,NULL)!=DK2ML_OK)goto options_fail;
    register_shared_settings();
    return 0;
options_fail:
    restore_radius_instruction();
    api->Log("FFP: failed to register ModLoader options");return 6;
}
/* The ModLoader generally owns plugin lifetime until game exit. This restores
 * the one inline patch if DLL unload occurs independently. */
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID reserved) {
    (void)instance;(void)reserved;
    if(reason==DLL_PROCESS_DETACH)restore_radius_instruction();
    return TRUE;
}
