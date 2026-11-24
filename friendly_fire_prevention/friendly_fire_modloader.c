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
static unsigned char **world_slot;
static bool read_at(const void *,void *,SIZE_T);
static float f32(const void *,size_t);
static int wall_filter(void *entity,uint32_t flags,void *userdata) {
    (void)userdata;
    // Require both solid and vision-blocking; ignore people entirely.
    if((flags&0x0a)!=0x0a)return 0;
    return native_filter_humans(entity,flags,NULL)==2?2:0;
}
static bool wall_breaks_buddy_los(unsigned char *shooter,const unsigned char *buddy) {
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
// Author: Rake5000. Delay uses simulation time, shared by idle/engagement checks.
static bool module_enabled=true;
static void reset_runtime_holds(void);
static uint32_t safe_zone_delay_ms=500;
static float safe_zone_radius=1.0f,*native_close_radius;
/* Live tunables: only extra lane margin and idle obstruction behavior. */
static float additional_lane_clearance=0.40f;
static float idle_obstruction_scan_range=10.0f;
static uint32_t idle_release_delay_ms=150;
static float valid_lane_clearance(float v) {if(!isfinite(v))return 0.40f;if(v<0.0f)return 0.0f;if(v>1.0f)return 1.0f;return v;}
static float valid_scan_range(float v) {if(!isfinite(v))return 10.0f;if(v<1.0f)return 1.0f;if(v>30.0f)return 30.0f;return v;}

static wchar_t settings_file[1024];
static float valid_safe_radius(float value) {if(!isfinite(value))return 1.0f;if(value<0.25f)return 0.25f;if(value>3.0f)return 3.0f;return value;}
typedef struct {void *shooter,*buddy;int shooter_id,buddy_id;uint32_t entered,last;bool inside;} ClosePair;
static ClosePair close_pairs[1024];
static void load_safe_zone_delay(const wchar_t *path) {
    wchar_t text[32],*end=NULL;
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"SafeZoneDelayMs",L"500",text,32,path);
    long value=wcstol(text,&end,10);
    if(end==text||*end)value=500;
    if(value<0)value=0;if(value>10000)value=10000;
    safe_zone_delay_ms=(uint32_t)value;
    module_enabled=GetPrivateProfileIntW(L"FriendlyFiringLanes",L"Enabled",1,path)!=0;
    if(wcslen(path)<1024)wcscpy(settings_file,path);
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"SafeZoneRadiusMeters",L"1.0",text,32,path);
    wchar_t *radius_end;float radius=(float)wcstod(text,&radius_end);
    safe_zone_radius=valid_safe_radius(radius_end==text||*radius_end?1.0f:radius);
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"AdditionalLaneClearanceMeters",L"0.400",text,32,path);
    wchar_t *end_clearance;float clearance=(float)wcstod(text,&end_clearance);
    additional_lane_clearance=valid_lane_clearance(end_clearance==text||*end_clearance?0.4f:clearance);
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"IdleObstructionScanRangeMeters",L"10.000",text,32,path);
    wchar_t *end_scan;float scan=(float)wcstod(text,&end_scan);
    idle_obstruction_scan_range=valid_scan_range(end_scan==text||*end_scan?10.0f:scan);
    GetPrivateProfileStringW(L"FriendlyFiringLanes",L"IdleReleaseDelayMs",L"150",text,32,path);
    wchar_t *end_release=NULL;long release=wcstol(text,&end_release,10);
    if(end_release==text||*end_release)release=150;
    if(release<0)release=0;if(release>1000)release=1000;
    idle_release_delay_ms=(uint32_t)release;
}
static bool close_zone_ready(void *shooter,int shooter_id,void *buddy,int buddy_id,uint32_t now,bool inside) {
    if(safe_zone_delay_ms==0)return inside;
    size_t start=(((uintptr_t)shooter>>4)^((uintptr_t)buddy>>4)^(unsigned)buddy_id)%1024;
    ClosePair *pair=NULL;
    for(unsigned i=0;i<1024;i++) {
        ClosePair *p=&close_pairs[(start+i)%1024];
        if(!p->shooter||(p->shooter==shooter&&p->buddy==buddy&&p->shooter_id==shooter_id&&p->buddy_id==buddy_id)){pair=p;break;}
    }
    if(!pair)pair=&close_pairs[start];
    if(pair->shooter!=shooter||pair->buddy!=buddy||pair->shooter_id!=shooter_id||pair->buddy_id!=buddy_id)
        *pair=(ClosePair){.shooter=shooter,.buddy=buddy,.shooter_id=shooter_id,.buddy_id=buddy_id};
    if(!inside){pair->inside=false;pair->last=now;return false;}
    // Only a real exit or a simulation-clock reset restarts entry timing.
    if(!pair->inside||now<pair->last){pair->entered=now;pair->inside=true;}
    pair->last=now;
    return (uint32_t)(now-pair->entered)>=safe_zone_delay_ms;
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
        memset(close_pairs,0,sizeof(close_pairs));
    }
    return true;
}
__declspec(dllexport) float Rake5000FFP_GetSafeZoneDelay(void) {return (float)safe_zone_delay_ms/1000.0f;}
__declspec(dllexport) bool Rake5000FFP_SetSafeZoneDelay(float seconds) {
    if(!isfinite(seconds)||!settings_file[0])return false;
    if(seconds<0)seconds=0;if(seconds>10)seconds=10;
    uint32_t milliseconds=(uint32_t)floorf(seconds*1000.0f+0.5f);
    wchar_t text[32];write_unsigned_decimal(text,(unsigned)milliseconds);
    if(!WritePrivateProfileStringW(L"FriendlyFiringLanes",L"SafeZoneDelayMs",text,settings_file))return false;
    if(milliseconds!=safe_zone_delay_ms){safe_zone_delay_ms=milliseconds;memset(close_pairs,0,sizeof(close_pairs));}
    return true;
}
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
__declspec(dllexport) float Rake5000FFP_GetIdleReleaseDelay(void) {return (float)idle_release_delay_ms/1000.0f;}
__declspec(dllexport) bool Rake5000FFP_SetIdleReleaseDelay(float seconds) {
    if(!isfinite(seconds)||!settings_file[0])return false;
    if(seconds<0)seconds=0;if(seconds>1.0f)seconds=1.0f;
    uint32_t milliseconds=(uint32_t)floorf(seconds*1000.0f+0.5f);
    wchar_t text[32];write_unsigned_decimal(text,milliseconds);
    if(!WritePrivateProfileStringW(L"FriendlyFiringLanes",L"IdleReleaseDelayMs",text,settings_file))return false;
    idle_release_delay_ms=milliseconds;
    return true;
}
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
static LONG reported_block;
static bool read_at(const void *p,void *v,SIZE_T n) {
    SIZE_T got=0;return ReadProcessMemory(GetCurrentProcess(),p,v,n,&got)&&got==n;
}
static int i32(const void *p,size_t o) {int v;memcpy(&v,(const char *)p+o,4);return v;}
static float f32(const void *p,size_t o) {float v;memcpy(&v,(const char *)p+o,4);return v;}
static void *ptr(const void *p,size_t o) {void *v;memcpy(&v,(const char *)p+o,8);return v;}
static void putptr(void *p,size_t o,void *v) {memcpy((char *)p+o,&v,8);}
static void putint(void *p,size_t o,int v) {memcpy((char *)p+o,&v,4);}

