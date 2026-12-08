#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
#include "native_site.h"
#include "../gameplay_tweaks/waypoint_movement.h"
static const DK2ML_API *pie_api;
static uintptr_t pie_image,pie_site;
static bool pie_enabled=true,pie_installed,pie_modern,pie_114,pie_114_b;
static uintptr_t pie_brightness_site;
static const unsigned char pie_brightness_original[]={
 0xf3,0x44,0x0f,0x5f,0xd9,                    // maxss xmm11, xmm1
 0xf3,0x44,0x0f,0x11,0x9d,0x18,0x02,0,0      // movss [rbp+0x218], xmm11
};
static const unsigned char pie_brightness_original_113[]={
 0x45,0x0f,0x57,0xe4,        // xorps xmm12, xmm12
 0xf3,0x0f,0x5e,0xc1,        // divss xmm0, xmm1
 0xf3,0x0f,0x5d,0xd0,        // minss xmm2, xmm0
 0xf3,0x44,0x0f,0x5f,0xe2   // maxss xmm12, xmm2
};
/* 114-B uses XMM10 as the full-brightness value, XMM11 as output
   and a RIP-relative divisor. The bridge preserves the native divisor. */
static const unsigned char pie_brightness_original_114_b[]={
 0x45,0x0f,0x57,0xdb,
 0xf3,0x0f,0x5e,0x05,0x3d,0x9e,0x5f,0x00,
 0xf3,0x0f,0x5d,0xd0,
 0xf3,0x44,0x0f,0x5f,0xda
};
const float *pie_brightness_divisor_114_b;
bool pie_full_brightness=true;
void *pie_brightness_resume;
extern void pie_brightness_bridge(void);
extern void pie_brightness_bridge_113(void);
extern void pie_brightness_bridge_114_b(void);
static wchar_t pie_config[MAX_PATH];
static bool (*pie_hidden)(void*);
static bool (*pie_checkbox)(const char*,bool*);
static void (*pie_text)(const char*,...);
void *pie_accept,*pie_reject;
extern void pie_target_bridge(void);
extern void pie_target_bridge_113(void);
extern void pie_target_bridge_114_b(void);
static bool pie_read(uintptr_t p,void *out,size_t size){SIZE_T got=0;return p&&ReadProcessMemory(GetCurrentProcess(),(void*)p,out,size,&got)&&got==size;}
static uintptr_t pie_ptr(uintptr_t p){uintptr_t v=0;pie_read(p,&v,8);return v;}
static unsigned pie_u32(uintptr_t p){unsigned v=0;pie_read(p,&v,4);return v;}
static unsigned char pie_byte(uintptr_t p){unsigned char v=0;pie_read(p,&v,1);return v;}
static bool pie_alive(uintptr_t p){float health=0;return pie_read(p+0x28,&health,4)&&health>0;}
static int pie_target_allowed_for_owner(uintptr_t human,unsigned owner_id){
 uintptr_t templ=pie_ptr(human+0x20);unsigned type=pie_u32(templ+0x100);
 bool native=type==1&&!pie_byte(templ+0x37d)&&!pie_byte(human+0x332);
 if(native||!pie_enabled)return native;
 if(!(type==1||type==2||type==3||(type==0&&pie_byte(templ+0x37d))))return false;
 if(!pie_alive(human)||!pie_hidden||pie_hidden((void*)human))return false;
 uintptr_t client=pie_ptr(pie_image+(pie_modern?(pie_114_b?0x1039c60:pie_114?0x105d400:0x105d3f0):0xff0ea8));
 uintptr_t server=pie_ptr(pie_image+(pie_modern?(pie_114_b?0x103bc18:pie_114?0x105f3b8:0x105f398):0xff2838));
 bool replay=pie_modern?pie_api->IsReplaying()!=0:pie_ptr(pie_image+0x137cdb8)!=0;
 if(!client||!server||pie_u32(client+0x7e208)!=8||pie_u32(client+0x290)!=1||
    replay||pie_ptr(client+(pie_modern?0xfe300:0xfe2e0)+0x18))return false;
 unsigned id=pie_u32(human+0x10);
 unsigned index=pie_u32(client+(pie_modern?0x10583c:0x10581c));
 if(!owner_id||owner_id>=12000||!id||id>=12000||id==owner_id||index>=4)return false;
 uintptr_t owner=pie_ptr(client+0x2e8+8*(uintptr_t)owner_id);
 if(!owner||pie_ptr(pie_ptr(owner)+8)!=pie_image+(pie_modern?(pie_114_b?0xaa3b0:pie_114?0xaade0:0xaa980):0xab830)||!pie_alive(owner)||
    pie_u32(pie_ptr(owner+0x20)+0x100)!=0||!pie_byte(owner+0x333)||
    !(pie_u32(owner+0x32c)&(1u<<index)))return false;
 if(pie_ptr(client+0x2e8+8*(uintptr_t)id)!=human)return false;
 uintptr_t authoritative=pie_ptr(server+0x2e8+8*(uintptr_t)id);
 if(!authoritative||pie_u32(authoritative+0x10)!=id||pie_u32(authoritative+0x138)==4)return false;
 return true;
}
// The bridge reaches this only after a native Human_Client ray hit.
int pie_target_allowed(uintptr_t human,uintptr_t waypoint){
 return pie_target_allowed_for_owner(human,pie_u32(waypoint+0x220));
}

