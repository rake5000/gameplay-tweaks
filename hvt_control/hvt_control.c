#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <math.h>
#include "los_policy.h"

#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
DK2ML_PLUGIN_MANIFEST(3,"Control HVTs","0.4.8","Rake5000","",112);
typedef void (*update_fn)(void*,int);
typedef void (*make_fn)(void*);

typedef struct {unsigned rva;size_t size;const unsigned char*original;void(*stub)(void);void**resume;unsigned char replacement[16];bool applied;} Patch;
#include "gates.h"
#include "gates_113.h"
#include "gates_114.h"
#include "gates_114_b.h"
#include "gates_115.h"
// Verified image-relative globals and GameClient fields from the two native builds.
typedef struct {
 unsigned version,replay,dark_range,waypoint_rows,waypoint_count,client_index,net_server,create_button;
} HvtLayout;
static const HvtLayout layout_112={112,0x137cdb8,0x7caa68,0x1003ad0,0x1003ad8,0x10581c,0xfe2e0,0xfb4b0};
static const HvtLayout layout_113={113,0x13cf630,0x807a84,0x1065888,0x1065890,0x10583c,0xfe300,0x1092f0};
static const HvtLayout layout_114={114,0x13cf650,0x807a84,0x10658a8,0x10658b0,0x10583c,0xfe300,0x109820};
static const HvtLayout layout_114_b={114,0x13acc68,0x7e4a74,0x1042b18,0x1042b20,0x10583c,0xfe300,0xfb020};
static const HvtLayout layout_115={115,0x145e520,0x8923f4,0x10f4778,0x10f4780,0x10583c,0xfe300,0x10b800};
static const HvtLayout *layout=&layout_112;
static uintptr_t image,behavior_base_115;
static bool modern_hostage_layout(void){return layout==&layout_114_b||layout==&layout_115;}
static uintptr_t client_slot,server_slot,input_slot,gui_slot;
static void (*native_delete_path)(void*,int,float,float);
static uintptr_t client_type,server_type;
void *hvt_wheel_done;
typedef void *(*create_button_fn)(void *,const void *,int,const void *);
static create_button_fn native_create_button;
static const DK2ML_API *api;
static bool enabled=true;
static bool startup_enabled;
static bool civilian_enabled=true,startup_civilians=true,startup_hvts=true;
static bool hostage_enabled=true,startup_hostages=true;
static float control_distance=10.0f;
static bool limit_retention=true,unlimited_distance=false;
static bool show_hvts_in_list=true,show_civilians_in_list=false,show_hostages_in_list=true;
static void (*native_vip_trigger)(void);
static wchar_t settings[MAX_PATH];
static bool (*imgui_checkbox)(const char *,bool *);
static void (*imgui_text)(const char *,...);
static bool (*imgui_slider)(const char*,int,void*,const void*,const void*,const char*,int);
static int imgui_float_type;

static make_fn native_make;
typedef void (*stop_activity_fn)(void*,bool);
static stop_activity_fn native_stop_activity_113;
typedef void (*stop_fn)(void*,bool);
typedef void* (*find_behavior_fn)(const void*);
static stop_fn native_stop;
static void (*native_send_waypoints_113)(void*);
static find_behavior_fn native_find_behavior;
static uintptr_t human_list;
typedef struct {float x,z;} SightVec2;
typedef struct {float x,y,z;} SightVec3;
typedef struct {SightVec2 pos,dir;float radius,max_distance,min_dot;bool offseted;unsigned char padding[3];} SightEye;
_Static_assert(sizeof(SightEye)==0x20,"Native sEye layout");
typedef void (*eye_fill_fn)(SightEye*,const void*);
typedef bool (*could_see_fn)(const SightEye*,int,const void*,const SightVec2*,float);
typedef bool (*line_of_sight_fn)(const SightVec3*,const SightVec3*,float,const void*,unsigned,bool);
static eye_fill_fn native_eye_fill;
static could_see_fn native_could_see;
static line_of_sight_fn native_line_of_sight;
typedef void (*change_selection_fn)(void*,void*);
static change_selection_fn native_change_selection;
typedef struct {const char* text;uint32_t hash;} BehaviorKey;
static BehaviorKey civilian_default_key={"Civilian",0},civilian_combat_key={"Civilian Combat",0};
static BehaviorKey hvt_default_key={"HVT",0},hvt_combat_key={"HVT Combat",0},controlled_key={"BeingControlled",0};
typedef struct {
 uintptr_t human,brain,current,normal,combat;unsigned id,owner;int fog;
 bool active,baseline,revoked,follow_handoff,evacuation_path_sync,evacuation_handoff;HvtLosClock clock;
} ControlRecord;
static ControlRecord control_records[512];
static unsigned los_revocations,los_reacquisitions;