// Independent of firearm state/target/idle branches. Called by the player AI update.
static void observe_close_proximity(unsigned char *human) {
    if(!module_enabled||!human||safe_zone_delay_ms==0||i32(human,0x138)!=0)return;
    unsigned char *server=NULL,*node=NULL,*sentinel=NULL;
    if(!read_at(server_slot,&server,8)||!server||!read_at(human_head_slot,&node,8)||!read_at(human_sentinel_slot,&sentinel,8))return;
    uint32_t now=(uint32_t)i32(server,8);int own_id=i32(human,0x10);
    for(unsigned count=0;node&&node!=sentinel&&count<65536;count++) {
        unsigned char *other=NULL,row[0x200];
        if(!read_at(node+0x18,&other,8)||!other||!read_at(other,row,sizeof(row)))break;
        node=ptr(row,0x120);if(other==human||i32(row,0x138)!=0)continue;
        int id=i32(row,0x10);unsigned char *indexed=NULL;
        if(id<0||id>1000000||!read_at(server+0x2e8+(size_t)id*8,&indexed,8)||indexed!=other)continue;
        float dx=f32(row,0x6c)-f32(human,0x6c),dy=f32(row,0x70)-f32(human,0x70),dz=f32(row,0x74)-f32(human,0x74);
        bool inside=f32(row,0x28)>0&&dx*dx+dy*dy+dz*dz<safe_zone_radius*safe_zone_radius;
        (void)close_zone_ready(human,own_id,other,id,now,inside);
    }
}
// The existing native lane helper only reads these proxy fields. Give it one
// eligible entity at a time, without modifying the real shooter's view list.
// Enumerate the native human roster: m_entitiesInView excludes friendlies.
// Surrender and arrest can set the same movement flag as ordinary crouching.
static bool skip_crouched_hvt(const unsigned char *hvt,int movement_flags) {
    if(!(movement_flags&0x20)) return false;
    unsigned char captive_state[2];
    if(!read_at(hvt+0x151e,captive_state,sizeof captive_state)) return true;
    return !captive_state[0] && !captive_state[1];
}
typedef enum { LANE_SHOT, LANE_IDLE, LANE_HVT_READY } LaneMode;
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
    void *first_blocker=NULL;uint32_t now=(uint32_t)i32(server,8);
    for (int j=0;node && node!=sentinel && j<65536;j++) {
        unsigned char *other=NULL;unsigned char row[0x200];
        if (!read_at(node+0x18,&other,8)||!other||!read_at(other,row,sizeof(row))) break;
        node=ptr(row,0x120);
        if (other==human||other==aim) continue;
        one=i32(row,0x10);
        unsigned char *indexed=NULL;
        if (one<0||one>1000000||!read_at(server+0x2e8+(size_t)one*8,&indexed,8)||indexed!=other) continue;
        // HVTs use body-only blocking, retaining civilian crouching exceptions.
        int category=i32(row,0x138);bool hvt=false;
        if (category==1) {
            unsigned char vip=0;unsigned char *definition=ptr(row,0x20);
            hvt=definition && read_at(definition+0x37d,&vip,1) && vip!=0;
        }
        if ((!hvt && (category!=0 || mode==LANE_HVT_READY)) || !(f32(row,0x28)>0)) continue;
        if (hvt && skip_crouched_hvt(other,i32(row,0x1fc))) continue;
        putint(proxy,0x138,category);
        float dx=f32(row,0x6c)-f32(human,0x6c);
        float dy=f32(row,0x70)-f32(human,0x70);
        float dz=f32(row,0x74)-f32(human,0x74);
        float distance_squared=dx*dx+dy*dy+dz*dz;
        if(hvt) {if(distance_squared<0.7f*0.7f)continue;}
        else if(close_zone_ready(human,i32(human,0x10),other,one,now,distance_squared<safe_zone_radius*safe_zone_radius))continue;
        // Continue observing every pair even after finding the first blocker.
        if(first_blocker)continue;
        if (mode==LANE_IDLE && distance_squared>idle_obstruction_scan_range*idle_obstruction_scan_range) continue;
        // A separating opaque solid disables our added teammate FFP entirely.
        // Geometric LOS is independent of facing and applies to idle checks too.
        // HVTs retain their separate body-only handling.
        if (!hvt && wall_breaks_buddy_los(human,row)) continue;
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
    uint32_t last_scan,clear_since;
    bool active,blocked;
} IdleHold;
static IdleHold idle_holds[256];
static void reset_runtime_holds(void) {memset(close_pairs,0,sizeof(close_pairs));memset(idle_holds,0,sizeof(idle_holds));}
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
    if(!hold->active)return false;
    if(hold->blocked) {
        // A missed idle update must not leave the weapon lowered indefinitely.
        return (uint32_t)(now-hold->last_scan)<=idle_release_delay_ms+50u;
    }
    return (uint32_t)(now-hold->clear_since)<idle_release_delay_ms;
}
static void update_idle_hold(IdleHold *hold,bool blocked,uint32_t now) {
    if(blocked) {
        hold->active=true;
    } else if(hold->blocked) {
        hold->clear_since=now;
    }
    hold->blocked=blocked;
    hold->last_scan=now;
    hold->active=idle_hold_in_effect(hold,now);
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
static void idle_safety(unsigned char *human,unsigned char *brain,uint32_t now) {
    if(!module_enabled)return;
    if (!human || i32(human,0x138)!=0 || !(f32(human,0x28)>0) || ptr(brain,0x58)) return;
    unsigned char *weapon=ptr(human,0x1398);
    if (!weapon || i32(ptr(weapon,0x20),0x20)!=0) return;
    int state=i32(weapon,0x2c);
    if (state!=3&&state!=4&&state!=5&&state!=6&&state!=11) return;
    float x=f32(human,0x240),z=f32(human,0x248),length=sqrtf(x*x+z*z);
    if (!(length>0.0001f)) return;
    unsigned char aim[0x80]={0},shot[0xd8]={0};
    float ax=f32(human,0x6c)+idle_obstruction_scan_range*x/length,az=f32(human,0x74)+idle_obstruction_scan_range*z/length;
    memcpy(aim+0x6c,&ax,4);memcpy(aim+0x74,&az,4);putptr(shot,0,aim);
    int id=i32(human,0x10);IdleHold *hold=&idle_holds[(unsigned)id%256];
    if(hold->human!=human||hold->id!=id||hold->weapon!=weapon)
        *hold=(IdleHold){.human=human,.weapon=weapon,.id=id};
    update_idle_hold(hold,find_blocker_mode(human,shot,LANE_IDLE)!=NULL,now);
    if(hold->active&&state!=6&&state!=3)native_guard(weapon,true);
}
static void ffp_before_shoot(void *h,void *s) {
    if(!module_enabled)return;
    unsigned char *human=h,*shot=s,*weapon=ptr(human,0x1398);
    // Affect ordinary firearms only, preserving reloading and manual fire.
    if (weapon && i32(ptr(weapon,0x20),0x20)==0) {
        int state=i32(weapon,0x2c);
        if (state==3||state==4||state==5||state==6||state==11) {
            void *blocker=find_blocker(human,shot);
            if (blocker) {
                // 6 is the same obstructed-human state used by native NPC lanes.
                putint(shot,0x28,6);putptr(shot,0x30,blocker);
                if (state!=6 && (state!=3 || i32(blocker,0x138)!=1)) native_guard(weapon,true);
                if (api && __atomic_exchange_n(&reported_block, 1, __ATOMIC_SEQ_CST)==0)
                    api->Log("FFP: first friendly obstruction detected; native blocked-fire handling applied");
            }
        }
    }
}



/* ModLoader port of FFP v0.26. Original gameplay behavior is unchanged at defaults.
 * Do NOT install the old ReShade FFP add-on or settings provider together with this DLL.
 */
DK2ML_PLUGIN_MANIFEST(3,"Friendly Fire Prevention","0.27.8","Rake5000","",112);
#define FFP_BUILD 112u
#define RVA_SHOOT 0x272be0u
#define RVA_IDLE  0x2825c0u
#define RVA_READY 0x2bd3b0u
#define RVA_THINK 0x2831e0u
#define RVA_BULLET_FILTER 0x2bd5b0u
#define RVA_RADIUS 0x271462u
static unsigned char *game_image;
static unsigned char *radius_site;
static unsigned char original_radius[8];
static unsigned char installed_radius[8];
static bool radius_installed;
static bool ui_enabled;
static float ui_radius,ui_delay,ui_lane_clearance,ui_scan_range,ui_release_delay;

/* On game build 112 only, redirect a single RIP-relative movss operand to
 * a private RW float. This is not a function-entry detour and has no ModLoader
 * safe-hook equivalent. The original instruction is checked before patching. */
static bool install_radius_instruction(void) {
    static const unsigned char radius_expected[8]={0xf3,0x0f,0x10,0x05,0x2e,0x96,0x55,0x00};
    radius_site=game_image+RVA_RADIUS;
    if(!read_at(radius_site,original_radius,sizeof original_radius) ||
       memcmp(original_radius,radius_expected,sizeof radius_expected))return false;
    float close_value=0.0f;
    if(!read_at(game_image+0x7530a4,&close_value,sizeof close_value)||close_value!=1.0f)return false;
    native_close_radius=allocate_radius_near(radius_site+8);
    if(!native_close_radius)return false;
    *native_close_radius=module_enabled?safe_zone_radius:0.7f;
    memcpy(installed_radius,original_radius,8);
    int64_t d=(int64_t)(uintptr_t)native_close_radius-(int64_t)(uintptr_t)(radius_site+8);
    if(d<INT32_MIN||d>INT32_MAX){VirtualFree(native_close_radius,0,MEM_RELEASE);native_close_radius=NULL;return false;}
    int32_t delta=(int32_t)d;
    memcpy(installed_radius+4,&delta,4);
    DWORD old,ignored;
    if(!VirtualProtect(radius_site,8,PAGE_EXECUTE_READWRITE,&old))goto fail;
    memcpy(radius_site,installed_radius,8);
    VirtualProtect(radius_site,8,old,&ignored);
    FlushInstructionCache(GetCurrentProcess(),radius_site,8);
    radius_installed=true;
    return true;
fail:
    VirtualFree(native_close_radius,0,MEM_RELEASE);native_close_radius=NULL;
    return false;
}
static void restore_radius_instruction(void) {
    if(!radius_installed)return;
    DWORD old,ignored;
    if(!memcmp(radius_site,installed_radius,8) &&
       VirtualProtect(radius_site,8,PAGE_EXECUTE_READWRITE,&old)) {
        memcpy(radius_site,original_radius,8);
        VirtualProtect(radius_site,8,old,&ignored);
        FlushInstructionCache(GetCurrentProcess(),radius_site,8);
    }
    radius_installed=false;
    /* Leave the data page allocated while game threads could still reference it. */
}

static bool is_hvt_template(const unsigned char *definition) {
    unsigned char hvt=0;
    return definition && read_at(definition+0x37d,&hvt,1) && hvt!=0;
}
static int bullet_filter_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    /* R8 is the shooting faction in the native bullet raycast callback. */
    if(!module_enabled || (uint32_t)r->r8!=0 || !r->rcx)return DK2ML_CALL_ORIGINAL;
    const unsigned char *hit=(const void *)(uintptr_t)r->rcx;
    const unsigned char *vtable=ptr(hit,0);
    if(vtable && ptr(vtable,8)==game_image+0x292bd0 &&
       i32(hit,0x138)==1 && is_hvt_template(ptr(hit,0x20))) {
        r->rax=0; /* Ignore this hit and continue the raycast. */
        return DK2ML_SKIP_ORIGINAL;
    }
    return DK2ML_CALL_ORIGINAL;
}
// ReadyAim only receives the firearm. Recover its shooter and target from
// the enclosing AI call, with the exact shot taking precedence when available.
static _Thread_local unsigned char *ready_brain,*ready_shooter,*ready_shot;
static bool hvt_blocks_ready(void *weapon) {
    if(!module_enabled || !weapon)return false;
    unsigned char *human=ready_shot?ready_shooter:ready_brain?ptr(ready_brain,8):NULL;
    if(!human || ptr(human,0x1398)!=weapon || i32(human,0x138)!=0)return false;
    int state=i32(weapon,0x2c);
    if(state!=3&&state!=4&&state!=5&&state!=6&&state!=11)return false;
    if(ready_shot)return find_blocker_mode(human,ready_shot,LANE_HVT_READY)!=NULL;

    unsigned char *target=ptr(ready_brain,0x58);
    unsigned char *server=NULL,*indexed=NULL;
    int id=0;
    float health=0;
    if(!target || !read_at(server_slot,&server,8)||!server ||
       !read_at(target+0x10,&id,4)||id<=0||id>=12000 ||
       !read_at(server+0x2e8+(size_t)id*8,&indexed,8)||indexed!=target ||
       !read_at(target+0x28,&health,4)||!(health>0))return false;
    unsigned char shot[0xd8]={0};
    putptr(shot,0,target);
    return find_blocker_mode(human,shot,LANE_HVT_READY)!=NULL;
}
static int shoot_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    r->scratch[0]=(uintptr_t)ready_shooter;
    r->scratch[1]=(uintptr_t)ready_shot;
    ready_shooter=(void *)(uintptr_t)r->rcx;
    ready_shot=(void *)(uintptr_t)r->rdx;
    if(ready_shooter && ready_shot)ffp_before_shoot(ready_shooter,ready_shot);
    return DK2ML_CALL_ORIGINAL;
}
static void shoot_post(DK2ML_Regs *r,void *u) {
    (void)u;
    ready_shooter=(void *)(uintptr_t)r->scratch[0];
    ready_shot=(void *)(uintptr_t)r->scratch[1];
}
static int ready_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    void *weapon=(void *)(uintptr_t)r->rcx;
    if(ready_should_be_suppressed(weapon)||hvt_blocks_ready(weapon))return DK2ML_SKIP_ORIGINAL;
    return DK2ML_CALL_ORIGINAL;
}
static int think_pre(DK2ML_Regs *r,void *u) {
    (void)u;
    r->scratch[0]=(uintptr_t)ready_brain;
    ready_brain=(void *)(uintptr_t)r->rcx;
    if(ready_brain)observe_close_proximity(ptr(ready_brain,8));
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
}
static void delay_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetSafeZoneDelay(ui_delay))api->Log("FFP: failed to save SafeZoneDelayMs");
    ui_delay=Rake5000FFP_GetSafeZoneDelay();
}