// 114-B: delete native commands on evacuation, rather than hiding or clearing the target.
static void (*pie_delete_waypoint)(void*,void*);
static bool pie_evacuation_ready;
static bool pie_is_look(unsigned type){return type>=4&&type<=6;}
// Rescue sets Human_Server's runtime type to 4 before CleanupForInactive.
// Delete only main-list look commands whose target is that rescued NPC.
static uintptr_t pie_evacuated_look(uintptr_t owner,unsigned owner_id,unsigned target_id){
 unsigned count=pie_u32(owner+0x1538);
 uintptr_t list=pie_ptr(owner+0x1530);
 if(!owner_id||!target_id||!list||!count||count>4096)return 0;
 for(unsigned i=0;i<count;i++){
  uintptr_t action=pie_ptr(list+8*(uintptr_t)i);
  if(action&&pie_is_look(pie_u32(action+0x13c))&&
     pie_u32(action+0x140)==target_id&&pie_u32(action+0x16c)==owner_id&&
     !(pie_u32(action+0x170)&17))return action;
 }
 return 0;
}
static unsigned pie_delete_evacuated_looks(uintptr_t owner,unsigned owner_id,unsigned target_id){
 unsigned removed=0;
 if(!pie_delete_waypoint)return 0;
 for(unsigned n=0;n<4096;n++){
  uintptr_t action=pie_evacuated_look(owner,owner_id,target_id);
  if(!action)break;
  unsigned before=pie_u32(owner+0x1538);
  pie_delete_waypoint((void*)owner,(void*)action);
  if(pie_u32(owner+0x1538)>=before){
   if(pie_api&&pie_api->Log)pie_api->Log("Pie Targeting: evacuation deletion declined owner=%u target=%u",owner_id,target_id);
   break;
  }
  removed++;
 }
 return removed;
}
static bool pie_rescued_npc(uintptr_t human){
 if(!human||pie_ptr(pie_ptr(human)+8)!=pie_image+0x2a2320||
    pie_u32(human+0x138)!=4)return false;
 uintptr_t templ=pie_ptr(human+0x20);
 if(!templ)return false;
 unsigned type=pie_u32(templ+0x100);
 return type==2||type==3||((type==0||type==1)&&pie_byte(templ+0x37d));
}
static int pie_evacuation_pre(DK2ML_Regs *r,void *u){
 (void)u;
 if(!pie_evacuation_ready||!pie_installed)return DK2ML_CALL_ORIGINAL;
 uintptr_t target=(uintptr_t)r->rcx;
 if(!pie_rescued_npc(target))return DK2ML_CALL_ORIGINAL;
 uintptr_t client=pie_ptr(pie_image+0x1039c60),server=pie_ptr(pie_image+0x103bc18);
 if(!client||!server||pie_ptr(pie_image+0x13acc68)||pie_u32(client+0x7e208)!=8||
    pie_u32(client+0x290)!=1||!pie_ptr(client+0x28)||!pie_ptr(server+0x28)||
    pie_ptr(client+0xfe300+0x18))return DK2ML_CALL_ORIGINAL;
 unsigned target_id=pie_u32(target+0x10),index=pie_u32(client+0x10583c);
 if(!target_id||target_id>=12000||index>=4||
    pie_ptr(server+0x2e8+8*(uintptr_t)target_id)!=target)return DK2ML_CALL_ORIGINAL;
 // The authoritative entity table is stable here, before native rescue cleanup.
 // Scan only locally owned troopers. Read the list anew after each deletion.
 for(unsigned id=1;id<12000;id++){
  if(id==target_id)continue;
  uintptr_t owner=pie_ptr(server+0x2e8+8*(uintptr_t)id);
  if(!owner||pie_ptr(pie_ptr(owner)+8)!=pie_image+0x2a2320||
     pie_u32(owner+0x10)!=id||!pie_alive(owner)||!(pie_u32(owner+0x13c)&(1u<<index)))continue;
  uintptr_t templ=pie_ptr(owner+0x20);
  if(!templ||pie_u32(templ+0x100)!=0)continue;
  pie_delete_evacuated_looks(owner,id,target_id);
 }
 return DK2ML_CALL_ORIGINAL;
}
static bool pie_diag_field(const char *type,const char *field,int32_t expected){
 int32_t actual=pie_api->GetFieldOffset(type,field);
 if(actual!=expected)pie_api->Log("Pie Targeting: field %s::%s expected=%d actual=%d",type,field,(int)expected,(int)actual);
 return actual==expected;
}
static bool pie_diag_symbol(const char *name,void *actual,uintptr_t rva){
 if((uintptr_t)actual==pie_image+rva)return true;
 pie_api->Log("Pie Targeting: symbol %s expected=%p actual=%p",name,(void*)(pie_image+rva),actual);
 return false;
}
static bool pie_diag_bytes(uintptr_t address,const unsigned char *expected,size_t n){
 unsigned char check[32];
 if(n>sizeof check||!pie_read(address,check,n)){
  pie_api->Log("Pie Targeting: read failed at %p",(void*)address);return false;
 }
 for(size_t i=0;i<n;i++)if(check[i]!=expected[i]){
  pie_api->Log("Pie Targeting: signature mismatch rva=0x%llx expected=%02x actual=%02x",
   (unsigned long long)(address+i-pie_image),(unsigned)expected[i],(unsigned)check[i]);
  return false;
 }
 return true;
}
static bool pie_bind_deletion(void){
 static const unsigned char deletion[]={0x48,0x89,0x6c,0x24,0x18,0x57,0x48,0x83,0xec,0x20,0x48,0x63,0x81,0x38,0x15,0x00,0x00};
 bool valid=pie_diag_symbol("Human_Server::GetType",pie_api->ResolveSymbol("Human_Server::GetType"),0x2a2320);
 valid=pie_diag_field("Human_Server","m_actionWaypoints",0x1528)&&valid;
 valid=pie_diag_field("ActionWP_Server","m_action",0x13c)&&valid;
 valid=pie_diag_field("sActionWP","type",0)&&valid;
 valid=pie_diag_field("sActionWP","targetId",4)&&valid;
 valid=pie_diag_field("sActionWP","ownerId",0x30)&&valid;
 valid=pie_diag_field("sActionWP","flags",0x34)&&valid;
 valid=pie_diag_bytes(pie_image+0x2bdec0,deletion,sizeof deletion)&&valid;
 if(valid)pie_delete_waypoint=(void*)(pie_image+0x2bdec0);
 return valid;
}
static bool pie_register_hook(const char *name,void *target,DK2ML_PreFn pre,DK2ML_PostFn post){
 DK2ML_Status status=pie_api->CreateSafeHook(target,pre,post,NULL);
 if(status!=DK2ML_OK){
  pie_api->Log("Pie Targeting: %s CreateSafeHook failed (%d)",name,(int)status);return false;
 }
 status=pie_api->EnableHook(target);
 if(status!=DK2ML_OK)pie_api->Log("Pie Targeting: %s EnableHook failed (%d)",name,(int)status);
 return status==DK2ML_OK;
}
static bool pie_install_evacuation(void){
 static const unsigned char rescue_type[]={0xc7,0x86,0x38,1,0,0,4,0,0,0};
 static const unsigned char rescue_call[]={0xe9,0xff,0xf9,0xff,0xff};
 if(!pie_delete_waypoint)return false;
 void *cleanup=pie_api->ResolveSymbol("Human_Server::CleanupForInactive");
 bool valid=pie_diag_symbol("Human_Server::CleanupForInactive",cleanup,0x2aba70);
 valid=pie_diag_bytes(pie_image+0x2ac05d,rescue_type,sizeof rescue_type)&&valid;
 valid=pie_diag_bytes(pie_image+0x2ac06c,rescue_call,sizeof rescue_call)&&valid;
 if(!valid)return false;
 pie_evacuation_ready=pie_register_hook("evacuation",cleanup,pie_evacuation_pre,NULL);
 return pie_evacuation_ready;
}
/* Temporary 114-B diagnostic, read-only apart from installing safe hooks.
 * Use per-callback scratch only; no action pointers retained across calls.
 * Server snapshots use the authoritative entity table and re-resolve by ID.
 * Do not gate on pie_enabled: the reported issue survives that option. */