static bool installed,rejected;
typedef struct {uintptr_t human;unsigned id;bool active;} DirectOrder;
static DirectOrder direct_orders[512];
static uintptr_t direct_map,direct_server;
static unsigned char direct_load;
static SRWLOCK direct_lock=SRWLOCK_INIT;
static bool rd(uintptr_t p,void*out,size_t n){SIZE_T got=0;return p&&ReadProcessMemory(GetCurrentProcess(),(void*)p,out,n,&got)&&got==n;}
#include "behavior_lookup_115.h"
static uintptr_t ptr(uintptr_t p){uintptr_t v=0;rd(p,&v,8);return v;}
static int integer(uintptr_t p){int v=0;rd(p,&v,4);return v;}
static unsigned char byte(uintptr_t p){unsigned char v=0;rd(p,&v,1);return v;}
static void *find_behavior_115(const void *key){
 const BehaviorKey *k=key;
 return k&&behavior_base_115?behavior_lookup_115(behavior_base_115+0x10fc670,0x2d00,integer(behavior_base_115+0x10f9b8c),k->hash):NULL;
}
static float health(uintptr_t p){float v=0;rd(p+0x28,&v,4);return v;}
static void log_message(const char*s){if(api)api->Log("%s",s);}
static bool local_game(void){
 uintptr_t c=ptr(client_slot),s=ptr(server_slot);
 return c&&s&&!ptr(image+layout->replay)&&integer(c+0x7e208)==8&&ptr(c+0x28)&&ptr(s+0x28);
}
static bool hvt_template(uintptr_t h){uintptr_t t=ptr(h+0x20);return t&&integer(t+0x100)==1&&byte(t+0x37d);}
static bool civilian_template(uintptr_t h){return startup_civilians&&integer(ptr(h+0x20)+0x100)==3;}
static bool hostage_template(uintptr_t h){return startup_hostages&&integer(ptr(h+0x20)+0x100)==2;}
static bool subject_template(uintptr_t h){return (startup_hvts&&hvt_template(h))||civilian_template(h)||hostage_template(h);}
static int subject_type(uintptr_t h){return hostage_template(h)?2:civilian_template(h)?3:1;}
static bool server_subject(uintptr_t h){return h&&ptr(ptr(h)+8)==server_type&&subject_template(h);}
static bool client_subject(uintptr_t h){return h&&ptr(ptr(h)+8)==client_type&&subject_template(h);}
static bool client_hvt_rescued(uintptr_t h){
 if(!client_subject(h)||!local_game())return false;
 unsigned id=(unsigned)integer(h+0x10);uintptr_t server=ptr(server_slot);
 uintptr_t authoritative=id>0&&id<12000?ptr(server+0x2e8+8*(uintptr_t)id):0;
 return server_subject(authoritative)&&integer(authoritative+0x138)==4;
}
static bool client_command_subject(uintptr_t h){
 return local_game()&&client_subject(h)&&!client_hvt_rescued(h)&&health(h)>0&&(hostage_template(h)||civilian_template(h)||byte(h+0x332))&&byte(h+0x333);
}
// Temporary read-only 115 diagnostics. Independent selection/hover snapshots
// capture native ownership failures before the playable type gate is reached.
enum { NPC_DIAG_SELECTED,NPC_DIAG_HOVERED,NPC_DIAG_DRAG,NPC_DIAG_CLICK,NPC_DIAG_EDIT,NPC_DIAG_STAGES };
enum { NPC_DIAG_LIMIT=24 };
static volatile LONG npc_diag_counts[NPC_DIAG_STAGES];
static bool npc_diag_take_115(unsigned stage){
 if(stage>=NPC_DIAG_STAGES)return false;
 LONG n=InterlockedCompareExchange(&npc_diag_counts[stage],0,0);
 while(n<NPC_DIAG_LIMIT){
  LONG previous=InterlockedCompareExchange(&npc_diag_counts[stage],n+1,n);
  if(previous==n)return true;
  n=previous;
 }
 return false;
}
static void npc_path_diag_115(unsigned stage,uintptr_t h,int detail){
 if(layout!=&layout_115||!installed||!api||!api->Log||!h||ptr(ptr(h)+8)!=client_type)return;
 uintptr_t t=ptr(h+0x20);
 int type=integer(t+0x100);
 if(!t||(type!=2&&type!=3&&!(type==1&&byte(t+0x37d))))return;
 if(!npc_diag_take_115(stage))return;
 static const char *names[]={"selected","hovered","drag-gate","click-gate","path-edit"};
 uintptr_t c=ptr(client_slot),s=ptr(server_slot);
 unsigned id=(unsigned)integer(h+0x10),owner=(unsigned)integer(h+0x32c);
 int index=c?integer(c+layout->client_index):-1;
 uintptr_t sh=s&&id>0&&id<12000?ptr(s+0x2e8+8*(uintptr_t)id):0;
 if(sh&&((unsigned)integer(sh+0x10)!=id||ptr(ptr(sh)+8)!=server_type))sh=0;
 api->Log("NPC path diagnostic 115: %s id=%u type=%d detail=%d local=%d state=%d replay=%d nativeReplay=%d player=%d owner=0x%x ownerOK=%d health=%.1f controllable=%u surrendered=%u eligible=%d serverPresent=%d serverType=%d serverOwner=0x%x serverControl=%u serverCuffed=%u pathCount=%d mainCapacity=%d branchCapacity=%d editMode=%d",
  names[stage],id,type,detail,(int)local_game(),c?integer(c+0x7e208):-1,
  (int)(ptr(image+layout->replay)!=0),(int)(c&&(byte(c+0x7e210)&0x80)!=0),
  index,owner,(int)(index>=0&&index<4&&(owner&(1u<<(unsigned)index))!=0),
  (double)health(h),(unsigned)byte(h+0x333),(unsigned)byte(h+0x332),(int)client_command_subject(h),
  (int)(sh!=0),sh?integer(sh+0x138):-1,sh?(unsigned)integer(sh+0x13c):0u,
  sh?(unsigned)byte(sh+0x1520):0u,sh?(unsigned)byte(sh+0x151f):0u,
  integer(h+0xdc8),integer(h+0xde8),integer(h+0xea0),integer(h+0xd84));
}
static void npc_path_diag_frame_115(void){
 static uintptr_t last_client,last_map,last_selected,last_hovered;
 if(layout!=&layout_115||!installed)return;
 uintptr_t c=ptr(client_slot),input=ptr(input_slot);
 uintptr_t map=c?ptr(c+0x28):0;
 if(c!=last_client||map!=last_map){
  last_client=c;last_map=map;last_selected=last_hovered=0;
 }
 if(!c||!map||!input||integer(c+0x7e208)!=8){
  last_selected=last_hovered=0;return;
 }
 unsigned selected=(unsigned)integer(input+8),hovered=(unsigned)integer(input+12);
 uintptr_t sh=selected>0&&selected<12000?ptr(c+0x2e8+8*(uintptr_t)selected):0;
 uintptr_t hh=hovered>0&&hovered<12000?ptr(c+0x2e8+8*(uintptr_t)hovered):0;
 if(sh&&(unsigned)integer(sh+0x10)!=selected)sh=0;
 if(hh&&(unsigned)integer(hh+0x10)!=hovered)hh=0;
 if(sh!=last_selected){last_selected=sh;npc_path_diag_115(NPC_DIAG_SELECTED,sh,0);}
 if(hh!=last_hovered){last_hovered=hh;npc_path_diag_115(NPC_DIAG_HOVERED,hh,0);}
}
bool hvt_subject_wheel(uintptr_t h,void *context,void **buttons,int *count){
 if(!context||!installed||!native_create_button||!client_command_subject(h))return false;
 enum { run=8, stance=9, legacy_run_to_exit=0x2d, stop_following=0x30, ai_run_to_exit=0x31 };
 // B's native AI wheel uses 0x31 for self-evacuation. 0x2d is the
 // separate trooper-to-hostage interaction, with different actor semantics.
 int run_to_exit=modern_hostage_layout()?ai_run_to_exit:legacy_run_to_exit;
 unsigned leader_id=(unsigned)integer(h+0xf18);
 uintptr_t client=ptr(client_slot);
 uintptr_t leader=leader_id>0&&leader_id<12000?ptr(client+0x2e8+8*(uintptr_t)leader_id):0;
 bool following_trooper=leader&&ptr(ptr(leader)+8)==client_type&&
                        ptr(leader+0x20)&&integer(ptr(leader+0x20)+0x100)==0&&health(leader)>0;
 uintptr_t table=ptr(image+layout->waypoint_rows),run_row=0,stance_row=0,stop_row=0,exit_row=0;
 int rows=integer(image+layout->waypoint_count);
 if(!table||rows<=0||rows>4096)return false;
 for(int i=0;i<rows;i++){
  uintptr_t row=table+0x10c*(uintptr_t)i;
  if(integer(row+0x34))continue;
  int action=integer(row);
  if(action==run&&!run_row)run_row=row;
  if(action==stance&&!stance_row)stance_row=row;
  if(action==stop_following&&!stop_row)stop_row=row;
  if(action==run_to_exit&&!exit_row)exit_row=row;
 }
 if(!run_row||!stance_row)return false;
 int initial_count=*count;
 // 1.13 has 32 pointer slots between RBP+0x60 and RBP+0x160.
 // Reserve space for every possible appended button before mutating the menu.
 if(layout->version>=113&&(initial_count<0||initial_count>28))return false;
 // Preserve the original native action and never substitute the trooper
 // interaction for B's self-evacuation if the expected row is absent.
 const uintptr_t action_rows[]={run_row,stance_row,following_trooper?stop_row:0,hostage_template(h)?exit_row:0};
 for(unsigned i=0;i<sizeof(action_rows)/sizeof(action_rows[0]);i++){
  if(!action_rows[i])continue;
  void *button=native_create_button(context,(void*)action_rows[i],0,NULL);
  if(button)buttons[(*count)++]=button;
 }
 return *count>initial_count;
}
// Mirror the native player builder's deletion selection (114-B 0xfc3fe,
// 0xfc6f6..0xfc74d, 0xfce02). Register the native static button in the
// existing radial-layout array; the game's layout pass positions/shows it.
static void append_npc_path_control(uintptr_t human,uintptr_t waypoint,void **buttons,int *count){
 if(!api||!api->GuiFind||!gui_slot||!buttons||!count||*count<0||*count>=16)return;
 uintptr_t gui=ptr(gui_slot),wheel=gui?ptr(gui+8):0;
 if(!wheel)return;
 int action=integer(waypoint+0x1f0);
 int path_count=integer(human+0xdc8);
 bool has_remaining=path_count>0&&integer(human+0xda4)<path_count;
 const char *name=action==0xd||action==0xe?"delete_path":
                  action!=0?"delete_waypoint":
                  has_remaining?"delete_path":"delete_path_disabled";
 void *item=api->GuiFind((void*)wheel,name);
 if(item)buttons[(*count)++]=item;
}
/* B's main button array has 16 slots; resolve the owner by native ID. */
bool hvt_subject_wheel_114_b(uintptr_t waypoint,void *context,void **buttons,int *count){
 if(!waypoint||!count||*count<0||*count>11)return false;
 unsigned id=(unsigned)integer(waypoint+0x220);
 uintptr_t client=ptr(client_slot),human=client&&id>0&&id<12000?ptr(client+0x2e8+8*(uintptr_t)id):0;
 if(!human||(unsigned)integer(human+0x10)!=id)return false;
 bool accepted=hvt_subject_wheel(human,context,buttons,count);
 if(accepted)append_npc_path_control(human,waypoint,buttons,count);
 return accepted;
}
static int default_action_pre(DK2ML_Regs *regs,void *user){
 (void)user;
 uintptr_t target=(uintptr_t)regs->rdx;
 if(installed&&target&&ptr(ptr(target)+8)==client_type&&client_command_subject((uintptr_t)regs->rcx))
  regs->rdx=0;
 return DK2ML_CALL_ORIGINAL;
}
static uintptr_t arrest_entity(unsigned id){
 uintptr_t server=ptr(server_slot);
 uintptr_t h=server&&id>0&&id<12000?ptr(server+0x2e8+8*(uintptr_t)id):0;
 return h&&(unsigned)integer(h+0x10)==id&&ptr(ptr(h)+8)==server_type?h:0;
}
// A look pin can coexist with either native captive interaction. Return
// the duplicate-scan exemption without changing the existing waypoint.
int hvt_arrest_duplicate_type(uintptr_t existing,uintptr_t request){
 enum { handcuff=41, free_hostage=44, native_duplicate_exemption=13 };
 int type=integer(existing+0x13c),action=integer(request);
 if(type<4||type>6||(action!=handcuff&&action!=free_hostage)||!installed||!local_game())return type;
 unsigned id=(unsigned)integer(request+4);
 if((unsigned)integer(existing+0x140)!=id)return type;
 uintptr_t h=arrest_entity(id);
 if(!h||!(health(h)>0))return type;
 int category=integer(h+0x138);
 if(action==free_hostage){
  bool bound=integer(ptr(h+0x20)+0x100)==2&&category==2&&!byte(h+0x1520);
  return bound?native_duplicate_exemption:type;
 }
 bool can_handcuff=!byte(h+0x151f)&&
  ((hvt_template(h)&&category==1&&byte(h+0x151e))||
   (civilian_template(h)&&category==3&&byte(h+0x1520)));
 return can_handcuff?native_duplicate_exemption:type;
}
static void refresh_direct_context(void){
 uintptr_t server=ptr(server_slot),map=ptr(server+0x28);unsigned char load=byte(server+0x7e218);
 if(server!=direct_server||map!=direct_map||load!=direct_load){
  AcquireSRWLockExclusive(&direct_lock);
  memset(direct_orders,0,sizeof direct_orders);memset(control_records,0,sizeof control_records);direct_server=server;direct_map=map;direct_load=load;
  ReleaseSRWLockExclusive(&direct_lock);
 }
}
static ControlRecord* control_record(uintptr_t h,bool create){
 refresh_direct_context();uintptr_t brain=ptr(h+0x14c0);unsigned id=(unsigned)integer(h+0x10);ControlRecord *free_slot=NULL;
 for(unsigned i=0;i<512;i++){
  ControlRecord *r=control_records+i;
  if(r->active&&r->human==h){
   if(r->brain==brain&&(r->id==id||r->id==0)){r->id=id;return r;}
   memset(r,0,sizeof *r);
  }
  if(!r->active&&!free_slot)free_slot=r;
 }
 if(!create||!free_slot)return NULL;
 *free_slot=(ControlRecord){.human=h,.brain=brain,.id=id,.owner=(unsigned)integer(h+0x13c),.fog=integer(h+0x110),.active=true};
 return free_slot;
}
static void save_behavior(ControlRecord *r,uintptr_t current,uintptr_t normal,uintptr_t combat){
 if(!r||!normal||!combat)return;
 uintptr_t controlled=native_find_behavior?(uintptr_t)native_find_behavior(&controlled_key):0;
 if(controlled&&(normal==controlled||combat==controlled))return;
 if(current==controlled)current=combat;
 r->current=current?current:normal;r->normal=normal;r->combat=combat;r->baseline=true;
}
// Native FOV candidate lists deliberately omit controllable enemies. Query geometry
// directly so gaining control cannot invalidate the visibility that granted it.
// 1.13 inlines MakeControllable in CmdFollowToggle and ProcessCmdArrest.
// CmdFollowToggle 0x2d040b-0x2d04b2: fog/control, NPC behavior pointers,
// conditional priority reset, then StopActiveActivity(brain,true).
// Unlike CmdSelfEnableVIPControl, this does not trigger mission bookkeeping.
static void make_controllable_113(void *human){
 uintptr_t h=(uintptr_t)human,brain=ptr(h+0x14c0);
 uintptr_t controlled=0;
 if(layout==&layout_115&&brain&&integer(brain+0x10)==1){
  controlled=(uintptr_t)native_find_behavior(&controlled_key);
  if(!controlled)return;
 }
 int fog=5;memcpy((void*)(h+0x110),&fog,4);
 *(unsigned char*)(h+0x1520)=1;
 if(!brain||integer(brain+0x10)!=1)return;
 if(layout!=&layout_115)controlled=(uintptr_t)native_find_behavior(&controlled_key);
 memcpy((void*)(brain+0x38),&controlled,8);
 memcpy((void*)(brain+0x40),&controlled,8);
 if(ptr(brain+0x30)!=controlled){
  memcpy((void*)(brain+0x30),&controlled,8);
  int priority=-1;memcpy((void*)(brain+0x50),&priority,4);
 }
 native_stop_activity_113((void*)brain,true);
}
// The native grant helper is shared by direct orders and control transitions;
// only acquisition and revocation perform explicit path synchronization.
static void make_controllable(void *human){
 if(layout==&layout_114_b)native_make(human);
 else if(layout->version>=113)make_controllable_113(human);
 else native_make(human);
}
static bool operator_sees_hvt(uintptr_t op,uintptr_t h){
 SightEye eye={0};SightVec3 target={0},observer={0};
 native_eye_fill(&eye,(const void*)op);
 if(!rd(h+0x6c,&target,sizeof target)||!rd(op+0x6c,&observer,sizeof observer))return false;
 float dx=target.x-eye.pos.x,dz=target.z-eye.pos.z,distance=sqrtf(dx*dx+dz*dz);
 SightVec2 direction=distance>0?(SightVec2){dx/distance,dz/distance}:eye.dir;
 // Match native OnVisEntityInView's darkness/NVG restriction.
 if(!integer(h+0x1510)&&!byte(op+0x146e)){
  float dark_range=0;if(!rd(image+layout->dark_range,&dark_range,sizeof dark_range))return false;
  float x=target.x-observer.x,z=target.z-observer.z;
  if(x*x+z*z>dark_range*dark_range)return false;
 }
 if(!native_could_see(&eye,0,(const void*)h,&direction,distance))return false;
 SightVec3 origin={eye.pos.x,1.8f,eye.pos.z},facing={eye.dir.x,0,eye.dir.z};
 // The native cone/range test above already handles the close visibility radius.
 return native_line_of_sight(&origin,&facing,360.0f,(const void*)h,8,true);
}
static bool operator_in_control_range(uintptr_t op,uintptr_t h){
 SightVec3 observer,target;
 if(!rd(op+0x6c,&observer,sizeof observer)||!rd(h+0x6c,&target,sizeof target))return false;
 float dx=target.x-observer.x,dz=target.z-observer.z;
 return isfinite(dx)&&isfinite(dz)&&dx*dx+dz*dz<=control_distance*control_distance;
}
static bool seen_by_operator(uintptr_t h,bool require_range){
 uintptr_t c=ptr(client_slot);int index=integer(c+layout->client_index);if(index<0||index>=4||!human_list)return false;
 uintptr_t sentinel=ptr(human_list),node=ptr(human_list+8);
 for(unsigned n=0;node&&node!=sentinel&&n<12000;n++){
  uintptr_t op=ptr(node+0x18),next=ptr(node+8);if(next==node)break;
  if(op&&ptr(ptr(op)+8)==server_type&&integer(op+0x138)==0&&health(op)>0&&byte(op+0x1520)&&!byte(ptr(op+0x20)+0x37d)&&((unsigned)integer(op+0x13c)&(1u<<(unsigned)index))){
   // One operator must satisfy BOTH requirements: nearby behind a wall plus
   // visible from across the map cannot combine into permission to control.
   if((!require_range||unlimited_distance||operator_in_control_range(op,h))&&operator_sees_hvt(op,h))return true;
  }
  node=next;
 }
 return false;
}
static bool (*visibility_probe)(uintptr_t,bool)=seen_by_operator;
static bool has_direct_order(uintptr_t human){
 refresh_direct_context();unsigned id=(unsigned)integer(human+0x10);
 for(unsigned i=0;i<512;i++)if(direct_orders[i].active&&direct_orders[i].human==human&&direct_orders[i].id==id)return true;
 return false;
}
static void set_direct_order(uintptr_t human,bool active){
 refresh_direct_context();unsigned id=(unsigned)integer(human+0x10);DirectOrder *free_slot=NULL;
 AcquireSRWLockExclusive(&direct_lock);
 for(unsigned i=0;i<512;i++){
  DirectOrder *p=direct_orders+i;
  if(p->active&&p->human==human&&p->id==id){if(!active)p->active=false;ReleaseSRWLockExclusive(&direct_lock);return;}
  if(!p->active&&!free_slot)free_slot=p;
 }
 if(active&&free_slot)*free_slot=(DirectOrder){human,id,true};
 ReleaseSRWLockExclusive(&direct_lock);
}
// MarkAsRescued sets runtime type 4 before calling CleanupForInactive. Let
// native rescue finish all mission accounting and path cleanup; only release control.
static void release_rescued_hvt(uintptr_t h){
 if(!installed||!server_subject(h)||integer(h+0x138)!=4||!local_game())return;
 // On 114-B, the scenario tally uses the native freed bit with type 4
 // to count rescued hostages. Type 4 already blocks our command paths.
 if(!modern_hostage_layout()||!hostage_template(h))*(unsigned char*)(h+0x1520)=0;
 set_direct_order(h,false);
 ControlRecord *r=control_record(h,false);if(r){r->clock=(HvtLosClock){0};r->revoked=false;r->follow_handoff=false;r->evacuation_path_sync=false;r->evacuation_handoff=false;}
}
// The native rescue function is inlined in 1.13. Its type assignment must
// happen before release, just like the original CleanupForInactive hook.
void hvt_release_rescued_113(void *human){release_rescued_hvt((uintptr_t)human);}
static void (*pie_rescue_115)(void *);
void hvt_rescue_115(void *human){
 release_rescued_hvt((uintptr_t)human);
 if(pie_rescue_115)pie_rescue_115(human);
}
bool hvt_skip_vip_trigger_113(void *human){
 uintptr_t h=(uintptr_t)human;
 return installed&&local_game()&&server_subject(h)&&civilian_template(h);
}
void hvt_death_115(void *human){
 uintptr_t h=(uintptr_t)human;
 if(!installed||!local_game()||!server_subject(h))return;
 set_direct_order(h,false);
 ControlRecord *r=control_record(h,false);if(r)memset(r,0,sizeof *r);
}
static void deselect_rescued_hvt(void){
 if(!installed||!local_game()||!native_change_selection)return;
 uintptr_t input=ptr(input_slot),client=ptr(client_slot);unsigned id=(unsigned)integer(input+8);
 if(!input||id==0||id>=12000)return;
 uintptr_t h=ptr(client+0x2e8+8*(uintptr_t)id);
 if(client_hvt_rescued(h))native_change_selection((void*)input,NULL);
}
static bool direct_eligible(uintptr_t h){return installed&&server_subject(h)&&integer(h+0x138)==subject_type(h)&&health(h)>0&&(hostage_template(h)||civilian_template(h)||byte(h+0x151e))&&byte(h+0x1520)&&local_game();}
// Read the server's published direct-order state without resetting its context
// from the client input thread. Unknown contexts are deliberately ineligible.
static bool client_ai_route(uintptr_t human){
 if(!installed||!modern_hostage_layout()||!client_command_subject(human)||integer(human+0xd84)||integer(human+0xdc8)<=1)return false;
 uintptr_t client=ptr(client_slot),server=ptr(server_slot);
 if(ptr(client+0xfe318))return false;
 unsigned id=(unsigned)integer(human+0x10);int index=integer(client+layout->client_index);
 if(!id||id>=12000||index<0||index>=4||!((unsigned)integer(human+0x32c)&(1u<<(unsigned)index)))return false;
 uintptr_t actor=arrest_entity(id);
 if(!direct_eligible(actor)||subject_type(actor)!=subject_type(human))return false;
 uintptr_t brain=ptr(actor+0x14c0);
 if(!brain||ptr(brain+8)!=actor||integer(brain+0x10)!=1)return false;
 bool ai=false;
 AcquireSRWLockShared(&direct_lock);
 if(server==direct_server&&ptr(server+0x28)==direct_map&&byte(server+0x7e218)==direct_load){
  ai=true;
  for(unsigned i=0;i<512;i++){
   DirectOrder *o=direct_orders+i;
   if(o->active&&o->human==actor&&o->id==id){ai=false;break;}
  }
 }
 ReleaseSRWLockShared(&direct_lock);
 return ai;
}
// Before StartPathEdit chooses main vs temporary branch, clear the obsolete
// AI path through the native client command, not a server-side post-decode
// mutation. The subsequent drag begins at the NPC's live position.
static int path_edit_pre_114_b(DK2ML_Regs *regs,void *user){
 (void)user;uintptr_t human=(uintptr_t)regs->rcx;
 npc_path_diag_115(NPC_DIAG_EDIT,human,(int)regs->rdx);
 SightVec3 pos;
 if(native_delete_path&&client_ai_route(human)&&rd(human+0x6c,&pos,sizeof pos)&&isfinite(pos.x)&&isfinite(pos.z)){
  native_delete_path((void*)human,0,pos.x,pos.z);
  regs->rdx=0;
  DK2ML_SetArgFloat(regs,2,pos.x);
  DK2ML_SetArgFloat(regs,3,pos.z);
 }
 return DK2ML_CALL_ORIGINAL;
}
static void prepare_direct_order(void*human){
 uintptr_t h=(uintptr_t)human;
 if(!direct_eligible(h))return;
 if(modern_hostage_layout()&&hostage_template(h)){
  ControlRecord *r=control_record(h,false);
  if(r){
   // A manual command wins over the pending evacuation sync. Preserve the
   // AI-route prefix handoff until the first nonempty main-path decode.
   r->evacuation_path_sync=false;
   if(r->evacuation_handoff){r->follow_handoff=true;r->evacuation_handoff=false;}
  }
 }
 if(!has_direct_order(h))make_controllable(human);
 set_direct_order(h,true);
}
// Retire the obsolete native AI prefix after the decoder applies the first manual edit.
// Follow and evacuation share the same one-shot cursor handoff.
void hvt_finish_follow_handoff(uintptr_t h,int first,int count,int mode){
 if((mode!=0&&mode!=2)||first<0||count<=0||!direct_eligible(h)||!has_direct_order(h))return;
 ControlRecord *r=control_record(h,false);
 if(!r||!r->follow_handoff||first>=integer(h+0x180))return;
 if((modern_hostage_layout()&&first==0)||integer(h+0x15c)<first)*(int*)(h+0x15c)=first;
 r->follow_handoff=false;
}
/* Only a tracked direct order's main path can complete a Follow handoff.
   Temporary paths and other decoder modes must not retire the prefix. */