static void clearance_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetAdditionalLaneClearance(ui_lane_clearance))api->Log("FFP: failed to save AdditionalLaneClearanceMeters");
    ui_lane_clearance=Rake5000FFP_GetAdditionalLaneClearance();
}
static void scan_range_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetIdleObstructionScanRange(ui_scan_range))api->Log("FFP: failed to save IdleObstructionScanRangeMeters");
    ui_scan_range=Rake5000FFP_GetIdleObstructionScanRange();
}
static void release_delay_changed(const DK2ML_Option *o,void *u) {
    (void)o;(void)u;
    if(!Rake5000FFP_SetIdleReleaseDelay(ui_release_delay))api->Log("FFP: failed to save IdleReleaseDelayMs");
    ui_release_delay=Rake5000FFP_GetIdleReleaseDelay();
}
static bool (*imgui_checkbox)(const char*,bool*);
static void (*imgui_text)(const char*,...);
static bool (*imgui_slider)(const char*,int,void*,const void*,const void*,const char*,int);
static int imgui_float_type;
static void draw_shared_settings(void) {
    if(!imgui_checkbox||!imgui_slider||!imgui_text)return;
    r5k_settings_heading(api,imgui_text,"Friendly Fire Prevention",false);
    ui_enabled=module_enabled;
    if(imgui_checkbox("Enabled##ffp",&ui_enabled))ui_changed(NULL,NULL);
    ui_radius=safe_zone_radius;
    const float low=0.25f,high=3.0f,zero=0.0f,ten=10.0f;
    if(imgui_slider("Safe-to-shoot radius##ffp",imgui_float_type,&ui_radius,&low,&high,"%.2f m",0))
        radius_changed(NULL,NULL);
    ui_delay=(float)safe_zone_delay_ms/1000.0f;
    if(imgui_slider("Safe-zone activation delay##ffp",imgui_float_type,&ui_delay,&zero,&ten,"%.2f s",0))
        delay_changed(NULL,NULL);
    const float margin_low=0.0f,margin_high=1.0f;
    ui_lane_clearance=additional_lane_clearance;
    if(imgui_slider("Additional firing-lane clearance##ffp",imgui_float_type,&ui_lane_clearance,&margin_low,&margin_high,"%.2f m",0))
        clearance_changed(NULL,NULL);
    const float scan_low=1.0f,scan_high=30.0f;
    ui_scan_range=idle_obstruction_scan_range;
    if(imgui_slider("Idle obstruction scan range##ffp",imgui_float_type,&ui_scan_range,&scan_low,&scan_high,"%.1f m",0))
        scan_range_changed(NULL,NULL);
    const float release_low=0.0f,release_high=1.0f;
    ui_release_delay=(float)idle_release_delay_ms/1000.0f;
    if(imgui_slider("Weapon-lowering release delay##ffp",imgui_float_type,&ui_release_delay,&release_low,&release_high,"%.2f s",0))
        release_delay_changed(NULL,NULL);
    imgui_text("Changes apply immediately. Disabled restores native behavior.");
}
static void reset_module_settings(void){
 ui_enabled=true;ui_radius=1.0f;ui_delay=0.50f;ui_lane_clearance=0.40f;
 ui_scan_range=10.0f;ui_release_delay=0.15f;
 ui_changed(NULL,NULL);radius_changed(NULL,NULL);delay_changed(NULL,NULL);
 clearance_changed(NULL,NULL);scan_range_changed(NULL,NULL);release_delay_changed(NULL,NULL);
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
    if(api->PublishInterface("Rake5000.Settings.FriendlyFiringLanes",1,&settings_provider)!=DK2ML_OK)
        api->Log("FFP: shared-menu provider could not register (old settings DLL still installed?)");
}

