#include "pie_targets.c"
#include <assert.h>
#include <stdlib.h>
#include <math.h>
extern unsigned pie_native_predicate(void*);
extern unsigned pie_exercise_bridge_115(void *,void *);
extern void pie_test_accept_115(void),pie_test_reject_115(void);
extern unsigned pie_exercise_highlight(void *waypoint,void *site);
extern void pie_test_highlight_resume(void),pie_test_highlight_skip(void);
static void put64(uintptr_t p,uint64_t v){memcpy((void*)p,&v,8);}
static void put32(uintptr_t p,uint32_t v){memcpy((void*)p,&v,4);}
static void putfloat(uintptr_t p,float v){memcpy((void*)p,&v,4);}
static float f32(uintptr_t p){float v;memcpy(&v,(void*)p,4);return v;}
static bool fake_hidden(void *h){return pie_byte((uintptr_t)h+0x190)!=0;}
static void unexpected_native_call(void){assert(0);}
static void jump(unsigned char *p,void *fn){unsigned char b[]={0xff,0x25,0,0,0,0};memcpy(p,b,6);memcpy(p+6,&fn,8);}
#include "../trooper_follow/test_target_tracking.h"
static unsigned options,published,subscribed;
static bool fake_checkbox(const char *s,bool *value){(void)s;(void)value;return false;}
static void fake_text(const char *s,...){(void)s;}
static void fake_log(const char *s,...){(void)s;}
static const wchar_t *fake_config(void){return L"";}
static uint32_t fake_game_version(void){return 116;}
static int replaying;
static int fake_replaying(void){return replaying;}
static void *fake_resolve(const char *s){
 static const struct {const char *name;unsigned rva;} symbols[]={
  {"GameClient::UpdateCamera",0x1a67e0},{"g_pGameClient",0x110ede0},
  {"g_pGameServer",0x1110df8},{"g_pGameInput",0x10e4870},
  {"GameInput::Captured_RClickDrag",0x148850},{"Human_Client::GetType",0xb32d0},
  {"Human_Server::GetType",0x2dbda0},{"GameRenderer::BatchHighlightedObjects",0x1661b0},
  {"ActionWP_Server::OnClientChangedAction",0x2ca730}
 };
 for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)if(!strcmp(s,symbols[i].name))return (void*)(pie_image+symbols[i].rva);
 if(!strcmp(s,"Entity_Client::IsHiddenInFog"))return (void*)fake_hidden;
 if(!strcmp(s,"ImGui::Checkbox"))return (void*)fake_checkbox;
 if(!strcmp(s,"ImGui::Text"))return (void*)fake_text;
 assert(0);return NULL;
}
static int32_t fake_field(const char *type,const char *field){
 (void)type;
 static const struct {const char *name;int value;} fields[]={
  {"m_server",0xfe300},{"clientIndex",0x753c},{"m_isSurrendered",0x332},{"m_isControlable",0x333},
  {"m_actionWaypoints",0x1528},{"targetId",4},{"type",0},{"flags",0x34},{"ownerId",0x30}
 };
 if(!strcmp(field,"m_action"))return !strcmp(type,"ActionWP_Server")?0x13c:0x1f0;
 for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)if(!strcmp(field,fields[i].name))return fields[i].value;
 return -1;
}
static DK2ML_Status fake_option(const DK2ML_Option *o){
 assert(o->structSize==sizeof *o);
 if(o->type==DK2ML_OPTION_BOOL)assert(o->value==&pie_enabled&&o->onChange==pie_changed);
 else assert(o->type==DK2ML_OPTION_HEADER);
 options++;return DK2ML_OK;
}
static DK2ML_Status fake_publish(const char *name,uint32_t version,const void *value){
 assert(!strcmp(name,"Rake5000.Settings.PieTargets")&&version==R5K_SETTINGS_API_VERSION&&value==&pie_settings);published++;return DK2ML_OK;
}
static DK2ML_Status fake_subscribe(DK2ML_EventType type,DK2ML_EventFn fn,void *u){
 assert(type==DK2ML_EVENT_FRAME&&fn==pie_frame&&!u);subscribed++;return DK2ML_OK;
}
static DK2ML_PreFn edit_pre;
static DK2ML_PostFn edit_post;
static bool deletion_trace_enabled;
static int fake_deletion_trace(DK2ML_Regs *regs,void *user){
 (void)regs;(void)user;
 return DK2ML_CALL_ORIGINAL;
}
static DK2ML_Status fake_hook(void *target,DK2ML_PreFn pre,DK2ML_PostFn post,void *user){
 assert(!user);
 if((uintptr_t)target==pie_image+DELETE_ACTION_WAYPOINT_RVA){
  assert(pie_evacuation_ready&&(void*)pie_delete_waypoint==target);
  assert(pre==fake_deletion_trace&&!post);
  assert(!memcmp(target,delete_action_waypoint_entry,sizeof delete_action_waypoint_entry));
  // Match the live loader: registering the safe hook replaces the prologue.
  *(unsigned char*)target=0xe9;
  return DK2ML_OK;
 }
 assert((uintptr_t)target==pie_image+0x2ca730);
 edit_pre=pre;
 edit_post=post;
 return DK2ML_OK;
}
static DK2ML_Status fake_enable(void *target){
 if((uintptr_t)target==pie_image+DELETE_ACTION_WAYPOINT_RVA){
  assert(*(unsigned char*)target==0xe9);
  deletion_trace_enabled=true;
  return DK2ML_OK;
 }
 assert((uintptr_t)target==pie_image+0x2ca730&&edit_pre&&edit_post);
 return DK2ML_OK;
}
static unsigned evacuation_delete_calls;
static void fake_evacuation_delete(void *owner,void *action){
 uintptr_t h=(uintptr_t)owner;
 unsigned count=pie_u32(h+0x1538);
 uintptr_t *list=(uintptr_t*)pie_ptr(h+0x1530);
 for(unsigned i=0;i<count;i++)if(list[i]==(uintptr_t)action){
  memmove(list+i,list+i+1,(count-i-1)*sizeof(*list));
  put32(h+0x1538,count-1);evacuation_delete_calls++;return;
 }
 assert(0);
}
static void fake_evacuation_decline(void *owner,void *action){(void)owner;(void)action;evacuation_delete_calls++;}
static void test_pie_evacuation(void){
 unsigned char owner[0x1558]={0},actions[7][0x190]={{0}};
 uintptr_t h=(uintptr_t)owner,list[7];
 for(unsigned i=0;i<7;i++){
  list[i]=(uintptr_t)actions[i];
  put32(list[i]+0x13c,6);put32(list[i]+0x16c,1);put32(list[i]+0x140,2);
  put32(list[i]+0x184,i);
 }
 put64(h+0x1530,(uintptr_t)list);put32(h+0x1538,7);
 // Two pinned looks at different anchors; a separate look, unpinned look,
 // interaction action, foreign owner and excluded branch/deleted entry survive.
 put32(list[1]+0x140,3);put32(list[2]+0x140,0);
 put32(list[3]+0x13c,13);put32(list[4]+0x16c,9);put32(list[5]+0x170,1);
 pie_delete_waypoint=fake_evacuation_delete;
 assert(pie_delete_evacuated_looks(h,1,2)==2&&evacuation_delete_calls==2);
 assert(pie_u32(h+0x1538)==5);
 for(unsigned i=0;i<5;i++)assert(list[i]==(uintptr_t)actions[i+1]);
 assert(pie_delete_evacuated_looks(h,1,2)==0&&evacuation_delete_calls==2);
 pie_delete_waypoint=fake_evacuation_decline;
 assert(pie_delete_evacuated_looks(h,1,3)==0&&evacuation_delete_calls==3);
 assert(pie_u32(h+0x1538)==5);
 pie_delete_waypoint=NULL;
 puts("Pie evacuation: targeted native deletion, multiple anchors, unrelated actions retained, repeated cleanup and refusal.");
}
static void test_pin_then_extract(uintptr_t client,uintptr_t server){
 unsigned char owner[0x1558]={0},target[0x1558]={0};
 unsigned char owner_template[0x400]={0},target_template[0x400]={0};
 unsigned char actions[6][0x190]={{0}};
 uintptr_t owner_ptr=(uintptr_t)owner,target_ptr=(uintptr_t)target;
 uintptr_t server_vtable[]={0,pie_image+0x2dbda0};
 uintptr_t pin=(uintptr_t)actions[0],active=(uintptr_t)actions[1];
 uintptr_t same_anchor=(uintptr_t)actions[2],past=(uintptr_t)actions[3];
 uintptr_t hold=(uintptr_t)actions[4],future=(uintptr_t)actions[5];
 uintptr_t list[6];

 put64(owner_ptr,(uintptr_t)server_vtable);put64(target_ptr,(uintptr_t)server_vtable);
 put64(owner_ptr+0x20,(uintptr_t)owner_template);put64(target_ptr+0x20,(uintptr_t)target_template);
 put32(owner_ptr+0x10,1);put32(target_ptr+0x10,2);
 putfloat(owner_ptr+0x28,100);putfloat(target_ptr+0x28,100);
 put32(owner_ptr+0x13c,1);put32(owner_ptr+0x15c,8);
 put64(owner_ptr+0x1530,(uintptr_t)list);
 put64(client+0x28,1);put64(server+0x28,1);
 put64(server+0x2e8+8,owner_ptr);put64(server+0x2e8+16,target_ptr);

 for(unsigned scenario=0;scenario<6;scenario++){
  unsigned type=1+scenario%3;
  put32((uintptr_t)target_template+0x100,type);
  target_template[0x37d]=type==1;
  put32(target_ptr+0x138,type);
  list[0]=pin;list[1]=active;list[2]=same_anchor;
  list[3]=past;list[4]=hold;list[5]=future;
  put32(owner_ptr+0x1538,6);
  for(unsigned i=0;i<6;i++){
   put32(list[i]+0x13c,6);put32(list[i]+0x16c,1);
   put32(list[i]+0x140,0);put32(list[i]+0x184,8);
  }
  put32(active+0x184,7);put32(active+0x170,2);
  put32(past+0x184,6);
  put32(hold+0x13c,7);
  put32(future+0x184,9);
  pie_delete_waypoint=fake_evacuation_delete;
  evacuation_delete_calls=0;

  // A rejected creation, unlisted branch pin and ordinary edit preserve the old pie.
  gameplay_pie_created(owner,NULL,2);
  put32(pin+0x140,2);
  put64(owner_ptr+0x1530,(uintptr_t)(list+1));put32(owner_ptr+0x1538,5);
  gameplay_pie_created(owner,(void*)pin,2);
  put64(owner_ptr+0x1530,(uintptr_t)list);put32(owner_ptr+0x1538,6);
  DK2ML_Regs edit={.rcx=pin};
  assert(edit_pre(&edit,NULL)==DK2ML_CALL_ORIGINAL);
  edit_post(&edit,NULL);
  assert(evacuation_delete_calls==0&&pie_u32(owner_ptr+0x1538)==6);

  if(scenario>=3){
   put32(pin+0x140,0);
   assert(edit_pre(&edit,NULL)==DK2ML_CALL_ORIGINAL);
   put32(pin+0x140,2); // Native edit commits the new target.
   edit_post(&edit,NULL);
  }else{
   gameplay_pie_created(owner,(void*)pin,2);
  }
  assert(evacuation_delete_calls==2&&pie_u32(owner_ptr+0x1538)==4);
  assert(list[0]==pin&&list[1]==past&&list[2]==hold&&list[3]==future);

  put32(target_ptr+0x138,4);
  gameplay_pie_rescue_115(target);
  assert(evacuation_delete_calls==3&&pie_u32(owner_ptr+0x1538)==3);
  assert(list[0]==past&&list[1]==hold&&list[2]==future);
 }
 pie_delete_waypoint=NULL;
 puts("Pie replacement and extraction: creation and retarget for HVTs, hostages and civilians; rejected pins, past and future pies and holds.");
}
static void test_pie_highlight(void){
 unsigned char waypoint[0x250]={0};
 uintptr_t site=pie_image+0x166890;
 const unsigned char code[]={
  0xf6,0x83,0x24,0x02,0x00,0x00,0x01,0x0f,0x85,0xba,0x04,0x00,0x00,
  0x48,0x8d,0x8b,0xf0,0x01,0x00,0x00,0x83,0x39,0x00,0x75,0x0d
 };
 const unsigned char next[]={0x48,0x8b,0x83,0xd8,0x01,0x00,0x00};
 memcpy((void*)site,code,sizeof code);
 memcpy((void*)(pie_image+0x166d57),next,sizeof next);
 *(unsigned char*)site^=1;
 assert(!pie_install_highlight());
 *(unsigned char*)site^=1;
 assert(pie_install_highlight());
 assert((uintptr_t)pie_highlight_resume==pie_image+0x1668a4);
 assert((uintptr_t)pie_highlight_skip==pie_image+0x166d57);
 pie_highlight_resume=(void*)pie_test_highlight_resume;
 pie_highlight_skip=(void*)pie_test_highlight_skip;
 DWORD protection,ignored;
 assert(VirtualProtect((void*)site,sizeof code,PAGE_EXECUTE_READ,&protection));
 put32((uintptr_t)waypoint+0x1f4,17);
 const unsigned actions[]={0,3,4,5,6,7,13,40};
 for(unsigned i=0;i<sizeof actions/sizeof *actions;i++){
  put32((uintptr_t)waypoint+0x1f0,actions[i]);
  assert(pie_exercise_highlight(waypoint,(void*)site)==!(actions[i]>=4&&actions[i]<=6));
  assert(pie_u32((uintptr_t)waypoint+0x1f4)==17);
 }
 waypoint[0x224]=1;
 assert(!pie_exercise_highlight(waypoint,(void*)site));
 assert(VirtualProtect((void*)site,sizeof code,protection,&ignored));
 puts("Pie highlights: skip look actions, retain target IDs and preserve other highlights.");
}
int main(void){
 test_pie_evacuation();
 pie_image=(uintptr_t)VirtualAlloc(NULL,0x1586000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(pie_image);
 uintptr_t c=(uintptr_t)calloc(1,0x108000),s=(uintptr_t)calloc(1,0x7f000),h=(uintptr_t)calloc(1,0x10c0),op=(uintptr_t)calloc(1,0x10c0),a=(uintptr_t)calloc(1,0x250),t=(uintptr_t)calloc(1,0x400),ot=(uintptr_t)calloc(1,0x400),sh=(uintptr_t)calloc(1,0x1558),vt=(uintptr_t)calloc(1,32);
 assert(c&&s&&h&&op&&a&&t&&ot&&sh&&vt);pie_hidden=fake_hidden;
 DK2ML_API api={0};api.ResolveSymbol=fake_resolve;api.GetConfigDir=fake_config;api.AddOption=fake_option;
 api.PublishInterface=fake_publish;api.Subscribe=fake_subscribe;api.Log=fake_log;api.GetGameVersion=fake_game_version;
 api.GetFieldOffset=fake_field;api.IsReplaying=fake_replaying;
 api.CreateSafeHook=fake_hook;api.EnableHook=fake_enable;pie_api=&api;
 put64(pie_image+0x110ede0,c);put64(pie_image+0x1110df8,s);put32(c+0x7e208,8);put32(c+0x290,1);
 put64(h+0x20,t);put64(op+0x20,ot);put64(op,vt);put64(vt+8,pie_image+0xb32d0);put32(op+0x32c,1);*(unsigned char*)(op+0x333)=1;
 putfloat(h+0x28,100);putfloat(op+0x28,100);put32(op+0x10,1);put32(h+0x10,2);put32(sh+0x10,2);put32(a+0x220,1);
 put64(c+0x2e8+8,op);put64(c+0x2e8+16,h);put64(s+0x2e8+16,sh);
 pie_accept=(void*)pie_test_accept_115;pie_reject=(void*)pie_test_reject_115;
 for(unsigned type=0;type<6;type++)for(unsigned vip=0;vip<2;vip++)for(unsigned surrendered=0;surrendered<2;surrendered++){
  put32(t+0x100,type);*(unsigned char*)(t+0x37d)=(unsigned char)vip;*(unsigned char*)(h+0x332)=(unsigned char)surrendered;
  unsigned native=pie_native_predicate((void*)h);
  assert(native==((type==1&&!vip&&!surrendered)?2u:0u));
  pie_enabled=false;assert(pie_exercise_bridge_115((void*)h,(void*)a)==native);
  pie_enabled=true;bool allowed=type==1||type==2||type==3||(type==0&&vip);
  assert(pie_exercise_bridge_115((void*)h,(void*)a)==(allowed?2u:0u));
 }
 put32(t+0x100,3);*(unsigned char*)(t+0x37d)=0;*(unsigned char*)(h+0x332)=0;
 assert(pie_target_allowed(h,a));*(unsigned char*)(h+0x190)=1;assert(!pie_target_allowed(h,a));*(unsigned char*)(h+0x190)=0;
 putfloat(h+0x28,0);assert(!pie_target_allowed(h,a));putfloat(h+0x28,100);
 put32(sh+0x138,4);assert(!pie_target_allowed(h,a));put32(sh+0x138,3);
 put32(a+0x220,2);assert(!pie_target_allowed(h,a));put32(a+0x220,1);
 put64(c+0x2e8+16,op);assert(!pie_target_allowed(h,a));put64(c+0x2e8+16,h);
 put32(op+0x32c,2);assert(!pie_target_allowed(h,a));put32(op+0x32c,1);
 putfloat(op+0x28,0);assert(!pie_target_allowed(h,a));putfloat(op+0x28,100);
 put32(c+0x290,2);assert(pie_target_allowed(h,a));put32(c+0x290,1);
 // Toggle only changes new selection. Existing native tracking is left intact.
 wchar_t temp_dir[MAX_PATH];assert(GetTempPathW(MAX_PATH,temp_dir));assert(GetTempFileNameW(temp_dir,L"pie",0,pie_config));
 pie_enabled=false;pie_changed(NULL,NULL);assert(GetPrivateProfileIntW(L"PieTargets",L"Enabled",1,pie_config)==0);
 assert(WritePrivateProfileStringW(L"PieTargets",L"FullPreviewBrightness",L"0",pie_config));
 reset_module_settings();
 assert(GetPrivateProfileIntW(L"PieTargets",L"Enabled",0,pie_config)==1);
 assert(GetPrivateProfileIntW(L"PieTargets",L"FullPreviewBrightness",1,pie_config)==0);
 assert(DeleteFileW(pie_config));pie_config[0]=0;
 IMAGE_DOS_HEADER *dos=(void*)pie_image;
 dos->e_magic=IMAGE_DOS_SIGNATURE;dos->e_lfanew=0x100;
 IMAGE_NT_HEADERS64 *nt=(void*)(pie_image+0x100);
 nt->Signature=IMAGE_NT_SIGNATURE;nt->FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;
 nt->FileHeader.TimeDateStamp=0x6b2bada8;nt->OptionalHeader.SizeOfImage=0x1586000;
 pie_site=pie_image+0x148a46;
 const unsigned char prefix[]={0x48,0x8b,0x40,0x08,0xff,0x15,0xeb,0x14,0x63,0x00,0x48,0x3b,0x05,0x1c,0xe9,0xfc,0x00,0x75,0x27};
 const unsigned char tails[]={0x8b,0x7e,0x10,0xeb,0x03,0x41,0x8b,0xfe};
 const unsigned char deletion[]={0x48,0x89,0x5c,0x24,0x10,0x56,0x48,0x83,0xec,0x20};
 memcpy((void*)(pie_site-sizeof prefix),prefix,sizeof prefix);
 memcpy((void*)(pie_site+sizeof pie_original_115),tails,sizeof tails);
 memcpy((void*)(pie_image+0x2f9e50),deletion,sizeof deletion);
 memcpy((void*)pie_site,pie_original_115,sizeof pie_original_115);
 const unsigned char edit_entry[]={0x48,0x8b,0xc4,0x55,0x53,0x41,0x56,0x48,0x8d,0x68,0xa1,0x48,0x81,0xec,0x90,0,0};
 memcpy((void*)(pie_image+0x2ca730),edit_entry,sizeof edit_entry);
 assert(gameplay_pie_init(&api,fake_deletion_trace)==0&&options==2&&published==1&&subscribed==1);
 assert(deletion_trace_enabled&&pie_evacuation_ready&&edit_pre&&edit_post);
 assert((uintptr_t)pie_delete_waypoint==pie_image+DELETE_ACTION_WAYPOINT_RVA);
 assert(pie_byte((uintptr_t)pie_delete_waypoint)==0xe9);
 puts("Pie startup: replacement and evacuation bound before diagnostics detour the deletion entry.");
 memcpy((void*)pie_site,pie_original_115,sizeof pie_original_115);
 *(unsigned char*)(pie_site+5)^=1;
 assert(!pie_install());*(unsigned char*)(pie_site+5)^=1;
 assert(pie_install()&&pie_ptr(pie_site+6)==(uintptr_t)pie_target_bridge_115);
 assert((uintptr_t)pie_accept==pie_site+34&&(uintptr_t)pie_reject==pie_site+42);
 pie_accept=(void*)pie_test_accept_115;pie_reject=(void*)pie_test_reject_115;
 for(unsigned type=0;type<6;type++)for(unsigned vip=0;vip<2;vip++)for(unsigned surrendered=0;surrendered<2;surrendered++){
  put32(t+0x100,type);*(unsigned char*)(t+0x37d)=(unsigned char)vip;*(unsigned char*)(h+0x332)=(unsigned char)surrendered;
  pie_enabled=false;assert(pie_exercise_bridge_115((void*)h,(void*)a)==pie_native_predicate((void*)h));
  pie_enabled=true;assert(pie_exercise_bridge_115((void*)h,(void*)a)==((type==1||type==2||type==3||(type==0&&vip))?2u:0u));
 }
 put32(t+0x100,3);replaying=1;assert(pie_exercise_bridge_115((void*)h,(void*)a)==0);replaying=0;
 put64(c+0xfe300+0x18,1);assert(pie_exercise_bridge_115((void*)h,(void*)a)==2);put64(c+0xfe300+0x18,0);
 puts("Pie 116: native target parity, guarded continuations and RSI/EDI bridge passed.");
 pie_installed=true;
 test_pin_then_extract(c,s);
 test_pie_highlight();
 test_native_target_tracking();
 puts("PASS: extracted vanilla predicate reproduces civilian/VIP/surrender exclusions; real bridge admits eligible targets and preserves r8-r11/xmm2; disabled option matches vanilla for every type/VIP/surrender combination; hidden/dead/rescued/self/stale/foreign-owner exclusions and multiplayer admission; settings persistence, SDK registration and guarded one-block installation; native moving-target/owner and locked-direction tracking.");
 return 0;
}