static volatile LONG pie_trace_events;
static unsigned pie_trace_owner(uintptr_t h){
 if(!h||pie_ptr(pie_ptr(h)+8)!=pie_image+0x2a2320)return 0;
 unsigned id=pie_u32(h+0x10);
 uintptr_t server=pie_ptr(pie_image+0x103bc18);
 if(!server||!id||id>=12000||pie_ptr(server+0x2e8+8*(uintptr_t)id)!=h)return 0;
 uintptr_t templ=pie_ptr(h+0x20);
 return templ&&pie_u32(templ+0x100)==0?id:0;
}
static uintptr_t pie_trace_find(unsigned id){
 uintptr_t server=pie_ptr(pie_image+0x103bc18);
 if(!server||!id||id>=12000)return 0;
 uintptr_t h=pie_ptr(server+0x2e8+8*(uintptr_t)id);
 return pie_trace_owner(h)==id?h:0;
}
static bool pie_trace_live(void){
 uintptr_t client=pie_ptr(pie_image+0x1039c60);
 return client&&pie_u32(client+0x7e208)==8&&pie_u32(client+0x290)==1&&
        pie_ptr(client+0x28)&&!pie_ptr(client+0xfe318)&&!pie_ptr(pie_image+0x13acc68);
}
static unsigned pie_trace_begin(void){
 if(!pie_trace_live())return 0;
 LONG n=InterlockedIncrement(&pie_trace_events);
 if(n==801)pie_api->Log("PIE-TRACE limit reached (800 operations); restart DK2 for a new trace");
 return n>0&&n<=800?(unsigned)n:0;
}
static unsigned long long pie_trace_caller(const DK2ML_Regs *r){
 uintptr_t addr=pie_ptr((uintptr_t)r->stack);
 return addr>=pie_image&&addr-pie_image<0x14a5000?(unsigned long long)(addr-pie_image):0;
}
static void pie_trace_record(unsigned seq,const char *label,uintptr_t a){
 if(!a)return;
 float pos[3]={0},anchor[3]={0};
 pie_read(a+8,pos,sizeof pos);pie_read(a+60,anchor,sizeof anchor);
 pie_api->Log("PIE-TRACE %u %s type=%u target=%u owner=%u flags=%08x code=%u index=%u point=(%.2f,%.2f,%.2f) anchor=(%.2f,%.2f,%.2f)",
   seq,label,pie_u32(a),pie_u32(a+4),pie_u32(a+48),pie_u32(a+52),pie_u32(a+56),pie_u32(a+72),
   (double)pos[0],(double)pos[1],(double)pos[2],(double)anchor[0],(double)anchor[1],(double)anchor[2]);
}
static void pie_trace_snapshot(unsigned seq,const char *label,unsigned id){
 uintptr_t h=pie_trace_find(id);
 if(!h){pie_api->Log("PIE-TRACE %u %s owner=%u absent",seq,label,id);return;}
 unsigned count=pie_u32(h+0x1538);uintptr_t list=pie_ptr(h+0x1530);
 pie_api->Log("PIE-TRACE %u %s owner=%u count=%u cursor=%u path=%u humanFlags=%08x lookOwner=%u",
  seq,label,id,count,pie_u32(h+0x15c),pie_u32(h+0x180),pie_u32(h+0x1fc),pie_u32(h+0x200));
 if(count>256||(!list&&count))return;
 for(unsigned i=0;i<count&&i<32;i++){
  uintptr_t a=pie_ptr(list+8*(uintptr_t)i);
  if(!a)continue;
  pie_api->Log("PIE-TRACE %u %s item=%u id=%u type=%u target=%u owner=%u flags=%08x code=%u index=%u stage=%08x",
    seq,label,i,pie_u32(a+0x10),pie_u32(a+0x13c),pie_u32(a+0x140),pie_u32(a+0x16c),
    pie_u32(a+0x170),pie_u32(a+0x174),pie_u32(a+0x184),pie_u32(a+0x188));
 }
}
static bool pie_trace_has_look(uintptr_t h){
 unsigned count=pie_u32(h+0x1538);uintptr_t list=pie_ptr(h+0x1530);
 if(!list||count>256)return false;
 for(unsigned i=0;i<count;i++){
  uintptr_t a=pie_ptr(list+8*(uintptr_t)i);
  if(a&&pie_is_look(pie_u32(a+0x13c)))return true;
 }
 return false;
}
static int pie_trace_pre(DK2ML_Regs *r,void *user){
 const char *name=user;unsigned id=0;uintptr_t h=0,a=0;
 r->scratch[0]=r->scratch[1]=0;
 if(!pie_trace_live())return DK2ML_CALL_ORIGINAL;
 if(!strcmp(name,"EDIT")){
  a=r->rcx;id=pie_u32(a+0x16c);h=pie_trace_find(id);
  if(!h||(!pie_is_look(pie_u32(a+0x13c))&&!pie_trace_has_look(h)))return DK2ML_CALL_ORIGINAL;
 }else{
  h=r->rcx;id=pie_trace_owner(h);
  if(!id)return DK2ML_CALL_ORIGINAL;
  if(!strcmp(name,"CREATE")){
   a=r->r8;
   if(!a||(!pie_is_look(pie_u32(a))&&!pie_trace_has_look(h)))return DK2ML_CALL_ORIGINAL;
  }else if(!strcmp(name,"DELETE")){
   a=r->rdx;
   if(!a||(!pie_is_look(pie_u32(a+0x13c))&&!pie_trace_has_look(h)))return DK2ML_CALL_ORIGINAL;
  }
 }
 unsigned seq=pie_trace_begin();if(!seq)return DK2ML_CALL_ORIGINAL;
 r->scratch[0]=seq;r->scratch[1]=id;
 pie_api->Log("PIE-TRACE %u %s pre owner=%u callerRVA=%llx arg1=%llx arg2=%llx arg3=%llx",
  seq,name,id,pie_trace_caller(r),(unsigned long long)r->rdx,(unsigned long long)r->r8,(unsigned long long)r->r9);
 if(a){
  if(!strcmp(name,"CREATE"))pie_trace_record(seq,"request",a);
  else pie_api->Log("PIE-TRACE %u %s subject id=%u type=%u target=%u flags=%08x index=%u stage=%08x",
    seq,name,pie_u32(a+0x10),pie_u32(a+0x13c),pie_u32(a+0x140),pie_u32(a+0x170),pie_u32(a+0x184),pie_u32(a+0x188));
 }
 pie_trace_snapshot(seq,"before",id);
 return DK2ML_CALL_ORIGINAL;
}
static void pie_trace_post(DK2ML_Regs *r,void *user){
 unsigned seq=(unsigned)r->scratch[0],id=(unsigned)r->scratch[1];
 if(!seq)return;
 pie_api->Log("PIE-TRACE %u %s post owner=%u result=%llx",seq,(const char*)user,id,(unsigned long long)r->rax);
 pie_trace_snapshot(seq,"after",id);
}
static int pie_trace_notify_pre(DK2ML_Regs *r,void *user){
 (void)user;r->scratch[0]=r->scratch[1]=0;
 if(!pie_trace_live())return DK2ML_CALL_ORIGINAL;
 uintptr_t h=r->rcx,client=pie_ptr(pie_image+0x1039c60);
 unsigned id=pie_u32(h+0x10);
 if(!h||!client||!id||id>=12000||pie_ptr(client+0x2e8+8*(uintptr_t)id)!=h||
    pie_ptr(pie_ptr(h)+8)!=pie_image+0xaa3b0||!pie_trace_find(id))return DK2ML_CALL_ORIGINAL;
 unsigned seq=pie_trace_begin();if(!seq)return DK2ML_CALL_ORIGINAL;
 int count=(int)DK2ML_Arg(r,4);uintptr_t actions=(uintptr_t)DK2ML_Arg(r,5);
 r->scratch[0]=seq;r->scratch[1]=id;
 pie_api->Log("PIE-TRACE %u NOTIFY pre owner=%u callerRVA=%llx first=%d points=%d actions=%d branch=%u",
   seq,id,pie_trace_caller(r),(int)r->r8,(int)r->r9,count,(unsigned)(uint8_t)DK2ML_Arg(r,6));
 if(actions&&count>0&&count<=256)for(int i=0;i<count&&i<32;i++)
  pie_trace_record(seq,"submitted",actions+84*(uintptr_t)i);
 pie_trace_snapshot(seq,"before",id);
 return DK2ML_CALL_ORIGINAL;
}
static void pie_trace_install(void){
 // Existing hooks may already have patched the entry. Validate the symbol
 // address, not the original entry bytes, before registering an observer.
 struct {const char *symbol,*name;uintptr_t rva;DK2ML_PreFn pre;} hooks[]={
  {"Human_Server::OnPlayerRequestedWaypointCreation","CREATE",0x2bce20,pie_trace_pre},
  {"ActionWP_Server::OnClientChangedAction","EDIT",0x294790,pie_trace_pre},
  {"Human_Server::OnPlayerModifedPath","PATH",0x2bf550,pie_trace_pre},
  {"Human_Client::NotifyServerOfPathModification","NOTIFY",0xb7c90,pie_trace_notify_pre}
 };
 for(unsigned i=0;i<sizeof hooks/sizeof *hooks;i++){
  void *p=pie_api->ResolveSymbol(hooks[i].symbol);
  if((uintptr_t)p!=pie_image+hooks[i].rva){pie_api->Log("PIE-TRACE %s unavailable: symbol mismatch",hooks[i].name);continue;}
  DK2ML_Status c=pie_api->CreateSafeHook(p,hooks[i].pre,pie_trace_post,(void*)hooks[i].name);
  DK2ML_Status e=c==DK2ML_OK?pie_api->EnableHook(p):c;
  pie_api->Log("PIE-TRACE %s hook create=%d enable=%d",hooks[i].name,(int)c,(int)e);
 }
 // The deletion routine is identified by the exact byte contract already
 // checked by pie_bind_deletion(), not by an ambiguous PDB name.
 if(pie_delete_waypoint){
  void *p=(void*)pie_delete_waypoint;
  DK2ML_Status c=pie_api->CreateSafeHook(p,pie_trace_pre,pie_trace_post,(void*)"DELETE");
  DK2ML_Status e=c==DK2ML_OK?pie_api->EnableHook(p):c;
  pie_api->Log("PIE-TRACE DELETE hook create=%d enable=%d",(int)c,(int)e);
 }else pie_api->Log("PIE-TRACE DELETE unavailable: deletion contract not verified");
 pie_api->Log("PIE-TRACE diagnostic active: exact 114-B, live local mission, capped at 800 operations");
}

