/* Host-only smoke tests. Not a replacement for the original 115 gameplay tests or live DK2. */
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <wchar.h>
#include <string.h>
#define GetCurrentProcess test_GetCurrentProcess
#define ReadProcessMemory test_ReadProcessMemory
#define VirtualQuery test_VirtualQuery
#define VirtualAlloc test_VirtualAlloc
#define VirtualFree test_VirtualFree
#define VirtualProtect test_VirtualProtect
#define FlushInstructionCache test_FlushInstructionCache
#define GetPrivateProfileStringW test_GetPrivateProfileStringW
#define GetPrivateProfileIntW test_GetPrivateProfileIntW
#define WritePrivateProfileStringW test_WritePrivateProfileStringW
#define GetFileAttributesW test_GetFileAttributesW
#define GetLastError test_GetLastError
#define MoveFileExW test_MoveFileExW
#define PORT_HOST_SYNTAX 1
#include "../friendly_fire_modloader.c"
HANDLE GetCurrentProcess(void) {return (HANDLE)1;}
static unsigned char *fixture_image;
static bool fixture_wrong_anchor;
static const void *unreadable_address;
static void *fixture_resolve(const char *name){
 (void)name;return fixture_image+0x187f70+(fixture_wrong_anchor?1:0);
}
BOOL ReadProcessMemory(HANDLE p,const void *src,void *dst,SIZE_T n,SIZE_T *got) {
 (void)p;if(!src||!dst||src==unreadable_address)return 0;memcpy(dst,src,n);if(got)*got=n;return 1;
}
SIZE_T VirtualQuery(const void *p,MEMORY_BASIC_INFORMATION *out,SIZE_T n) {
 if(p!=fixture_resolve("GameClient::UpdateCamera")||n<sizeof *out)return 0;
 memset(out,0,sizeof *out);
 out->AllocationBase=fixture_image;
 return sizeof *out;
}
void *VirtualAlloc(void *p,SIZE_T n,DWORD a,DWORD prot) {(void)p;(void)n;(void)a;(void)prot;return NULL;}
BOOL VirtualFree(void *p,SIZE_T n,DWORD mode) {(void)p;(void)n;(void)mode;return 1;}
BOOL VirtualProtect(void *p,SIZE_T n,DWORD prot,DWORD *old) {(void)p;(void)n;(void)prot;if(old)*old=0;return 0;}
BOOL FlushInstructionCache(HANDLE p,const void *a,SIZE_T n) {(void)p;(void)a;(void)n;return 1;}
static const wchar_t *old_radius,*old_clearance;
DWORD GetPrivateProfileStringW(const wchar_t *sec,const wchar_t *key,const wchar_t *def,wchar_t *dst,DWORD max,const wchar_t *path) {
 (void)sec;(void)path;if(!max)return 0;
 if(old_radius&&!wcscmp(key,L"SafeZoneRadiusMeters"))def=old_radius;
 if(old_clearance&&!wcscmp(key,L"AdditionalLaneClearanceMeters"))def=old_clearance;
 wcsncpy(dst,def,max-1);dst[max-1]=0;return (DWORD)wcslen(dst);
}
uint32_t GetPrivateProfileIntW(const wchar_t *sec,const wchar_t *key,int32_t d,const wchar_t *path) {(void)sec;(void)key;(void)path;return (uint32_t)d;}
static wchar_t saved_key[64],saved_value[64],saved_path[1024];
BOOL WritePrivateProfileStringW(const wchar_t *sec,const wchar_t *key,const wchar_t *value,const wchar_t *path) {
 (void)sec;wcscpy(saved_path,path);wcscpy(saved_key,key);wcscpy(saved_value,value);return 1;
}
static const wchar_t target_ini[]=L"C:\\settings\\Rake5000FriendlyFirePrevention\\DK2FriendlyFiringLanes.ini";
static const wchar_t legacy_ini[]=L"D:\\game\\DK2FriendlyFiringLanes.ini";
static bool target_exists,legacy_exists,move_fails;
static DWORD path_error;
static unsigned move_calls;
static const wchar_t *fixture_config_dir(void){return L"C:\\settings\\Rake5000FriendlyFirePrevention";}
static const wchar_t *fixture_game_dir(void){return L"D:\\game\\";}
static void fixture_log(const char *fmt,...){(void)fmt;}
DWORD GetFileAttributesW(const wchar_t *path){
    bool exists;
    if(!wcscmp(path,target_ini))exists=target_exists;
    else{assert(!wcscmp(path,legacy_ini));exists=legacy_exists;}
    path_error=exists?0:ERROR_FILE_NOT_FOUND;
    return exists?0x80u:INVALID_FILE_ATTRIBUTES;
}
DWORD GetLastError(void){return path_error;}
BOOL MoveFileExW(const wchar_t *from,const wchar_t *to,DWORD flags){
    assert(!wcscmp(from,legacy_ini)&&!wcscmp(to,target_ini));
    assert(flags==MOVEFILE_COPY_ALLOWED&&legacy_exists&&!target_exists);
    move_calls++;
    if(move_fails){path_error=5;return 0;}
    legacy_exists=false;target_exists=true;return 1;
}
static void test_settings_location(void){
    DK2ML_API fixture={.GetConfigDir=fixture_config_dir,.GetGameDir=fixture_game_dir,.Log=fixture_log};
    api=&fixture;
    target_exists=false;legacy_exists=true;move_fails=false;move_calls=0;
    assert(load_configuration()&&move_calls==1&&target_exists&&!legacy_exists);
    assert(!wcscmp(settings_file,target_ini));
    old_radius=L"2.750";load_settings(target_ini);
    assert(safe_zone_radius==1.0f&&!wcscmp(saved_key,L"SafeZoneRadiusMeters")&&!wcscmp(saved_value,L"1.000"));
    old_radius=NULL;old_clearance=L"0.437";load_settings(target_ini);
    assert(additional_lane_clearance==0.45f&&!wcscmp(saved_key,L"AdditionalLaneClearanceMeters")&&!wcscmp(saved_value,L"0.450"));
    old_clearance=NULL;load_settings(target_ini);
    assert(Rake5000FFP_SetAdditionalLaneClearance(0.75f)&&!wcscmp(saved_path,target_ini));
    assert(load_configuration()&&move_calls==1);
    legacy_exists=true;
    assert(load_configuration()&&move_calls==1&&legacy_exists);
    target_exists=legacy_exists=false;
    assert(load_configuration()&&move_calls==1&&!wcscmp(settings_file,target_ini));
    legacy_exists=true;move_fails=true;
    assert(!load_configuration()&&move_calls==2&&legacy_exists&&!target_exists);
    target_exists=legacy_exists=move_fails=false;
    api=NULL;
    puts("FFP settings path: PASS (migration, persistence, no overwrite, fresh install, migration failure).");
}
static void test_reload_lifetime(void) {
 unsigned char server[0x400]={0},human[0x1500]={0},brain[0x80]={0},weapon[0x40]={0};
 unsigned char *server_ptr=server;server_slot=&server_ptr;
 putint(human,0x10,2);float health=100;memcpy(human+0x28,&health,4);
 putptr(server,0x2e8+2*8,human);putptr(human,0x1398,weapon);
 putptr(human,0x14c0,brain);putptr(brain,8,human);putint(weapon,0x2c,3);
 module_enabled=true;reset_runtime_holds();
 IdleHold valid={.human=human,.weapon=weapon,.id=2,.last_scan=1000,.active=true,.blocked=true};
 idle_holds[0]=valid;assert(suppress_idle_ready(weapon,1000));
 /* Removed entity: never inspect the old human pointer. */
 putptr(server,0x2e8+2*8,NULL);idle_holds[0].human=(void *)(uintptr_t)1;
 assert(!suppress_idle_ready(weapon,1000));assert(!idle_holds[0].active);
 putptr(server,0x2e8+2*8,human);idle_holds[0]=valid;
 /* Readable recycled entity, different identity or current weapon. */
 putint(human,0x10,3);assert(!suppress_idle_ready(weapon,1000));putint(human,0x10,2);
 idle_holds[0]=valid;putptr(human,0x1398,NULL);assert(!suppress_idle_ready(weapon,1000));putptr(human,0x1398,weapon);
 /* The reported fault: cached AI target address is no longer readable. */
 idle_holds[0]=valid;unreadable_address=brain+0x58;
 assert(!suppress_idle_ready(weapon,1000));assert(!idle_holds[0].active);unreadable_address=NULL;
 idle_holds[0]=valid;putptr(brain,8,NULL);assert(!suppress_idle_ready(weapon,1000));putptr(brain,8,human);
 idle_holds[0]=valid;putptr(brain,0x58,human);assert(!suppress_idle_ready(weapon,1000));putptr(brain,0x58,NULL);
 idle_holds[0]=valid;assert(!suppress_idle_ready(weapon,999)); /* clock rewind */
 idle_holds[0]=valid;assert(!suppress_idle_ready(weapon,1201)); /* expiry */
 idle_holds[0]=valid;assert(suppress_idle_ready(weapon,1000));
 map_loaded(NULL,NULL);
 assert(!idle_holds[0].active);assert(!suppress_idle_ready(weapon,1000));
 idle_holds[0]=valid;unreadable_address=weapon+0x2c;assert(!suppress_idle_ready(weapon,1000));unreadable_address=NULL;
 server_slot=NULL;assert(!ready_should_be_suppressed(weapon));
 puts("FFP reload lifetime regressions: PASS (current, removed, reused, unreadable AI/weapon, ownership, target, clock, expiry, map reset)");
}
static bool fixture_lane(void *proxy,uint64_t endpoint,float margin,bool extra){
 (void)endpoint;(void)extra;
 assert(margin==0);
 return i32(proxy,0x138)==1;
}
static bool fixture_teammate_lane(void *proxy,uint64_t endpoint,float margin,bool extra){
 (void)endpoint;(void)margin;(void)extra;
 return i32(proxy,0x138)==0;
}
static void test_moving_ready_requests(bool build_b){
 unsigned char server[0x400]={0},human[0x1558]={0},brain[0x80]={0},weapon[0x60]={0},
  teammate[0x1558]={0},target[0x80]={0},definition[0x400]={0},node[0x20]={0},shot[0xd8]={0};
 unsigned char *server_ptr=server,*head=node,*sentinel=NULL;
 server_slot=&server_ptr;human_head_slot=&head;human_sentinel_slot=&sentinel;
 native_lane=fixture_teammate_lane;
 game_113=true;game_114_b=build_b;module_enabled=true;
 reset_runtime_holds();
 putint(human,0x10,2);putint(teammate,0x10,3);
 putptr(server,0x2e8+2*8,human);putptr(server,0x2e8+3*8,teammate);
 putptr(node,0x18,teammate);putptr(human,0x1398,weapon);
 putptr(human,0x14c0,brain);putptr(brain,8,human);putptr(weapon,0x20,definition);
 float health=100,forward=1,nearby=2,far=10;
 memcpy(human+0x28,&health,4);memcpy(teammate+0x28,&health,4);
 memcpy(human+0x240,&forward,4);memcpy(teammate+0x6c,&nearby,4);
 memcpy(target+0x6c,&far,4);putptr(shot,0,target);
 putint(weapon,0x2c,3);
 putint(weapon,0x28,2);
 DK2ML_Regs ready={.rcx=(uintptr_t)(build_b?weapon:human)};
 if(build_b){
  assert(ready_owner_114_b(weapon)==human);
  putint(weapon,0x28,3);assert(!ready_owner_114_b(weapon));putint(weapon,0x28,2);
  putint(human,0x10,4);assert(!ready_owner_114_b(weapon));putint(human,0x10,2);
  putptr(human,0x1398,NULL);assert(!ready_owner_114_b(weapon));putptr(human,0x1398,weapon);
 }
 assert(refresh_idle_hold(human,brain,weapon,1000));
 for(int t=1100;t<=2100;t+=100){
  putint(server,8,t);
  assert(ready_pre(&ready,NULL)==DK2ML_SKIP_ORIGINAL&&i32(weapon,0x2c)==3);
 }
 head=NULL;putint(server,8,2200);
 assert(ready_pre(&ready,NULL)==DK2ML_CALL_ORIGINAL);
 head=node;putint(weapon,0x2c,6);
 DK2ML_Regs shoot={.rcx=(uintptr_t)human,.rdx=(uintptr_t)shot};
 assert(shoot_pre(&shoot,NULL)==DK2ML_CALL_ORIGINAL&&ptr(shot,0x30)==teammate);
 assert(ready_pre(&ready,NULL)==DK2ML_SKIP_ORIGINAL);
 shoot_post(&shoot,NULL);
 assert(ready_pre(&ready,NULL)==DK2ML_CALL_ORIGINAL);
 reset_runtime_holds();
 game_113=game_114_b=false;native_lane=NULL;
 server_slot=NULL;human_head_slot=NULL;human_sentinel_slot=NULL;
 printf("FFP %s moving ready: PASS (stale obstructed scan, zero clear delay, blocked shot, scope restoration).\n",build_b?"114-B":"1.13");
}
static uint32_t version_114_b(void){return 114;}
static void test_radius_114_b(void){
 unsigned char *image=calloc(1,0x7e4aac);assert(image);
 static const unsigned char load[]={0xf3,0x0f,0x10,0x05,0x0e,0x31,0x56,0x00};
 float stock=0.7f;
 memcpy(image+0x7e4aa8,&stock,4);memcpy(image+0x281992,load,sizeof load);
 DK2ML_API fixture={.GetGameVersion=version_114_b};api=&fixture;
 game_image=image;game_113=game_114=game_114_b=true;
 assert(prepare_radius_sites()==1);
 assert(radius_sites[0].address==image+0x281992);
 image[0x281996]^=1;assert(!prepare_radius_sites());image[0x281996]^=1;
 stock=0.9f;memcpy(image+0x7e4aa8,&stock,4);assert(!prepare_radius_sites());
 memset(radius_sites,0,sizeof radius_sites);game_image=NULL;api=NULL;
 game_113=game_114=game_114_b=false;free(image);
 puts("FFP 114-B outlined radius operand: PASS (one runtime site, stock value and displacement guards).");
}
static bool fixture_opaque_wall;
static int fixture_filter(void *entity,uint32_t flags,void *userdata) {
 (void)entity;(void)flags;(void)userdata;
 return 2;
}
static bool fixture_raycast(void *world,WallQuery *query,WallResult *result) {
 assert(world && query->distance>0 && query->flags==0x0a);
 assert(query->filter(world,0x0a,NULL)==2 && query->filter(world,0x08,NULL)==0);
 result->blocking=fixture_opaque_wall;
 return fixture_opaque_wall;
}
static void test_hvt_shot_and_ready(void){
 unsigned char server[0x400]={0},human[0x1558]={0},brain[0x80]={0},
  weapon[0x40]={0},hvt[0x1558]={0},target[0x80]={0},definition[0x400]={0},node[0x20]={0},shot[0xe0]={0};
 unsigned char world[0x18]={0},*world_ptr=world;
 putptr(world,0x10,world);
 world_slot=&world_ptr;native_raycast=fixture_raycast;native_filter_humans=fixture_filter;
 unsigned char *server_ptr=server,*head=node,*sentinel=NULL;
 server_slot=&server_ptr;human_head_slot=&head;human_sentinel_slot=&sentinel;
 native_lane=fixture_lane;
 game_113=game_114=game_114_b=true;
 reset_runtime_holds();
 float health=100, two=2, ten=10;
 memcpy(hvt+0x28,&health,4);memcpy(target+0x28,&health,4);
 memcpy(hvt+0x6c,&two,4);memcpy(target+0x6c,&ten,4);
 putptr(human,0x1398,weapon);putptr(weapon,0x20,definition);
 putptr(brain,8,human);putptr(brain,0x58,target);
 putptr(node,0x18,hvt);putptr(hvt,0x20,definition);definition[0x37d]=1;
 putint(hvt,0x138,1);putint(hvt,0x10,3);putint(target,0x10,4);
 putptr(server,0x2e8+3*8,hvt);putptr(server,0x2e8+4*8,target);
 putptr(shot,0,target);putint(shot,0x28,2);

 DK2ML_Regs think={.rcx=(uintptr_t)brain},ready={.rcx=(uintptr_t)weapon},
  shoot={.rcx=(uintptr_t)human,.rdx=(uintptr_t)shot};
 assert(think_pre(&think,NULL)==DK2ML_CALL_ORIGINAL);
 uint64_t stack[1]={(uintptr_t)game_image+IDLE_CALL_113+5};
 DK2ML_Regs reload={.rcx=(uintptr_t)human,.stack=stack};
 game_114=game_114_b=false;
 assert(idle_reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL&&reload.scratch[0]==(uintptr_t)brain);
 reload.rdx=1;
 assert(idle_reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL&&reload.scratch[0]==0);
 reload.rdx=0;stack[0]++;
 assert(idle_reload_pre(&reload,NULL)==DK2ML_CALL_ORIGINAL&&reload.scratch[0]==0);
 game_114=game_114_b=true;
 assert(!find_blocker_mode(human,shot,LANE_IDLE));
 for(unsigned captive=0;captive<=2;captive++){
  hvt[0x151e]=captive!=0;
  hvt[0x151f]=captive==2;
  putint(hvt,0x1fc,0);
  for(unsigned direct=0;direct<=1;direct++){
   putptr(shot,0,direct?hvt:target);
   putint(weapon,0x2c,3);
   assert(shoot_pre(&shoot,NULL)==DK2ML_CALL_ORIGINAL);
   assert(ready_pre(&ready,NULL)==DK2ML_CALL_ORIGINAL && i32(shot,0x28)==2);
   shoot_post(&shoot,NULL);
   putint(weapon,0x2c,5);shoot.rax=99;
   assert(shoot_pre(&shoot,NULL)==DK2ML_SKIP_ORIGINAL && shoot.rax==0);
   assert(ready_pre(&ready,NULL)==DK2ML_CALL_ORIGINAL && i32(weapon,0x2c)==5);
   blocked_shot_weapon=world;
   assert(shoot_pre(&shoot,NULL)==DK2ML_SKIP_ORIGINAL && blocked_shot_weapon==world);
   blocked_shot_weapon=NULL;
  }
  putint(hvt,0x1fc,0x20);
  putptr(shot,0,target);
  assert(shoot_pre(&shoot,NULL)==DK2ML_CALL_ORIGINAL && i32(shot,0x28)==2);
  assert(ready_pre(&ready,NULL)==DK2ML_CALL_ORIGINAL && i32(weapon,0x2c)==5);
  shoot_post(&shoot,NULL);
  putptr(shot,0,hvt);
  assert(shoot_pre(&shoot,NULL)==DK2ML_SKIP_ORIGINAL && shoot.rax==0);
 }
 putint(hvt,0x1fc,0);
 putptr(shot,0,target);
 fixture_opaque_wall=true;
 assert(shoot_pre(&shoot,NULL)==DK2ML_CALL_ORIGINAL && i32(shot,0x28)==2);
 assert(ready_pre(&ready,NULL)==DK2ML_CALL_ORIGINAL && i32(weapon,0x2c)==5);
 shoot_post(&shoot,NULL);
 fixture_opaque_wall=false;
 shot[0x53]=1; /* A manual target retains native behavior. */
 assert(shoot_pre(&shoot,NULL)==DK2ML_CALL_ORIGINAL);
 shoot_post(&shoot,NULL);
 think_post(&think,NULL);
 game_113=game_114=game_114_b=false;
 world_slot=NULL;native_raycast=NULL;native_filter_humans=NULL;
 server_slot=NULL;human_head_slot=NULL;human_sentinel_slot=NULL;native_lane=NULL;
 puts("HVT shot and readiness: PASS (standing and crouched, surrendered and cuffed, direct and indirect lanes, solid wall, manual).");
}
static void test_hvt_bullet_filter(void) {
 unsigned char image[1]={0},hit[0x1558]={0},definition[0x400]={0},vtable[16]={0};
 game_image=image;
 putptr(vtable,8,(void *)((uintptr_t)game_image+0x292bd0));
 putptr(hit,0,vtable);
 putptr(hit,0x20,definition);
 putint(hit,0x138,1);
 definition[0x37d]=1;
 DK2ML_Regs r={0};r.rcx=(uintptr_t)hit;r.rax=99;
 assert(bullet_filter_pre(&r,NULL)==DK2ML_SKIP_ORIGINAL && r.rax==0);
 hit[0x1520]=1;r.rax=99;
 assert(bullet_filter_pre(&r,NULL)==DK2ML_SKIP_ORIGINAL && r.rax==0);
 r.r8=1;
 assert(bullet_filter_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 r.r8=UINT32_MAX;
 assert(bullet_filter_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 r.r8=0;definition[0x37d]=0;
 assert(bullet_filter_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 definition[0x37d]=1;putint(hit,0x138,0);
 assert(bullet_filter_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 putint(hit,0x138,1);module_enabled=false;
 assert(bullet_filter_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 module_enabled=true;game_image=NULL;
 puts("HVT bullet filter: PASS (controlled, uncontrolled, enemy, unfiltered, ordinary units, disabled).");
}
static unsigned version_115(void){return 115;}
static void test_radius_115(void){
 unsigned char *image=calloc(1,0x892428+4);assert(image);
 static const unsigned char code[]={0xf3,0x0f,0x10,0x05,0x97,0xb0,0x5e,0};
 memcpy(image+0x2a7389,code,sizeof code);
 float stock=.7f;memcpy(image+0x892428,&stock,4);
 DK2ML_API fixture={.GetGameVersion=version_115};api=&fixture;
 game_image=image;game_113=game_115=true;
 assert(prepare_radius_sites()==1&&radius_sites[0].address==image+0x2a7389);
 image[0x2a738d]^=1;assert(!prepare_radius_sites());image[0x2a738d]^=1;
 stock=.9f;memcpy(image+0x892428,&stock,4);assert(!prepare_radius_sites());
 memset(radius_sites,0,sizeof radius_sites);game_image=NULL;api=NULL;
 game_113=game_115=false;free(image);
}
int main(void) {
 test_radius_115();
 test_settings_location();
 test_reload_lifetime();
 test_radius_114_b();
 test_hvt_bullet_filter();
 test_hvt_shot_and_ready();
 test_moving_ready_requests(false);
 test_moving_ready_requests(true);
 /* Changed timestamp/size remain compatible; wrong image/architecture do not. */
 unsigned char image_fixture[4096]={0};fixture_image=image_fixture;
 IMAGE_DOS_HEADER *dos=(void*)image_fixture;dos->e_magic=IMAGE_DOS_SIGNATURE;dos->e_lfanew=128;
 IMAGE_NT_HEADERS64 *nt=(void*)(image_fixture+128);nt->Signature=IMAGE_NT_SIGNATURE;
 nt->FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;
 nt->FileHeader.TimeDateStamp=123;nt->OptionalHeader.SizeOfImage=0x2000000;
 DK2ML_API compatibility_api={0};compatibility_api.ResolveSymbol=fixture_resolve;api=&compatibility_api;
 assert(check_game_build());
 nt->FileHeader.TimeDateStamp=987;nt->OptionalHeader.SizeOfImage=0x3000000;assert(check_game_build());
 fixture_wrong_anchor=true;assert(!check_game_build());fixture_wrong_anchor=false;
 nt->FileHeader.Machine=0;assert(!check_game_build());
 nt->FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;nt->Signature=0;assert(!check_game_build());
 fixture_image=NULL;api=NULL;
 wchar_t buffer[32];
 write_unsigned_decimal(buffer,0);assert(wcscmp(buffer,L"0")==0);
 write_unsigned_decimal(buffer,10000);assert(wcscmp(buffer,L"10000")==0);
 write_radius_decimal(buffer,0.25f);assert(wcscmp(buffer,L"0.250")==0);
 write_radius_decimal(buffer,1.0f);assert(wcscmp(buffer,L"1.000")==0);
 write_radius_decimal(buffer,2.995f);assert(wcscmp(buffer,L"2.995")==0);
 write_radius_decimal(buffer,3.0f);assert(wcscmp(buffer,L"3.000")==0);
 assert(valid_safe_radius(0.1f)==0.25f);
 assert(valid_safe_radius(5.0f)==1.0f);
 assert(valid_safe_radius(1.2f)==1.0f);
 assert(valid_safe_radius(0.27f)==0.25f);
 assert(valid_safe_radius(0.28f)==0.30f);
 assert(valid_safe_radius(NAN)==1.0f);
 for(int i=5;i<=20;i++)assert(valid_safe_radius(i/20.0f)==i/20.0f);
 write_meters_decimal(buffer,10.0f);assert(wcscmp(buffer,L"10.000")==0);
 write_meters_decimal(buffer,30.0f);assert(wcscmp(buffer,L"30.000")==0);
 assert(valid_lane_clearance(-1.0f)==0.0f);
 assert(valid_lane_clearance(9.0f)==1.0f);
 assert(valid_lane_clearance(0.42f)==0.40f);
 assert(valid_lane_clearance(0.43f)==0.45f);
 assert(valid_lane_clearance(NAN)==0.40f);
 for(int i=0;i<=20;i++)assert(valid_lane_clearance(i/20.0f)==i/20.0f);
 assert(valid_scan_range(0.0f)==1.0f);
 assert(valid_scan_range(100.0f)==30.0f);
 assert(additional_lane_clearance==0.40f);
 assert(idle_obstruction_scan_range==10.0f);
 wcscpy(settings_file,L"C:\\test.ini");
 assert(Rake5000FFP_SetAdditionalLaneClearance(0.75f));
 assert(additional_lane_clearance==0.75f);
 assert(wcscmp(saved_key,L"AdditionalLaneClearanceMeters")==0);
 assert(wcscmp(saved_value,L"0.750")==0);
 assert(Rake5000FFP_SetSafeZoneRadius(1.8f)&&safe_zone_radius==1.0f);
 assert(wcscmp(saved_value,L"1.000")==0);
 assert(Rake5000FFP_SetSafeZoneRadius(0.28f)&&safe_zone_radius==0.30f);
 assert(wcscmp(saved_value,L"0.300")==0);
 assert(Rake5000FFP_SetAdditionalLaneClearance(0.43f)&&additional_lane_clearance==0.45f);
 assert(wcscmp(saved_value,L"0.450")==0);
 assert(Rake5000FFP_SetAdditionalLaneClearance(3.0f));
 assert(additional_lane_clearance==1.0f);
 assert(Rake5000FFP_SetIdleObstructionScanRange(18.5f));
 assert(idle_obstruction_scan_range==18.5f);
 assert(wcscmp(saved_key,L"IdleObstructionScanRangeMeters")==0);
 assert(wcscmp(saved_value,L"18.500")==0);
 assert(Rake5000FFP_GetIdleReleaseDelay()==0.0f && !Rake5000FFP_SetIdleReleaseDelay(0.35f));
 assert(Rake5000FFP_GetSafeZoneDelay()==0.0f && !Rake5000FFP_SetSafeZoneDelay(0.5f));
 additional_lane_clearance=0.4f;idle_obstruction_scan_range=10.0f;
 unsigned char *shooter=(void *)(uintptr_t)0x10000,*buddy=(void *)(uintptr_t)0x20000;
 DK2ML_Regs r={0};
 r.rcx=0xdeadbeef;
 assert(idle_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 assert(r.scratch[0]==r.rcx);
 r.rcx=0;
 assert(shoot_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 assert(think_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 assert(ready_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 module_enabled=false;
 r.rcx=(uint64_t)(uintptr_t)shooter;r.rdx=(uint64_t)(uintptr_t)buddy;
 assert(shoot_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 assert(ready_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
 assert(Rake5000FFP_GetEnabled()==false);
 puts("FFP ModLoader port host smoke tests: PASS (hooks, relocated settings, 3 live tunables, persistence and clamp)");
 return 0;
}