void hvt_finish_main_path_114_b(uintptr_t path,int first,int count){
 if(!installed||first<0||count<=0)return;
 refresh_direct_context();
 for(unsigned i=0;i<512;i++){
  DirectOrder *o=direct_orders+i;
  if(o->active&&o->human&&path==o->human+0x148&&o->id==(unsigned)integer(o->human+0x10)){
   hvt_finish_follow_handoff(o->human,first,count,0);return;
  }
 }
}
// Return the effective value for a comparison against zero. No template or faction changes.
int hvt_gate(void*human,int mode){
 uintptr_t h=(uintptr_t)human;
 if(mode==14){
  int type=integer(ptr(h+0x20)+0x100);
  // Button2_Drag has already checked the owner's local player bit.
  // Bypass only the hostage exclusion, leaving all command checks intact.
  return type==2&&installed&&startup_hostages&&client_command_subject(h)?0:type;
 }
 // These exceptions affect interaction routing only; template/runtime identity stays Civilian.
 if(mode==6){ // Arrest timer has completed, immediately before native MakeControllable.
  int type=integer(h+0x138);
  if(installed&&local_game()&&server_subject(h)&&civilian_template(h)&&type==3&&health(h)>0){
   *(unsigned char*)(h+0x151e)=1;*(unsigned char*)(h+0x151f)=1;set_direct_order(h,false);
  }
  return type-1; // Reproduce CMP type,1, skipping enemy-only global arrest bookkeeping for civilians.
 }
 if(mode==7)return local_game()&&client_subject(h)&&civilian_template(h)?1:byte(h+0x332);
 if(mode==8||mode==9){int type=integer(ptr(h+0x20)+0x100);return local_game()&&client_subject(h)&&civilian_template(h)?1:type;}
 if(mode==10){if(!(installed&&local_game()&&server_subject(h)&&civilian_template(h))&&native_vip_trigger)native_vip_trigger();return 0;}
 if(mode>=32){
  unsigned site=(unsigned)(mode-32);
  // Only UpdateTrooperProfiles (18) and CycleTrooperSelection (19) use
  // list preferences. Map input, selection circles and native ownership stay independent.
  if((site==18||site==19)&&client_subject(h)&&
     !(hostage_template(h)?show_hostages_in_list:
       civilian_template(h)?show_civilians_in_list:show_hvts_in_list))return integer(ptr(h+0x20)+0x100);
  mode=0;
 }
 if(mode==3){prepare_direct_order(human);return 0;}
 // The native constructor allocates path geometry and editable waypoint buffers only for GoodGuys.
 // HVTs need the same preparation before discovery; this does not grant selection/control permission.
 if(mode==4){int type=integer(ptr(h+0x20)+0x100);return subject_template(h)?0:type;}
 if(mode==0){
  int type=integer(ptr(h+0x20)+0x100);
  if(!type)return 0;
  if(client_command_subject(h))return 0;
  return type;
 }
 if(mode==1){
  if(local_game()&&server_subject(h)&&!hostage_template(h))return !!byte(h+0x151f);
  return !!byte(h+0x1520);
 }
 // The default interaction must still offer cuffs for a controlled, uncuffed HVT.
 if(local_game()&&client_subject(h)&&!hostage_template(h)){
  unsigned id=(unsigned)integer(h+0x10);uintptr_t s=ptr(server_slot);
  uintptr_t sh=id>0&&id<12000?ptr(s+0x2e8+8*(uintptr_t)id):0;
  if(server_subject(sh))return !!byte(sh+0x151f);
 }
 return !!byte(h+0x333);
}
// The outlined native predicate has already checked owner mask, health,
// replay flag and the invalid-health sentinel before reaching its type cmp.
// Only known command/cycle call sites may substitute NPC eligibility.
// Unknown callers and ordinary troopers retain native classification.
int hvt_playable_113(void *human,uintptr_t caller){
 uintptr_t h=(uintptr_t)human;
 if(!installed||layout->version<113||caller<image)return integer(ptr(h+0x20)+0x100);
 static const unsigned callers_113[]={0x139d87,0x139093,0x136116,0x136a9a,0x13832b,0x135c39,0x13e09d};
 static const unsigned callers_114[]={0x139ea7,0x1391b3,0x136236,0x136bba,0x13844b,0x135d59,0x13e1bd};
 static const int modes[]={32,33,34,35,36,48,51};
 const unsigned *callers=layout->version==114?callers_114:callers_113;
 for(unsigned i=0;i<sizeof modes/sizeof *modes;i++)
  if(caller-image==callers[i])return hvt_gate(human,modes[i]);
 return integer(ptr(h+0x20)+0x100);
}
/* Separate caller table for the outlined 114-B predicate. */
int hvt_playable_114_b(void *human,uintptr_t caller){
 uintptr_t h=(uintptr_t)human;
 if(!installed||layout->version<113||caller<image)return integer(ptr(h+0x20)+0x100);
 static const int modes[]={32,33,34,35,36,48,51};
 for(unsigned i=0;i<sizeof modes/sizeof *modes;i++)
  if(caller-image==callers_114_b[i])return hvt_gate(human,modes[i]);
 return integer(ptr(h+0x20)+0x100);
}
int hvt_playable_115(void *human,uintptr_t caller){
 uintptr_t h=(uintptr_t)human;
 static const int modes[]={32,33,34,35,36,48,51};
 if(installed&&layout==&layout_115&&caller>=image){
  for(unsigned i=0;i<sizeof modes/sizeof *modes;i++){
   if(caller-image!=callers_115[i])continue;
   int result=hvt_gate(human,modes[i]);
   if(i==0)npc_path_diag_115(NPC_DIAG_DRAG,h,result);
   if(i==1)npc_path_diag_115(NPC_DIAG_CLICK,h,result);
   return result;
  }
 }
 return integer(ptr(h+0x20)+0x100);
}
// The native sGoto::StopMoving uses brain+0x78 on both builds and
// sends Net_SendSetWaypointsEvent only when its server path count was nonzero.
// Activity cleanup can already have emptied the server path; explicitly send
// an empty route in that case, while the subject is still locally controlled.
// Only use at explicit control transitions, including B's deferred evacuation
// handoff; never during ordinary path edits or ongoing persistent control.
static void clear_transition_path_113(uintptr_t h){
 if(layout->version<113||!native_stop||!native_send_waypoints_113)return;
 uintptr_t brain=ptr(h+0x14c0);
 if(!brain||integer(brain+0x10)!=1||ptr(brain+0x78)!=h)return;
 bool had_path=integer(h+0x180)!=0;
 native_stop((void*)(brain+0x78),false);
 if(!had_path)native_send_waypoints_113((void*)h);
}
static void revoke_uncuffed(ControlRecord *r){
 r->follow_handoff=false;
 uintptr_t h=r->human,brain=r->brain;
 if(byte(h+0x151f)||integer(brain+0x10)!=1||!r->baseline||!native_stop)return;
 set_direct_order(h,false);
 if(layout->version==112)native_stop((void*)(brain+0x78),false); // Preserve legacy order.
 make_controllable((void*)h); // Native activity cleanup, before restoring the saved HVT behaviors.
 if(layout->version>=113)clear_transition_path_113(h);
 *(unsigned char*)(h+0x1520)=0;
 memcpy((void*)(h+0x13c),&r->owner,4);memcpy((void*)(h+0x110),&r->fog,4);
 memcpy((void*)(brain+0x30),&r->current,8);memcpy((void*)(brain+0x38),&r->normal,8);memcpy((void*)(brain+0x40),&r->combat,8);
 int priority=-1;memcpy((void*)(brain+0x50),&priority,4);
 r->revoked=true;r->clock.missing=false;los_revocations++;
}
static void update_hvt(void*human){
 uintptr_t h=(uintptr_t)human;
 release_rescued_hvt(h);
 if(!installed||!server_subject(h)||integer(h+0x138)!=subject_type(h)||!(health(h)>0)||!local_game())return;
 uintptr_t c=ptr(client_slot);int local_index=integer(c+layout->client_index);if(local_index<0||local_index>=4)return;
 // Native release already grants controllability. Keep that bit as the
 // authority for freedom and add ownership without running the LOS policy.
 if(hostage_template(h)){
  if(!byte(h+0x1520))return;
  unsigned owner=(unsigned)integer(h+0x13c),new_owner=owner|(1u<<(unsigned)local_index);
  if(new_owner!=owner)memcpy((void*)(h+0x13c),&new_owner,sizeof new_owner);
  return;
 }
 bool cuffed=byte(h+0x151f)!=0,controlled=byte(h+0x1520)!=0,surrendered=byte(h+0x151e)!=0;
 ControlRecord *r=control_record(h,true);if(!r)return;
 if(!cuffed&&integer(r->brain+0x10)!=1)return;
 if(!r->baseline){
  if(!controlled)save_behavior(r,ptr(r->brain+0x30),ptr(r->brain+0x38),ptr(r->brain+0x40));
  else if(!cuffed&&native_find_behavior)save_behavior(r,(uintptr_t)native_find_behavior(civilian_template(h)?&civilian_combat_key:&hvt_combat_key),(uintptr_t)native_find_behavior(civilian_template(h)?&civilian_default_key:&hvt_default_key),(uintptr_t)native_find_behavior(civilian_template(h)?&civilian_combat_key:&hvt_combat_key));
 }
 // Acquiring/reacquiring always checks range. Retention can opt out of range,
 // but not sight. Cuffs bypass both checks and keep native arrest semantics.
 bool visible=cuffed||visibility_probe(h,!controlled||limit_retention);
 uint32_t now=(uint32_t)integer(ptr(server_slot)+8);
 if(hvt_los_expired(&r->clock,cuffed,visible,controlled,now)){revoke_uncuffed(r);return;}
 // No automatic control reacquisition out of sight, nor if vanilla AI has ended surrender.
 if(!cuffed&&(!visible||(!civilian_template(h)&&!surrendered)))return;
 if(!byte(h+0x151d)&&!cuffed)return;
 unsigned owner=(unsigned)integer(h+0x13c),new_owner=owner|(1u<<(unsigned)local_index);
 if(!controlled){
  if(!r->revoked){r->owner=owner;r->fog=integer(h+0x110);save_behavior(r,ptr(r->brain+0x30),ptr(r->brain+0x38),ptr(r->brain+0x40));}
  make_controllable(human);if(r->revoked)los_reacquisitions++;
 }
 if(new_owner!=owner)memcpy((void*)(h+0x13c),&new_owner,sizeof new_owner);
 if(!controlled&&layout->version>=113)clear_transition_path_113(h);
 r->revoked=false;
}
static bool matches(uintptr_t address,const void*expected,size_t n){unsigned char b[32];return n<=sizeof(b)&&rd(address,b,n)&&!memcmp(b,expected,n);}
static bool write_code(uintptr_t address,const void*data,size_t n){DWORD old,ignored;if(!VirtualProtect((void*)address,n,PAGE_EXECUTE_READWRITE,&old))return false;memcpy((void*)address,data,n);VirtualProtect((void*)address,n,old,&ignored);FlushInstructionCache(GetCurrentProcess(),(void*)address,n);return true;}
static void absolute_jump(unsigned char*p,const void*to){const unsigned char j[]={0xff,0x25,0,0,0,0};memcpy(p,j,6);memcpy(p+6,&to,8);}
static void* near_page(uintptr_t target){
 SYSTEM_INFO si;GetSystemInfo(&si);uintptr_t step=si.dwAllocationGranularity,start=target&~(step-1);
 for(uintptr_t d=step;d<0x70000000;d+=step){
  uintptr_t candidates[]={start+d,start>d?start-d:0};
  for(unsigned i=0;i<2;i++)if(candidates[i]){void*p=VirtualAlloc((void*)candidates[i],4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(p)return p;}
 }
 return NULL;
}
static Patch *active_gates(unsigned *count){
 if(layout==&layout_115){*count=sizeof gates_115/sizeof *gates_115-2;return gates_115;}
 if(layout==&layout_114_b){*count=sizeof gates_114_b/sizeof *gates_114_b;return gates_114_b;}
 if(layout->version==114){*count=sizeof(gates_114)/sizeof(gates_114[0]);return gates_114;}
 if(layout->version>=113){*count=sizeof(gates_113)/sizeof(gates_113[0]);return gates_113;}
 *count=sizeof(gates)/sizeof(gates[0]);return gates;
}
static void restore(void){
 unsigned count;Patch *table=active_gates(&count);
 for(unsigned i=0;i<count;i++){Patch*p=table+i;if(p->applied&&matches(image+p->rva,p->replacement,p->size)){if(write_code(image+p->rva,p->original,p->size))p->applied=false;}}
 installed=false;
}
// Prepare every relay and recheck all guards before modifying game code.
// Never free executable relays if a rollback could not restore every site.
static bool install_patch_table(Patch *table,unsigned count){
 if(layout->version<113||!image||!count||count>4096/16)return false;
 for(unsigned i=0;i<count;i++){
  Patch *p=table+i;
  if(p->applied||p->size<5||p->size>sizeof p->replacement||!matches(image+p->rva,p->original,p->size))return false;
 }
 unsigned char *relay=near_page(image+table[0].rva);
 if(!relay)return false;
 for(unsigned i=0;i<count;i++){
  Patch *p=table+i;unsigned char *dest=relay+i*16;
  intptr_t displacement=(intptr_t)dest-(intptr_t)(image+p->rva+5);
  if(displacement<INT32_MIN||displacement>INT32_MAX){VirtualFree(relay,0,MEM_RELEASE);return false;}
  absolute_jump(dest,(void*)p->stub);*p->resume=(void*)(image+p->rva+p->size);
  memset(p->replacement,0x90,p->size);p->replacement[0]=0xe9;
  int32_t rel=(int32_t)displacement;memcpy(p->replacement+1,&rel,4);
 }
 DWORD old;
 if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return false;}
 FlushInstructionCache(GetCurrentProcess(),relay,4096);
 for(unsigned i=0;i<count;i++){
  Patch *p=table+i;
  if(!matches(image+p->rva,p->original,p->size)||!write_code(image+p->rva,p->replacement,p->size)){
   for(unsigned j=0;j<count;j++){
    Patch *q=table+j;
    if(q->applied&&matches(image+q->rva,q->replacement,q->size)&&write_code(image+q->rva,q->original,q->size))q->applied=false;
   }
   bool pending=false;for(unsigned j=0;j<count;j++)if(table[j].applied)pending=true;
   if(!pending)VirtualFree(relay,0,MEM_RELEASE);
   return false;
  }
  p->applied=true;
 }
 return true;
}
static bool install_113_patches(void){
 unsigned count;Patch *table=active_gates(&count);
 return install_patch_table(table,count);
}
static bool validate_115_bindings(uintptr_t base){
 for(unsigned i=0;i<sizeof gates_115/sizeof *gates_115;i++){
  Patch *p=gates_115+i;
  if(!matches(base+p->rva,p->applied?p->replacement:p->original,p->size))return false;
 }
 for(unsigned i=0;i<sizeof callers_115/sizeof *callers_115;i++){
  unsigned char call[5];int32_t disp;
  if(!rd(base+callers_115[i]-5,call,sizeof call)||call[0]!=0xe8)return false;
  memcpy(&disp,call+1,4);
  if((intptr_t)callers_115[i]+disp!=0xc5290)return false;
 }
 static const struct {const char *name;unsigned rva;} symbols[]={
  {"GameClient::UpdateCamera",0x19ed10},
  {"g_pGameClient",0x10ec2b0},
  {"g_pGameServer",0x10ee298},
  {"g_pGameInput",0x10c1d40},
  {"Human_Client::GetType",0xb2c90},
  {"Human_Server::GetType",0x2ce0e0},
  {"Human_Server::typeList",0x89afe8},
  {"AI::BrainNPC::StopActiveActivity",0x2aca10},
  {"AI::sGoto::StopMoving",0x29c940},
  {"Human_Server::Net_SendSetWaypointsEvent",0x2da140},
  {"Human_Server::Update",0x2d3cc0},
  {"AI::BrainNPC::Think",0x2abf90},
  {"Human_Server::CmdFollowToggle",0x2e67f0},
  {"Human_Server::OnPlayerRequestedWaypointCreation",0x2eaa80},
  {"Human_Server::CmdEvacuate",0x2e6c10},
  {"ActionWP_Server::ActionAIEvacuate",0x2c15b0},
  {"ActionWP_Server::ActionEvacuate",0x2c1380},
  {"Human_Server::Init",0x2cf2e0},
  {"Human_Server::Net_ReceiveEvent",0x2da4f0},
  {"ActionWP_Client::GetDefaultAction",0x9e4e0},
  {"Trigger_VipRescued",0x2f9010},
  {"sEye::Fill",0x3010a0},
  {"CouldHumanSeeHuman",0x3012d0},
  {"GameCommon::HasLineOfSight",0x237f00},
  {"GameInput::ChangeSelection",0x13d100},
  {"CreateWaypointUIButton",0x10b800},
  {"Human_Client::IsPlayableHuman",0xc5290},
  {"s_actionWPResources",0x10f4770},
  {"GameGUI::OpenWaypointMenu",0x10d7c0},
  {"OpenWaypointMenu_Human",0x10d0a0},
  {"Human_Server::OnPlayerModifedPath",0x2ed660},
  {"g_pGameGUI",0x10c0478},
  {"Human_Client::StartPathEdit",0xc1510},
  {"Human_Client::DeletePathFromIndexOnward",0xc1820},
  {"AI::g_behaviors",0x10fc670},
  {"AI::g_numBehaviors",0x10f9b8c},
 };
 for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)
  if((uintptr_t)api->ResolveSymbol(symbols[i].name)!=base+symbols[i].rva)return false;
 static const unsigned char wheel_done[]={0x48,0x8b,0x44,0x24,0x78};
 if(!matches(base+0x10e569,wheel_done,sizeof wheel_done))return false;
 static const unsigned char wheel_begin[]={0x48,0x89,0x45,0x50,0x89,0x7c,0x24,0x50};
 if(!matches(base+0x10e1f7,wheel_begin,sizeof wheel_begin))return false;
 static const unsigned char path_main1[]={0x48,0x8d,0xbb,0x48,0x01,0x00,0x00};
 if(!matches(base+0x2ed702,path_main1,sizeof path_main1))return false;
 static const unsigned char path_main2[]={0x48,0x8d,0xbb,0x48,0x01,0x00,0x00};
 if(!matches(base+0x2ed736,path_main2,sizeof path_main2))return false;
 static const unsigned char path_temp[]={0x48,0x8d,0xbb,0xa0,0x01,0x00,0x00};
 if(!matches(base+0x2ed749,path_temp,sizeof path_temp))return false;
 static const unsigned char path_tail[]={0x4c,0x8d,0x9c,0x24,0x30,0x60,0x00,0x00};
 if(!matches(base+0x2ed80a,path_tail,sizeof path_tail))return false;
 static const unsigned char follow1[]={0xe8,0x8f,0x54,0x02,0x00};
 if(!matches(base+0x2c135c,follow1,sizeof follow1))return false;
 static const unsigned char follow2[]={0xe8,0x4f,0x52,0x02,0x00};
 if(!matches(base+0x2c159c,follow2,sizeof follow2))return false;
 static const unsigned char self_exit[]={0x83,0x38,0x31,0x75,0x09};
 if(!matches(base+0x10cf7d,self_exit,sizeof self_exit))return false;
 static const unsigned char self_stop[]={0x83,0x38,0x30,0x75,0x09};
 if(!matches(base+0x10cdbd,self_stop,sizeof self_stop))return false;
 static const unsigned char trooper_exit[]={0x41,0x83,0x3a,0x2d,0x75,0x0a};
 if(!matches(base+0x10d60d,trooper_exit,sizeof trooper_exit))return false;
 static const unsigned char vip_tail[]={0x48,0x8b,0x1d,0xd3,0x8f,0xe0,0x00};
 if(!matches(base+0x2e52be,vip_tail,sizeof vip_tail))return false;
 static const unsigned char menu_call[]={0xe8,0xd0,0xed,0xff,0xff};
 if(!matches(base+0x10e2cb,menu_call,sizeof menu_call))return false;
 static const unsigned char edit_call[]={0xe8,0xe5,0xe9,0xf7,0xff};
 if(!matches(base+0x142b26,edit_call,sizeof edit_call))return false;
 static const unsigned char delete_path[]={0xe8,0xa8,0x02,0x00,0x00};
 if(!matches(base+0xc1573,delete_path,sizeof delete_path))return false;
 static const unsigned char rescue_cleanup[]={0x48,0x8b,0x01,0xff,0x50,0x10};
 if(!matches(base+0x2f54fb,rescue_cleanup,sizeof rescue_cleanup))return false;
 static const unsigned char make_follow[]={0x48,0x8b,0x9e,0xc0,0x14,0x00,0x00};
 if(!matches(base+0x2e6929,make_follow,sizeof make_follow))return false;
 static const unsigned char make_arrest[]={0x48,0x8b,0x9d,0xc0,0x14,0x00,0x00};
 if(!matches(base+0x2e5482,make_arrest,sizeof make_arrest))return false;
 behavior_base_115=base;
 native_stop_activity_113=(stop_activity_fn)(base+0x2aca10);
 gui_slot=base+0x10c0478;
 native_delete_path=(void(*)(void*,int,float,float))(base+0xc1820);
 hvt_wheel_done_115=(void*)(base+0x10e569);
 hvt_vip_skip_115=(void*)(base+0x2e52be);
 hvt_vip_slot_115=(void*)(base+0x89b170);
 return true;
}
static bool validate_114_b_bindings(uintptr_t base,bool before_hooks){
 for(unsigned i=0;i<sizeof gates_114_b/sizeof *gates_114_b;i++){
  Patch *p=gates_114_b+i;
  if(!matches(base+p->rva,p->original,p->size))return false;
 }
 for(unsigned i=0;i<sizeof callers_114_b/sizeof *callers_114_b;i++){
  unsigned char call[5];int32_t disp;
  if(!rd(base+callers_114_b[i]-5,call,sizeof call)||call[0]!=0xe8)return false;
  memcpy(&disp,call+1,4);
  if((intptr_t)callers_114_b[i]+disp!=0xba720)return false;
 }
 static const struct {const char *name;unsigned rva;} symbols[]={
  {"GameClient::UpdateCamera",0x187f60},{"g_pGameClient",0x1039c60},{"g_pGameServer",0x103bc18},{"g_pGameInput",0x100f700},
  {"Human_Client::GetType",0xaa3b0},{"Human_Server::GetType",0x2a2320},{"Human_Server::typeList",0x7e8098},
  {"AI::BrainNPC::StopActiveActivity",0x286b40},{"AI::BehaviorManager::FindBehavior",0x285490},{"AI::sGoto::StopMoving",0x276ab0},
  {"Human_Server::Net_SendSetWaypointsEvent",0x2ac0c0},{"Human_Server::Update",0x2a6990},
  {"AI::BrainNPC::Think",0x286640},{"Human_Server::CmdFollowToggle",0x2b8430},{"Human_Server::OnPlayerRequestedWaypointCreation",0x2bce20},
  {"Human_Server::CmdEvacuate",0x2b8720},{"ActionWP_Server::ActionAIEvacuate",0x297fb0},{"ActionWP_Server::ActionEvacuate",0x297ed0},
  {"Human_Server::Init",0x2a3710},{"Human_Server::Net_ReceiveEvent",0x2ac430},{"Human_Server::CleanupForInactive",0x2aba70},
  {"ActionWP_Client::GetDefaultAction",0x997c0},{"Human_Server::MakeControllable",0x2b7350},{"Trigger_VipRescued",0x2c97e0},
  {"sEye::Fill",0x2d0a40},{"CouldHumanSeeHuman",0x2d0c70},{"GameCommon::HasLineOfSight",0x2196a0},{"GameInput::ChangeSelection",0x12c820},
  {"CreateWaypointUIButton",0xfb020},{"Human_Client::IsPlayableHuman",0xba720},{"s_actionWPResources",0x1042b10},
  {"GameGUI::OpenWaypointMenu",0xfde60},{"OpenWaypointMenu_Human",0xfd3b0},{"Human_Server::OnPlayerModifedPath",0x2bf550},
   {"g_pGameGUI",0x100de38},{"Human_Client::StartPathEdit",0xb7870},{"Human_Client::DeletePathFromIndexOnward",0xb7ba0}
 };
 for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)
  if((uintptr_t)api->ResolveSymbol(symbols[i].name)!=base+symbols[i].rva)return false;
 static const unsigned char wheel_done[]={0x48,0x8b,0x85,0x60,2,0,0};
  static const unsigned char edit_head[]={0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83,0xec,0x50,0x8b,0x81,0xc8,0x0d,0,0};
  static const unsigned char edit_call[]={0xe8,0xb6,0x5f,0xf8,0xff},delete_call[]={0xe8,0xc8,2,0,0};
  if((before_hooks&&!matches(base+0xb7870,edit_head,sizeof edit_head))||
     !matches(base+0x1318b5,edit_call,sizeof edit_call)||!matches(base+0xb78d3,delete_call,sizeof delete_call))return false;
 static const unsigned char wheel_begin[]={0x4c,0x89,0xb5,0x80,0,0,0,0xc7,0x44,0x24,0x60,1,0,0,0};
 static const unsigned char path_main[]={0x48,0x8d,0xb3,0x48,1,0,0},path_temp[]={0x48,0x8d,0xb3,0xa0,1,0,0};
 static const unsigned char path_tail[]={0x48,0x8b,0xbc,0x24,0x58,0x60,0,0};
 static const unsigned char make_head[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x99,0xc0,0x14,0,0,0xc7,0x81,0x10,1,0,0,5,0,0,0,0xc6,0x81,0x20,0x15,0,0,1};
 static const unsigned char follow_head[]={0x48,0x89,0x74,0x24,0x18,0x55,0x57,0x41,0x56,0x48,0x8b,0xec};
 static const unsigned char follow_call1[]={0xe8,0x7f,5,2,0},follow_call2[]={0xe8,0x8f,4,2,0};
 // Exact native row selectors: self evacuation, stop following, trooper evacuation.
 static const unsigned char self_exit_row[]={0x83,0x3a,0x31},self_stop_row[]={0x83,0x3b,0x30},trooper_exit_row[]={0x83,0x3a,0x2d};
 static const unsigned char evac_head[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x18,0x55,0x48,0x8d,0x68,0xa1};
 static const unsigned char evac_self_call[]={0xe8,0x34,0x07,0x02,0x00},evac_trooper_call[]={0xe8,0xd9,0x07,0x02,0x00};
 static const unsigned char cleanup_head[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20};
 static const unsigned char rescue_type[]={0xc7,0x86,0x38,1,0,0,4,0,0,0},rescue_call[]={0xe9,0xff,0xf9,0xff,0xff};
 static const unsigned char vip_tail[]={0x48,0x8b,0x1d,0x37,0x4b,0xd8,0},menu_call[]={0xe8,0xa3,0xea,0xff,0xff};
 if(!matches(base+0xfea56,wheel_done,sizeof wheel_done)||!matches(base+0xfe835,wheel_begin,sizeof wheel_begin)||
    !matches(base+0x2bf5fb,path_main,sizeof path_main)||!matches(base+0x2bf62c,path_main,sizeof path_main)||
    !matches(base+0x2bf63e,path_temp,sizeof path_temp)||!matches(base+0x2bf6f2,path_tail,sizeof path_tail)||
    !matches(base+0x2b7350,make_head,sizeof make_head)||
    (before_hooks&&(!matches(base+0x2b8430,follow_head,sizeof follow_head)||!matches(base+0x2aba70,cleanup_head,sizeof cleanup_head)||!matches(base+0x2b8720,evac_head,sizeof evac_head)))||
    !matches(base+0x297fe7,evac_self_call,sizeof evac_self_call)||!matches(base+0x297f42,evac_trooper_call,sizeof evac_trooper_call)||
    !matches(base+0xfd190,self_exit_row,sizeof self_exit_row)||!matches(base+0xfcec0,self_stop_row,sizeof self_stop_row)||!matches(base+0xfdb00,trooper_exit_row,sizeof trooper_exit_row)||
    !matches(base+0x297eac,follow_call1,sizeof follow_call1)||!matches(base+0x297f9c,follow_call2,sizeof follow_call2)||
    !matches(base+0x2ac05d,rescue_type,sizeof rescue_type)||!matches(base+0x2ac06c,rescue_call,sizeof rescue_call)||
    !matches(base+0x2b70da,vip_tail,sizeof vip_tail)||!matches(base+0xfe908,menu_call,sizeof menu_call))return false;
 native_make=(make_fn)(base+0x2b7350);
  gui_slot=base+0x100de38;
  native_delete_path=(void(*)(void*,int,float,float))(base+0xb7ba0);
 hvt_native_vip_114_b=(void*)(base+0x2c97e0);
 hvt_wheel_done_114_b=(void*)(base+0xfea56);
 return true;
}
static bool validate_113_bindings(uintptr_t base){
 static const unsigned char stop_activity_signature[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9};
 static const unsigned char vip_skip_signature[]={0x48,0x8b,0x1d,0x27,0x05,0xd9,0x00};
 static const unsigned char follow_skip_signature[]={0x41,0x0f,0xb6,0xc0};
 static const unsigned char stop_follow_skip_signature[]={0xb0,0x01};
 static const unsigned char wheel_done_signature[]={0x41,0xbc,0xc5,0x9d,0x1c,0x81};
 if(!base||!matches(base+0x295fd0,stop_activity_signature,sizeof(stop_activity_signature))||
    !matches(base+0x2cee6a,vip_skip_signature,sizeof(vip_skip_signature))||
    !matches(base+0x10b9e4,wheel_done_signature,sizeof(wheel_done_signature))||
    !matches(base+0x2ab41f,follow_skip_signature,sizeof(follow_skip_signature))||
    !matches(base+0x2ab9f2,stop_follow_skip_signature,sizeof(stop_follow_skip_signature)))return false;
 for(unsigned i=0;i<sizeof(gates_113)/sizeof(gates_113[0]);i++){
  Patch *p=gates_113+i;if(!matches(base+p->rva,p->original,p->size))return false;
 }
 if((uintptr_t)api->ResolveSymbol("AI::BrainNPC::StopActiveActivity")!=base+0x295fd0||
    (uintptr_t)api->ResolveSymbol("AI::BehaviorManager::FindBehavior")!=base+0x292e80||
    (uintptr_t)api->ResolveSymbol("AI::sGoto::StopMoving")!=base+0x2852c0||
    (uintptr_t)native_send_waypoints_113!=base+0x2c48e0)return false;
 native_stop_activity_113=(stop_activity_fn)(base+0x295fd0);
 hvt_trigger_list_head_113=base+0x80bfb0;
 hvt_skip_113_26=(void*)(base+0x2cee6a);
 hvt_wheel_done_113=(void*)(base+0x10b9e4);
 hvt_skip_113_follow=(void*)(base+0x2ab41f);
 hvt_skip_113_stop_follow=(void*)(base+0x2ab9f2);
 return true;
}
static bool validate_114_bindings(uintptr_t base){
 static const unsigned char stop_activity_signature[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9};
 static const unsigned char vip_skip_signature[]={0x48,0x8b,0x1d,0x97,0xfd,0xd8,0x00};
 static const unsigned char follow_skip_signature[]={0x41,0x0f,0xb6,0xc0};
 static const unsigned char stop_follow_skip_signature[]={0xb0,0x01};
 static const unsigned char wheel_done_signature[]={0x41,0xbc,0xc5,0x9d,0x1c,0x81};
 if(!base||!matches(base+0x296760,stop_activity_signature,sizeof(stop_activity_signature))||
    !matches(base+0x2cf61a,vip_skip_signature,sizeof(vip_skip_signature))||
    !matches(base+0x10bf14,wheel_done_signature,sizeof(wheel_done_signature))||
    !matches(base+0x2abbbf,follow_skip_signature,sizeof(follow_skip_signature))||
    !matches(base+0x2ac192,stop_follow_skip_signature,sizeof(stop_follow_skip_signature)))return false;
 for(unsigned i=0;i<sizeof(gates_114)/sizeof(gates_114[0]);i++){
  Patch *p=gates_114+i;if(!matches(base+p->rva,p->original,p->size))return false;
 }
 if((uintptr_t)api->ResolveSymbol("AI::BrainNPC::StopActiveActivity")!=base+0x296760||
    (uintptr_t)api->ResolveSymbol("AI::BehaviorManager::FindBehavior")!=base+0x293610||
    (uintptr_t)api->ResolveSymbol("AI::sGoto::StopMoving")!=base+0x2859e0||
    (uintptr_t)native_send_waypoints_113!=base+0x2c5080)return false;
 native_stop_activity_113=(stop_activity_fn)(base+0x296760);
 hvt_trigger_list_head_113=base+0x80bfc0;
 hvt_skip_113_26=(void*)(base+0x2cf61a);
 hvt_wheel_done_113=(void*)(base+0x10bf14);
 hvt_skip_113_follow=(void*)(base+0x2abbbf);
 hvt_skip_113_stop_follow=(void*)(base+0x2ac192);
 return true;
}
static bool install(void){
 image=(uintptr_t)GetModuleHandleW(NULL);
 IMAGE_DOS_HEADER dos;IMAGE_NT_HEADERS64 nt;
 if(!rd(image,&dos,sizeof(dos))||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<=0||dos.e_lfanew>4096||!rd(image+dos.e_lfanew,&nt,sizeof(nt))||nt.Signature!=IMAGE_NT_SIGNATURE||nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)return false;
 if(layout->version>=113){
  if(layout==&layout_115){
   if(nt.FileHeader.TimeDateStamp!=0x6b212e63||nt.OptionalHeader.SizeOfImage!=0x155d000||!validate_115_bindings(image))return false;
  }else if(layout==&layout_114_b){
   if(nt.FileHeader.TimeDateStamp!=0x6b0fe9fc||nt.OptionalHeader.SizeOfImage!=0x14a5000||!validate_114_b_bindings(image,false))return false;
  }else if(layout->version==114){
   if(nt.FileHeader.TimeDateStamp!=0x6b0f18c3||nt.OptionalHeader.SizeOfImage!=0x14c6000||!validate_114_bindings(image))return false;
  }else if(!validate_113_bindings(image))return false;
  native_create_button=(create_button_fn)(image+layout->create_button);
  return install_113_patches();
 }
 if(!matches(image+RVA_MAKE,sig_make,sizeof(sig_make)))return false;
 const unsigned count=sizeof(gates)/sizeof(gates[0]);
 for(unsigned i=0;i<count;i++)if(!matches(image+gates[i].rva,gates[i].original,gates[i].size))return false;
 unsigned char*relay=near_page(image+gates[0].rva);if(!relay)return false;
 for(unsigned i=0;i<count;i++){
  Patch*p=gates+i;unsigned char*dest=relay+i*16;absolute_jump(dest,(void*)p->stub);*p->resume=(void*)(image+p->rva+p->size);
  intptr_t displacement=(intptr_t)dest-(intptr_t)(image+p->rva+5);if(displacement<INT32_MIN||displacement>INT32_MAX)return false;
  memset(p->replacement,0x90,p->size);p->replacement[0]=0xe9;int32_t rel=(int32_t)displacement;memcpy(p->replacement+1,&rel,4);
 }
 DWORD old;if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old))return false;FlushInstructionCache(GetCurrentProcess(),relay,4096);
 native_make=(make_fn)(image+RVA_MAKE);
 native_create_button=(create_button_fn)(image+layout->create_button);
 hvt_wheel_done=(void*)(image+0xfe0e9);
 for(unsigned i=0;i<count;i++){Patch*p=gates+i;if(!write_code(image+p->rva,p->replacement,p->size)){restore();return false;}p->applied=true;}

 return true;
}
// The loader preserves all registers around the simulation callback, including LTCG-live volatile values.
static int update_pre(DK2ML_Regs *regs,void *user){
 (void)user;if(installed)update_hvt((void*)(uintptr_t)regs->rcx);return DK2ML_CALL_ORIGINAL;
}
// Player routes are consumed by Human_Server::UpdateWaypointsMove. NPC Think would replace them with sGoto hold/follow routes.
static int npc_pre(DK2ML_Regs *regs,void *user){
 (void)user;uintptr_t brain=(uintptr_t)regs->rcx,h=ptr(brain+8);
 if(direct_eligible(h)&&ptr(h+0x14c0)==brain){
  if(has_direct_order(h))return DK2ML_SKIP_ORIGINAL;
  if(modern_hostage_layout()&&hostage_template(h)){
   ControlRecord *r=control_record(h,false);
   if(r&&r->evacuation_path_sync){
    r->evacuation_path_sync=false;
    // CmdEvacuate has returned and queued its native event. Retire the old
    // route before Think activates the new evacuation activity.
    clear_transition_path_113(h);
   }
  }
 }
 return DK2ML_CALL_ORIGINAL;
}
static int inactive_pre(DK2ML_Regs *regs,void *user){
 (void)user;release_rescued_hvt((uintptr_t)regs->rcx);return DK2ML_CALL_ORIGINAL;
}
// The same policy runs at the legacy function entry and both verified modern
// inlined call sites. Returning true retires only the native follow operation.
bool hvt_follow_block_113(void *human){
 if(layout->version>=113&&!installed)return false;
 uintptr_t h=(uintptr_t)human;
 if(server_subject(h)&&local_game()){
  if(integer(h+0x138)==4)return true;
  ControlRecord *r=control_record(h,false);if(r&&r->revoked&&!byte(h+0x151f)&&!byte(h+0x1520))return true;
  if(direct_eligible(h)){
   r=control_record(h,true);
   if(r){r->follow_handoff=true;r->evacuation_path_sync=false;r->evacuation_handoff=false;}
  }
  set_direct_order(h,false);
 }
 return false;
}
static int follow_pre(DK2ML_Regs *regs,void *user){
 (void)user;return hvt_follow_block_113((void*)(uintptr_t)regs->rcx)?DK2ML_SKIP_ORIGINAL:DK2ML_CALL_ORIGINAL;
}
// 114-B outlines both evacuation action handlers through CmdEvacuate.
 // A direct waypoint command can claim a hostage's route even without prior
 // movement. Release only the mod's route override before native evacuation
 // queues its AI event. Defer old-route synchronization until native Think,
 // outside the action-waypoint handler; never change ownership or AI behavior.