static void pie_changed(const DK2ML_Option *o,void *u){
 (void)o;(void)u;if(pie_config[0])WritePrivateProfileStringW(L"PieTargets",L"Enabled",pie_enabled?L"1":L"0",pie_config);
}
static void pie_brightness_changed(const DK2ML_Option *o,void *u){
 (void)o;(void)u;
 if(pie_config[0])WritePrivateProfileStringW(L"PieTargets",L"FullPreviewBrightness",pie_full_brightness?L"1":L"0",pie_config);
}
static void pie_draw(void){
 r5k_settings_heading(pie_api,pie_text,"Pie Targeting",true);
 if(pie_checkbox("Pin pie points on civilians, VIPs and HVTs",&pie_enabled))pie_changed(NULL,NULL);
 if(pie_brightness_site&&pie_checkbox("Full brightness while drawing pie",&pie_full_brightness))pie_brightness_changed(NULL,NULL);
}
static void reset_module_settings(void){
 pie_enabled=pie_full_brightness=true;
 pie_changed(NULL,NULL);pie_brightness_changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule pie_settings={
 {sizeof(R5K_ResettableSettingsModule),"Pie Targeting",pie_draw},reset_module_settings
};
static bool pie_install(void){
 unsigned char original[sizeof pie_original_114_b];
 _Static_assert(sizeof pie_original==sizeof pie_original_113,"Pie patch length");
 const unsigned char *expected=pie_114_b?pie_original_114_b:pie_modern?pie_original_113:pie_original;
 size_t size=pie_114_b?sizeof pie_original_114_b:sizeof pie_original;
 if(!pie_read(pie_site,original,size)||memcmp(original,expected,size))return false;
 unsigned char jump[sizeof pie_original_114_b];memset(jump,0x90,size);
 const unsigned char prefix[]={0xff,0x25,0,0,0,0};memcpy(jump,prefix,6);
 void *bridge=pie_114_b?(void*)pie_target_bridge_114_b:pie_modern?(void*)pie_target_bridge_113:(void*)pie_target_bridge;
 memcpy(jump+6,&bridge,8);
 pie_accept=(void*)(pie_site+size);pie_reject=(void*)(pie_site+(pie_114_b?40:pie_modern?36:41));
 DWORD protection,ignored;
 if(!VirtualProtect((void*)pie_site,size,PAGE_EXECUTE_READWRITE,&protection))return false;
 memcpy((void*)pie_site,jump,size);
 VirtualProtect((void*)pie_site,size,protection,&ignored);
 FlushInstructionCache(GetCurrentProcess(),(void*)pie_site,size);return true;
}
static bool pie_install_brightness(void){
 unsigned char original[sizeof pie_brightness_original_114_b];
 const unsigned char *expected=pie_114_b?pie_brightness_original_114_b:pie_modern?pie_brightness_original_113:pie_brightness_original;
 size_t size=pie_114_b?sizeof pie_brightness_original_114_b:pie_modern?sizeof pie_brightness_original_113:sizeof pie_brightness_original;
 if(!pie_read(pie_brightness_site,original,size)||memcmp(original,expected,size))return false;
 if(pie_114_b)pie_brightness_divisor_114_b=(const float*)(pie_brightness_site+12+0x5f9e3d);
 unsigned char jump[sizeof pie_brightness_original_114_b]={0xff,0x25,0,0,0,0};
 void *bridge=pie_114_b?(void*)pie_brightness_bridge_114_b:pie_modern?(void*)pie_brightness_bridge_113:(void*)pie_brightness_bridge;
 memcpy(jump+6,&bridge,8);
 memset(jump+14,0x90,size-14);
 DWORD protection,ignored;
 if(!VirtualProtect((void*)pie_brightness_site,size,PAGE_EXECUTE_READWRITE,&protection))return false;
 pie_brightness_resume=(void*)(pie_brightness_site+size);
 memcpy((void*)pie_brightness_site,jump,size);
 VirtualProtect((void*)pie_brightness_site,size,protection,&ignored);
 FlushInstructionCache(GetCurrentProcess(),(void*)pie_brightness_site,size);
 return true;
}
static void pie_frame(const DK2ML_Event *e,void *u){
 (void)e;(void)u;static bool attempted;if(attempted)return;attempted=true;
 if(pie_brightness_site)
  pie_api->Log("Pie preview brightness: %s",pie_install_brightness()?"ready":"unavailable: native fade block changed");
 pie_installed=pie_install();pie_api->Log("Pie Targeting: %s",pie_installed?"installed; native tracking extended to visible civilians/VIPs/HVTs":"disabled: target block changed or conflicts with another mod");
}
int gameplay_pie_init(const DK2ML_API *loader,const DK2ML_PluginInfo *info){
 (void)info;pie_api=loader;
 unsigned version=loader->GetGameVersion();
 if(version!=112&&version!=113&&version!=114)return 1;
 pie_modern=version>=113;pie_114=version==114;pie_114_b=gameplay_is_114_b(loader);
 uintptr_t capture=(uintptr_t)pie_api->ResolveSymbol("GameInput::Captured_RClickDrag");
 uintptr_t human=(uintptr_t)pie_api->ResolveSymbol("Human_Client::GetType");
 if(!capture)return 1;
 pie_image=capture-(pie_modern?(pie_114_b?0x133080:pie_114?0x13b950:0x13b830):0x1349e0);
 if(human!=pie_image+(pie_modern?(pie_114_b?0xaa3b0:pie_114?0xaade0:0xaa980):0xab830))return 1;
 if(pie_modern &&
    (!loader->IsReplaying ||
     (uintptr_t)loader->ResolveSymbol("g_pGameClient")!=pie_image+(pie_114_b?0x1039c60:pie_114?0x105d400:0x105d3f0) ||
     (uintptr_t)loader->ResolveSymbol("g_pGameServer")!=pie_image+(pie_114_b?0x103bc18:pie_114?0x105f3b8:0x105f398) ||
     loader->GetFieldOffset("GameClient","m_server")!=0xfe300 ||
     loader->GetFieldOffset("GameClient::Server","netAddr")!=0x18 ||
     loader->GetFieldOffset("GameClient::Server","clientIndex")!=0x753c ||
     loader->GetFieldOffset("ActionWP_Client","m_action")!=0x1f0 ||
     loader->GetFieldOffset("sActionWP","ownerId")!=0x30 ||
     loader->GetFieldOffset("Human_Client","m_isSurrendered")!=0x332 ||
     loader->GetFieldOffset("Human_Client","m_isControlable")!=0x333))return 1;
 pie_site=capture+(pie_114_b?0x1c3:pie_modern?0x1c0:0x245);
 uintptr_t preview=(uintptr_t)pie_api->ResolveSymbol("GameRenderer::RenderPaths_HoverFOVPreview");
 pie_brightness_site=preview==pie_image+(pie_modern?(pie_114_b?0x1710d0:pie_114?0x17b530:0x17b400):0x171160)?preview+(pie_114_b?0x79f:pie_modern?0x72d:0x9dc):0;
 unsigned char original[sizeof pie_original_114_b];
 size_t size=pie_114_b?sizeof pie_original_114_b:sizeof pie_original;
 if(!pie_read(pie_site,original,size)||
    memcmp(original,pie_114_b?pie_original_114_b:pie_modern?pie_original_113:pie_original,size))return 1;
 if(pie_114_b){
  // The target ID is initialized from EBP and the accepted path overwrites
  // EDI; verify both continuations and the divisor-bearing brightness block.
  static const unsigned char tails[]={0x8b,0x7e,0x10,0xeb,0x02,0x8b,0xfd,0x44,0x8b,0x15,0xfe,0x80,0xf0,0x00};
  static const unsigned char brightness_tail[]={0xeb,0x4b};
  unsigned char tail[sizeof tails],fade[sizeof pie_brightness_original_114_b],branch[sizeof brightness_tail];
  if(!pie_read(pie_site+size,tail,sizeof tail)||memcmp(tail,tails,sizeof tail)||
     !pie_brightness_site||!pie_read(pie_brightness_site,fade,sizeof fade)||memcmp(fade,pie_brightness_original_114_b,sizeof fade)||
     !pie_read(pie_brightness_site+sizeof fade,branch,sizeof branch)||memcmp(branch,brightness_tail,sizeof branch))return 1;
 }
 pie_hidden=(void*)pie_api->ResolveSymbol("Entity_Client::IsHiddenInFog");
 pie_checkbox=(void*)pie_api->ResolveSymbol("ImGui::Checkbox");pie_text=(void*)pie_api->ResolveSymbol("ImGui::Text");
 if(!pie_hidden||!pie_checkbox||!pie_text)return 1;
 const wchar_t *dir=pie_api->GetConfigDir();
 if(dir&&dir[0]&&wcslen(dir)+wcslen(L"pie-targets.ini")<MAX_PATH){
  swprintf(pie_config,MAX_PATH,L"%lspie-targets.ini",dir);
  pie_enabled=GetPrivateProfileIntW(L"PieTargets",L"Enabled",1,pie_config)!=0;
  pie_full_brightness=GetPrivateProfileIntW(L"PieTargets",L"FullPreviewBrightness",1,pie_config)!=0;
 }
 DK2ML_Option o={0};o.structSize=sizeof o;o.type=DK2ML_OPTION_HEADER;o.label="Pie Targeting";
 if(pie_api->AddOption(&o)!=DK2ML_OK)return 1;
 o.type=DK2ML_OPTION_BOOL;o.label="Pin pie points on civilians, VIPs and HVTs";
 o.tooltip="Allow native pie/aim tracking of visible, living civilians, VIPs, surrendered enemies and HVTs. Single player. Does not change firing permissions. Applies to new pin attempts immediately.";
 o.value=&pie_enabled;o.onChange=pie_changed;
 if(pie_api->AddOption(&o)!=DK2ML_OK)return 1;
 if(pie_brightness_site){
  o.label="Full brightness while drawing pie";
  o.tooltip="Keeps the blue look/pie preview at its far-cursor brightness while dragging.";
  o.value=&pie_full_brightness;o.onChange=pie_brightness_changed;
  if(pie_api->AddOption(&o)!=DK2ML_OK)return 1;
 }
 if(pie_api->PublishInterface("Rake5000.Settings.PieTargets",R5K_SETTINGS_API_VERSION,&pie_settings)!=DK2ML_OK)return 1;
 if(pie_114_b){
  pie_bind_deletion();
  pie_api->Log("Pie evacuation deletion: %s",pie_install_evacuation()?"ready":"unavailable: see Pie Targeting:");
  pie_trace_install();
 }
 return pie_api->Subscribe(DK2ML_EVENT_FRAME,pie_frame,NULL)!=DK2ML_OK;
}