static bool check_game_build(void) {
    /* Validate readable x64 image structure, not an exact release fingerprint.
     * The helpers and patch bytes actually used are checked below. */
    unsigned char *im=(unsigned char *)GetModuleHandleW(NULL);
    IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
    if(!im||!read_at(im,&dos,sizeof dos)||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<=0||
       !read_at(im+dos.e_lfanew,&nt,sizeof nt)||nt.Signature!=IMAGE_NT_SIGNATURE||
       nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)return false;
    /* Our helpers use image-relative addresses. Establish the image against
     * the loader before inspecting them; a separate validator is not the game. */
    if(api->ResolveSymbol("GameClient::UpdateCamera")!=(void *)(im+0x187f70))return false;
    game_image=im;
    return true;
}
static bool resolve_game_helpers(void) {
    static const unsigned char lane_head[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08};
    static const unsigned char guard_head[]={0x45,0x33,0xdb,0xc7,0x41,0x2c,0x06,0,0,0};
    static const unsigned char ray_head[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x10};
    static const unsigned char filter_head[]={0x40,0x53,0x48,0x83,0xec,0x20};
    static const unsigned char idle_head[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x48,0x83,0xec,0x40,0x48,0x8b,0x05,0x67,0x02,0xd7,0x00};
    static const unsigned char ready_head[]={0x4c,0x8b,0xc1,0x8b,0x49,0x2c,0x83,0xf9,0x05,0x0f,0x84,0xf8,0,0,0};
    static const unsigned char think_head[]={0x40,0x55,0x53,0x48,0x8d,0x6c,0x24,0xf8,0x48,0x81,0xec,0x08,0x01,0,0};
    if(memcmp(game_image+0x26fe90,lane_head,sizeof lane_head) ||
       memcmp(game_image+0x2bd4c0,guard_head,sizeof guard_head) ||
       memcmp(game_image+0x1e8db0,ray_head,sizeof ray_head) ||
       memcmp(game_image+0x20a5a0,filter_head,sizeof filter_head) ||
       memcmp(game_image+RVA_IDLE,idle_head,sizeof idle_head) ||
       memcmp(game_image+RVA_READY,ready_head,sizeof ready_head) ||
       memcmp(game_image+RVA_THINK,think_head,sizeof think_head))return false;
    static const unsigned char bullet_head[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57};
    if(api->ResolveSymbol("FilterOutBulletCollisions")!=game_image+RVA_BULLET_FILTER ||
       memcmp(game_image+RVA_BULLET_FILTER,bullet_head,sizeof bullet_head))return false;
    void *shoot=api->ResolveSymbol("AI::Human_TryShootingFirearm");
    if((uintptr_t)shoot!=(uintptr_t)(game_image+RVA_SHOOT))return false;
    native_lane=(lane_fn)(game_image+0x26fe90);
    native_guard=(guard_fn)(game_image+0x2bd4c0);
    native_raycast=(bool (*)(void *,WallQuery *,WallResult *))(game_image+0x1e8db0);
    native_filter_humans=(filter_fn)(game_image+0x20a5a0);
    server_slot=(unsigned char **)(game_image+0xff2838);
    world_slot=(unsigned char **)(game_image+0xff1ef8);
    human_head_slot=(unsigned char **)(game_image+0x7cc5c8);
    human_sentinel_slot=(unsigned char **)(game_image+0x7cc5c0);
    return true;
}
static bool load_configuration(void) {
    /* Keep using the existing game-root INI; migration is unnecessary. */
    const wchar_t *dir=api->GetGameDir();
    if(!dir)return false;
    static const wchar_t filename[]=L"DK2FriendlyFiringLanes.ini";
    size_t count=wcslen(dir);
    if(count+wcslen(filename)+1>=1024)return false;
    wcscpy(settings_file,dir);
    wcscat(settings_file,filename);
    load_safe_zone_delay(settings_file);
    return true;
}
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;
    api=loader;
    if(!api||api->apiVersion<3)return 1;
    if(!check_game_build()||!resolve_game_helpers()){
        api->Log("FFP: game build/helper check failed; refusing to patch");return 2;
    }
    if(!load_configuration()){
        api->Log("FFP: could not resolve original settings file");return 3;
    }
    ui_enabled=module_enabled;
    ui_radius=safe_zone_radius;
    ui_delay=(float)safe_zone_delay_ms/1000.0f;
    ui_lane_clearance=additional_lane_clearance;
    ui_scan_range=idle_obstruction_scan_range;
    ui_release_delay=(float)idle_release_delay_ms/1000.0f;
    if(!install_radius_instruction()){
        api->Log("FFP: native radius operand changed; refusing to patch");return 4;
    }
    /* The shared shoot hook MUST NOT check the original 15-byte prologue:
       Moving Suppression may already be installed by ModLoader here. */
    if(!hook_at(RVA_SHOOT,shoot_pre,shoot_post) ||
       !hook_at(RVA_IDLE,idle_pre,idle_post) ||
       !hook_at(RVA_READY,ready_pre,NULL) ||
       !hook_at(RVA_THINK,think_pre,think_post) ||
       !hook_at(RVA_BULLET_FILTER,bullet_filter_pre,NULL)){
        restore_radius_instruction();
        api->Log("FFP: failed to install one or more safe hooks");return 5;
    }
    DK2ML_Option opt={0};
    opt.structSize=sizeof opt; opt.type=DK2ML_OPTION_HEADER; opt.label="Friendly Fire Prevention";
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.type=DK2ML_OPTION_BOOL;opt.label="Enabled";opt.tooltip="Enable FFP protection; disabling this option restores vanilla radius and bypasses FFP logic.";
    opt.value=&ui_enabled;opt.onChange=ui_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.type=DK2ML_OPTION_FLOAT;opt.label="Safe-to-shoot radius (m)";
    opt.tooltip="Native close-range exemption after activation delay. Original FFP INI is retained.";
    opt.value=&ui_radius;opt.min=0.25f;opt.max=3.0f;opt.format="%.2f m";opt.onChange=radius_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.label="Safe-zone activation delay (s)";opt.tooltip="Continuous simulation-time proximity required for exemption; 0 means immediate.";
    opt.value=&ui_delay;opt.min=0.0f;opt.max=10.0f;opt.format="%.2f s";opt.onChange=delay_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.label="Additional firing-lane clearance (m)";
    opt.tooltip="Additional teammate clearance during ordinary fire; 0 keeps body-only obstruction.";
    opt.value=&ui_lane_clearance;opt.min=0.0f;opt.max=1.0f;opt.format="%.2f m";opt.onChange=clearance_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.label="Idle obstruction scan range (m)";
    opt.tooltip="How far ahead idle troopers check for teammate obstructions before lowering their weapons.";
    opt.value=&ui_scan_range;opt.min=1.0f;opt.max=30.0f;opt.format="%.1f m";opt.onChange=scan_range_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    opt.label="Weapon-lowering release delay (s)";
    opt.tooltip="How long to keep weapons lowered after the idle firing lane becomes clear.";
    opt.value=&ui_release_delay;opt.min=0.0f;opt.max=1.0f;opt.format="%.2f s";opt.onChange=release_delay_changed;
    if(api->AddOption(&opt)!=DK2ML_OK)goto options_fail;
    if(api->Subscribe(DK2ML_EVENT_MAP_LOADED,map_loaded,NULL)!=DK2ML_OK)goto options_fail;
    register_shared_settings();
    api->Log("FFP 0.27.8: trooper bullets skip HVTs; five safe hooks and native radius patch installed, enabled=%u, radius=%.2f m, delay=%.2f s",module_enabled,safe_zone_radius,ui_delay);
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