static int evacuate_pre(DK2ML_Regs *regs,void *user){
 (void)user;uintptr_t h=(uintptr_t)regs->rcx;
 if(modern_hostage_layout()&&direct_eligible(h)&&hostage_template(h)){
  bool had_manual=has_direct_order(h);
  set_direct_order(h,false);
  ControlRecord *r=control_record(h,true);
  if(r){
   r->evacuation_path_sync=r->evacuation_path_sync||had_manual||r->follow_handoff;
   r->follow_handoff=false;
   // Record native evacuation even if no manual path existed before it.
   // The next nonempty main route replaces this AI-generated route prefix.
   r->evacuation_handoff=true;
  }
 }
 return DK2ML_CALL_ORIGINAL;
}
void hvt_evacuation_115(void *human){
 DK2ML_Regs regs={.rcx=(uintptr_t)human};
 evacuate_pre(&regs,NULL);
}
static int player_action_pre(DK2ML_Regs *regs,void *user){
 (void)user;prepare_direct_order((void*)(uintptr_t)regs->rcx);return DK2ML_CALL_ORIGINAL;
}
static int human_init_pre(DK2ML_Regs *regs,void *user){
 (void)user;regs->scratch[0]=regs->rcx;
 return DK2ML_CALL_ORIGINAL;
}
static void human_init_post(DK2ML_Regs *regs,void *user){
 (void)user;
 uintptr_t h=(uintptr_t)regs->scratch[0];
 if(!server_subject(h)||hostage_template(h))return;
 uintptr_t brain=ptr(h+0x14c0);
 if(!brain||ptr(brain+8)!=h||integer(brain+0x10)!=1)return;
 // Both builds populate these fields inside Human_Server::Init; 1.13
 // inlines the call that wrote them in 1.12.
 save_behavior(control_record(h,true),ptr(brain+0x30),ptr(brain+0x38),ptr(brain+0x40));
}
static int receive_pre(DK2ML_Regs *regs,void *user){
 (void)user;uintptr_t h=(uintptr_t)regs->rcx;unsigned event=(unsigned)regs->r8;
 if(layout->version>=113&&!installed)return DK2ML_CALL_ORIGINAL;
 if(local_game()&&server_subject(h)&&event>=0x17&&event<=0x23){
  if(integer(h+0x138)==4)return DK2ML_SKIP_ORIGINAL;
  if(byte(h+0x151f)||byte(h+0x1520))return DK2ML_CALL_ORIGINAL;
  ControlRecord *r=control_record(h,false);if(r&&r->revoked)return DK2ML_SKIP_ORIGINAL;
 }
 return DK2ML_CALL_ORIGINAL;
}
static uint32_t behavior_hash(const char *s){uint32_t hash=2166136261u;for(;*s;s++)hash=(hash^(unsigned char)*s)*16777619u;return hash;}
static void frame(const DK2ML_Event *event,void *user){
 (void)event;(void)user;
 if(layout==&layout_115){
  static bool attempted_lifecycle;
  if(!attempted_lifecycle){
   attempted_lifecycle=true;image=(uintptr_t)GetModuleHandleW(NULL);
   bool ready=validate_115_bindings(image)&&install_patch_table(gates_115+sizeof gates_115/sizeof *gates_115-2,2);
   api->Log("115 shared NPC/pie lifecycle gates: %s",ready?"installed":"unavailable");
   if(!ready){rejected=true;return;}
  }
 }
 if(installed){deselect_rescued_hvt();npc_path_diag_frame_115();return;}if(!startup_enabled||rejected)return;
 if(!install()){rejected=true;log_message("ControlHVTs v0.4.8: disabled: unsupported executable, allocation failure, or hook conflict.");return;}
 installed=true;log_message("ControlHVTs v0.4.8 by Rake5000: installed; HVT and civilian control, native vault routes, civilian cuffs, cuff-dependent enemy capture.");
}
static float normalize_control_distance(float value){
 if(!isfinite(value))return 10.0f;
 if(value<1.0f)return 1.0f;
 if(value>30.0f)return 30.0f;
 return roundf(value*10.0f)/10.0f;
}
static float parse_control_distance(const wchar_t *text){
 wchar_t *end=NULL;float value=wcstof(text,&end);
 if(end==text||*end||!isfinite(value))return 10.0f;
 return normalize_control_distance(value);
}
static void load_range_settings(void){
 wchar_t value[64];
 GetPrivateProfileStringW(L"ControlRange",L"DistanceMeters",L"10",value,64,settings);
 control_distance=parse_control_distance(value);
 limit_retention=GetPrivateProfileIntW(L"ControlRange",L"LimitRetention",1,settings)!=0;
 unlimited_distance=GetPrivateProfileIntW(L"ControlRange",L"UnlimitedDistance",0,settings)!=0;
}
static void range_changed(const DK2ML_Option *option,void *user){
 (void)option;(void)user;
 control_distance=normalize_control_distance(control_distance);
 if(settings[0]){
  wchar_t value[64];swprintf(value,64,L"%.1f",(double)control_distance);
  if(!WritePrivateProfileStringW(L"ControlRange",L"DistanceMeters",value,settings))log_message("NPC Control: could not save setting.");
  if(!WritePrivateProfileStringW(L"ControlRange",L"LimitRetention",limit_retention?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
  if(!WritePrivateProfileStringW(L"ControlRange",L"UnlimitedDistance",unlimited_distance?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
 }
}
static void load_list_settings(void){
 show_hostages_in_list=GetPrivateProfileIntW(L"TroopsList",L"ShowHostages",1,settings)!=0;
 show_hvts_in_list=GetPrivateProfileIntW(L"TroopsList",L"ShowHVTs",1,settings)!=0;
 show_civilians_in_list=GetPrivateProfileIntW(L"TroopsList",L"ShowCivilians",0,settings)!=0;
}
static void list_changed(const DK2ML_Option *option,void *user){
 (void)option;(void)user;
 if(settings[0]){
  if(!WritePrivateProfileStringW(L"TroopsList",L"ShowHostages",show_hostages_in_list?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
  if(!WritePrivateProfileStringW(L"TroopsList",L"ShowHVTs",show_hvts_in_list?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
  if(!WritePrivateProfileStringW(L"TroopsList",L"ShowCivilians",show_civilians_in_list?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
 }
}
static void changed(const DK2ML_Option *option,void *user){
 (void)option;(void)user;
 if(settings[0]&&!WritePrivateProfileStringW(L"HVTCommands",L"Enabled",enabled?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
 if(settings[0]&&!WritePrivateProfileStringW(L"Hostages",L"Enabled",hostage_enabled?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
 if(settings[0]&&!WritePrivateProfileStringW(L"Civilians",L"Enabled",civilian_enabled?L"1":L"0",settings))log_message("NPC Control: could not save setting.");
}
static void draw_module_settings(void){
 r5k_settings_heading(api,imgui_text,"Who you can control",true);
 if(imgui_checkbox("Control HVTs (restart required)",&enabled))changed(NULL,NULL);
 if(imgui_checkbox("Control civilians (restart required)",&civilian_enabled))changed(NULL,NULL);
 if(imgui_checkbox("Control freed hostages (restart required)",&hostage_enabled))changed(NULL,NULL);
 r5k_settings_heading(api,imgui_text,"Selection and cycling",true);
 if(imgui_checkbox("Show HVTs in troops list and cycling",&show_hvts_in_list))list_changed(NULL,NULL);
 if(imgui_checkbox("Show civilians in troops list and cycling",&show_civilians_in_list))list_changed(NULL,NULL);
 if(imgui_checkbox("Show hostages in troops list and cycling",&show_hostages_in_list))list_changed(NULL,NULL);
 r5k_settings_heading(api,imgui_text,"Control distance",true);
 imgui_text("Applies to HVTs and civilians. Changes apply immediately.");
 if(imgui_checkbox("Unlimited control distance",&unlimited_distance))range_changed(NULL,NULL);
 const float low=1.0f,high=30.0f;
 if(imgui_slider&&imgui_slider("Control distance",imgui_float_type,&control_distance,&low,&high,"%.1f m",0))range_changed(NULL,NULL);
 if(imgui_checkbox("Require uncuffed NPCs to remain within control distance",&limit_retention))range_changed(NULL,NULL);
 imgui_text("Sight and range must come from the same operator. Cuffed control is permanent.");
 // The suite's independent pie-target option shares the existing mission-settings entry point.
 if(api->GetInterface){
  const R5K_SettingsModule *pie=api->GetInterface("Rake5000.Settings.PieTargets",R5K_SETTINGS_API_VERSION,NULL);
  if(pie&&pie->structSize>=sizeof *pie&&pie->draw)pie->draw();
 }
}
static void reset_module_settings(void){
 enabled=civilian_enabled=hostage_enabled=true;
 show_hvts_in_list=show_hostages_in_list=true;show_civilians_in_list=false;
 control_distance=10.0f;limit_retention=true;unlimited_distance=false;
 changed(NULL,NULL);list_changed(NULL,NULL);range_changed(NULL,NULL);
 if(api->GetInterface)
  r5k_reset_module(api->GetInterface("Rake5000.Settings.PieTargets",R5K_SETTINGS_API_VERSION,NULL));
}
static const R5K_ResettableSettingsModule settings_module={
 {sizeof(R5K_ResettableSettingsModule),"NPC Control",draw_module_settings},reset_module_settings
};
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info){
 (void)info;api=loader;
 if(!api||api->apiVersion<3)return 1;
 unsigned version=api->GetGameVersion?api->GetGameVersion():112;
 if(version!=112&&version!=113&&version!=114&&version!=115)return 1;
 layout=version==115?&layout_115:version==114?&layout_114:version==113?&layout_113:&layout_112;
 // Symtest resolves symbols from the private executable but does not execute
 // live frame callbacks. Check the relative symbol layout at initialization;
 // verify the actual loaded PE and every instruction guard before patching.
 if(layout->version>=113){
  uintptr_t stop=(uintptr_t)api->ResolveSymbol("AI::BrainNPC::StopActiveActivity");
  uintptr_t find=(uintptr_t)api->ResolveSymbol("AI::BehaviorManager::FindBehavior");
  uintptr_t update=(uintptr_t)api->ResolveSymbol("Human_Server::Update");
  uintptr_t send=(uintptr_t)api->ResolveSymbol("Human_Server::Net_SendSetWaypointsEvent");
  if(version==114&&stop>=0x286b40&&find==stop-0x286b40+0x285490&&
     update==stop-0x286b40+0x2a6990&&send==stop-0x286b40+0x2ac0c0){
   layout=&layout_114_b;
   if(!validate_114_b_bindings(stop-0x286b40,true)){
    api->Log("NPC Control: 114-B native contract mismatch.");
    return 6;
   }
  }
  if(version==115){
   if(stop<0x2aca10||update!=stop-0x2aca10+0x2d3cc0||send!=stop-0x2aca10+0x2da140||!validate_115_bindings(stop-0x2aca10)){
    api->Log("NPC Control: 115 native contract mismatch.");return 6;
   }
  }else{
  unsigned stop_rva=layout==&layout_114_b?0x286b40:version==114?0x296760:0x295fd0;
  if(!stop||stop<stop_rva||find!=stop-stop_rva+(layout==&layout_114_b?0x285490:version==114?0x293610:0x292e80)||update!=stop-stop_rva+(layout==&layout_114_b?0x2a6990:version==114?0x2be2e0:0x2bdb40)||send!=stop-stop_rva+(layout==&layout_114_b?0x2ac0c0:version==114?0x2c5080:0x2c48e0)){
   api->Log("NPC Control: 1.%u symbol layout mismatch.",version-100);
   return 6;
  }
  }
  native_stop_activity_113=(stop_activity_fn)stop;
  native_send_waypoints_113=(void(*)(void*))send;
 }
 client_slot=(uintptr_t)api->ResolveSymbol("g_pGameClient");
 server_slot=(uintptr_t)api->ResolveSymbol("g_pGameServer");
 input_slot=(uintptr_t)api->ResolveSymbol("g_pGameInput");
 client_type=(uintptr_t)api->ResolveSymbol("Human_Client::GetType");
 server_type=(uintptr_t)api->ResolveSymbol("Human_Server::GetType");
 if(!client_slot||!server_slot||!input_slot||!client_type||!server_type){
  api->Log("NPC Control: missing game instance or human type bindings.");
  return 6;
 }
 imgui_checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
 imgui_text=(void (*)(const char *,...))api->ResolveSymbol("ImGui::Text");
 imgui_slider=(void *)api->ResolveSymbol("ImGui::SliderScalar");
 int64_t float_type=0;
 if(!api->GetEnumValue||api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&float_type)!=DK2ML_OK)imgui_slider=NULL;
 imgui_float_type=(int)float_type;
 if(!imgui_checkbox||!imgui_text)return 1;
 const wchar_t *dir=api->GetConfigDir();
 if(dir&&dir[0]&&wcslen(dir)+wcslen(L"settings.ini")<MAX_PATH){
  wcscpy(settings,dir);wcscat(settings,L"settings.ini");enabled=GetPrivateProfileIntW(L"HVTCommands",L"Enabled",1,settings)!=0;
  hostage_enabled=GetPrivateProfileIntW(L"Hostages",L"Enabled",1,settings)!=0;
  civilian_enabled=GetPrivateProfileIntW(L"Civilians",L"Enabled",1,settings)!=0;
  load_range_settings();
  load_list_settings();
 }
 startup_hvts=enabled;startup_civilians=civilian_enabled;startup_hostages=hostage_enabled;startup_enabled=enabled||civilian_enabled||hostage_enabled;
 DK2ML_Option option={0};option.structSize=sizeof option;
 memset(&option,0,sizeof option);option.structSize=sizeof option;
 option.type=DK2ML_OPTION_HEADER;option.label="NPC Control";
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.type=DK2ML_OPTION_BOOL;option.onChange=changed;
 option.type=DK2ML_OPTION_BOOL;
 option.label="Control HVTs (restart required)";
 option.tooltip="Give movement orders to surrendered HVTs while a trooper can see them. Handcuffing allows permanent control and is still required for capture.";
 option.value=&enabled;option.onChange=changed;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.label="Control freed hostages (restart required)";
 option.tooltip="Give movement orders directly to freed hostages to plan their evacuation.";
 option.value=&hostage_enabled;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.label="Control civilians (restart required)";
 option.tooltip="Move civilians out of danger or clear your squad's path while maintaining visual contact. Handcuffing allows permanent control.";
 option.value=&civilian_enabled;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 memset(&option,0,sizeof option);option.structSize=sizeof option;
 option.type=DK2ML_OPTION_HEADER;option.label="NPC Selection and Cycling";
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.type=DK2ML_OPTION_BOOL;option.onChange=list_changed;
 option.label="Show HVTs in troops list and cycling";
 option.tooltip="Include controlled HVTs when selecting and cycling through troops. Direct map selection remains available when disabled.";
 option.value=&show_hvts_in_list;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.label="Show civilians in troops list and cycling";
 option.tooltip="Include controlled civilians when selecting and cycling through troops. Direct map selection remains available when disabled.";
 option.value=&show_civilians_in_list;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.label="Show hostages in troops list and cycling";
 option.tooltip="Include freed hostages when selecting and cycling through troops. Direct map selection remains available when disabled.";
 option.value=&show_hostages_in_list;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 memset(&option,0,sizeof option);option.structSize=sizeof option;
 option.type=DK2ML_OPTION_HEADER;option.label="NPC Control Distance";
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.type=DK2ML_OPTION_FLOAT;option.label="Control distance";
 option.tooltip="Maximum distance at which a trooper can gain control of a visible HVT or civilian. Handcuffed characters are exempt.";
 option.value=&control_distance;option.min=1.0f;option.max=30.0f;option.format="%.1f m";option.onChange=range_changed;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.type=DK2ML_OPTION_BOOL;option.label="Unlimited control distance";
 option.tooltip="Control visible HVTs and civilians regardless of their distance from your troopers.";
 option.value=&unlimited_distance;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 option.label="Require uncuffed NPCs to remain within control distance";
 option.tooltip="Require uncuffed characters to stay within control distance after gaining control. When disabled, maintaining visual contact is sufficient.";
 option.value=&limit_retention;
 if(api->AddOption(&option)!=DK2ML_OK)return 2;
 if(api->PublishInterface("Rake5000.Settings.ControlHVTs",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 2;
 const char *names[]={"Human_Server::Update","AI::BrainNPC::Think","Human_Server::CmdFollowToggle","Human_Server::OnPlayerRequestedWaypointCreation","Human_Server::Init","Human_Server::Net_ReceiveEvent","Human_Server::CleanupForInactive","ActionWP_Client::GetDefaultAction","Human_Server::CmdEvacuate","Human_Client::StartPathEdit"};
 DK2ML_PreFn callbacks[]={update_pre,npc_pre,follow_pre,player_action_pre,human_init_pre,receive_pre,inactive_pre,default_action_pre,evacuate_pre,path_edit_pre_114_b};
 DK2ML_PostFn posts[]={NULL,NULL,NULL,NULL,human_init_post,NULL,NULL,NULL,NULL,NULL};
 for(unsigned i=0;i<sizeof(names)/sizeof(names[0]);i++){
  // CleanupForInactive is inlined on 1.13; release is performed at the
  // validated rescue type assignment and the existing Update callback.
  if(layout->version>=113&&layout!=&layout_114_b&&i==6)continue;
  if(i>=8&&!modern_hostage_layout())continue;
  void *target=api->ResolveSymbol(names[i]);
  if(!target){
   api->Log("NPC Control: could not resolve %s.",names[i]);
   return 3;
  }
  if(startup_enabled&&(api->CreateSafeHook(target,callbacks[i],posts[i],NULL)!=DK2ML_OK||api->EnableHook(target)!=DK2ML_OK))return 4;
 }
 native_vip_trigger=(void (*)(void))api->ResolveSymbol("Trigger_VipRescued");
 human_list=(uintptr_t)api->ResolveSymbol("Human_Server::typeList");
 native_stop=(stop_fn)api->ResolveSymbol("AI::sGoto::StopMoving");
 native_find_behavior=layout==&layout_115?find_behavior_115:(find_behavior_fn)api->ResolveSymbol("AI::BehaviorManager::FindBehavior");
 native_eye_fill=(eye_fill_fn)api->ResolveSymbol("sEye::Fill");
 native_could_see=(could_see_fn)api->ResolveSymbol("CouldHumanSeeHuman");
 native_line_of_sight=(line_of_sight_fn)api->ResolveSymbol("GameCommon::HasLineOfSight");
 native_change_selection=(change_selection_fn)api->ResolveSymbol("GameInput::ChangeSelection");
 if(!native_vip_trigger||!human_list||!native_stop||!native_find_behavior||!native_eye_fill||!native_could_see||!native_line_of_sight||!native_change_selection)return 6;
 civilian_default_key.hash=behavior_hash(civilian_default_key.text);civilian_combat_key.hash=behavior_hash(civilian_combat_key.text);
 hvt_default_key.hash=behavior_hash(hvt_default_key.text);hvt_combat_key.hash=behavior_hash(hvt_combat_key.text);controlled_key.hash=behavior_hash(controlled_key.text);
 if((startup_enabled||layout==&layout_115)&&api->Subscribe(DK2ML_EVENT_FRAME,frame,NULL)!=DK2ML_OK)return 5;
 api->Log("ControlHVTs v0.4.8 by Rake5000 ready; startup enabled=%d; setting changes require restart",enabled);
 if(layout==&layout_115){
  if(startup_enabled)api->Log("NPC Control: 115 native guards and nine safe hooks ready.");
  else api->Log("NPC Control: 115 native guards ready; NPC control disabled at startup.");
 }else if(layout==&layout_114_b){
  // Preserve the established offline deployment readiness contract for the
  // original nine hooks. Report the extra path-edit hook separately.
  api->Log("NPC Control: 114-B native guards and nine safe hooks ready.");
  api->Log("NPC Control: 114-B additional path-edit hook ready.");
 }
 else if(layout->version>=113)api->Log("NPC Control: 1.%u symbol bindings and seven safe hooks ready; native guards deferred to frame.",version-100);
 return 0;
}
