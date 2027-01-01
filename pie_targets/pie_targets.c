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
#include "../gameplay_tweaks/delete_action_waypoint.h"
#include "../gameplay_tweaks/waypoint_movement.h"
static const DK2ML_API *pie_api;
static uintptr_t pie_image,pie_site;
static bool pie_enabled=true,pie_installed;
static wchar_t pie_config[MAX_PATH];
static bool (*pie_hidden)(void*);
static bool (*pie_checkbox)(const char*,bool*);
static void (*pie_text)(const char*,...);
void *pie_accept,*pie_reject;
extern void pie_target_bridge_115(void);
void *pie_highlight_resume,*pie_highlight_skip;
extern void pie_highlight_bridge(void);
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
 uintptr_t client=pie_ptr(pie_image+(0x110ede0));
 uintptr_t server=pie_ptr(pie_image+(0x1110df8));
 bool replay=pie_api->IsReplaying()!=0;
 if(!client||!server||pie_u32(client+0x7e208)!=8||replay)return false;
 unsigned id=pie_u32(human+0x10);
 unsigned index=pie_u32(client+(0x10583c));
 if(!owner_id||owner_id>=12000||!id||id>=12000||id==owner_id||index>=4)return false;
 uintptr_t owner=pie_ptr(client+0x2e8+8*(uintptr_t)owner_id);
 if(!owner||pie_ptr(pie_ptr(owner)+8)!=pie_image+(0xb32d0)||!pie_alive(owner)||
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

// Delete evacuated NPC pins through the authoritative waypoint list.
static DeleteActionWaypoint pie_delete_waypoint;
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
static bool pie_npc_template(uintptr_t human){
 uintptr_t templ=pie_ptr(human+0x20);
 if(!templ)return false;
 unsigned type=pie_u32(templ+0x100);
 return type==2||type==3||((type==0||type==1)&&pie_byte(templ+0x37d));
}
static bool pie_rescued_npc(uintptr_t human){
 return human&&pie_ptr(pie_ptr(human)+8)==pie_image+0x2dbda0&&
        pie_u32(human+0x138)==4&&pie_npc_template(human);
}
static int pie_evacuation_pre(DK2ML_Regs *r,void *u){
 (void)u;
 if(!pie_evacuation_ready||!pie_installed)return DK2ML_CALL_ORIGINAL;
 uintptr_t target=(uintptr_t)r->rcx;
 if(!pie_rescued_npc(target))return DK2ML_CALL_ORIGINAL;
 uintptr_t client=pie_ptr(pie_image+(0x110ede0)),server=pie_ptr(pie_image+(0x1110df8));
 if(!client||!server||(pie_api->IsReplaying()!=0)||pie_u32(client+0x7e208)!=8||
    !pie_ptr(client+0x28)||!pie_ptr(server+0x28))return DK2ML_CALL_ORIGINAL;
 unsigned target_id=pie_u32(target+0x10),index=pie_u32(client+0x10583c);
 if(!target_id||target_id>=12000||index>=4||
    pie_ptr(server+0x2e8+8*(uintptr_t)target_id)!=target)return DK2ML_CALL_ORIGINAL;
 // The authoritative entity table is stable here, before native rescue cleanup.
 // Scan only locally owned troopers. Read the list anew after each deletion.
 for(unsigned id=1;id<12000;id++){
  if(id==target_id)continue;
  uintptr_t owner=pie_ptr(server+0x2e8+8*(uintptr_t)id);
  if(!owner||pie_ptr(pie_ptr(owner)+8)!=pie_image+(0x2dbda0)||
     pie_u32(owner+0x10)!=id||!pie_alive(owner)||!(pie_u32(owner+0x13c)&(1u<<index)))continue;
  uintptr_t templ=pie_ptr(owner+0x20);
  if(!templ||pie_u32(templ+0x100)!=0)continue;
  pie_delete_evacuated_looks(owner,id,target_id);
 }
 return DK2ML_CALL_ORIGINAL;
}
void gameplay_pie_rescue_115(void *human){
 DK2ML_Regs regs={0};regs.rcx=(uintptr_t)human;
 pie_evacuation_pre(&regs,NULL);
}
// Search the main list afresh after native deletion. A new pin at the
// current route cursor can be inserted ahead of the already active pie.
static uintptr_t pie_superseded_look(uintptr_t owner,uintptr_t pin,unsigned owner_id){
 unsigned count=pie_u32(owner+0x1538);
 uintptr_t list=pie_ptr(owner+0x1530),previous=0;
 if(!list||!count||count>4096)return 0;
 unsigned anchor=pie_u32(pin+0x184),cursor=pie_u32(owner+0x15c);
 bool found_pin=false;
 for(unsigned i=0;i<count;i++){
  uintptr_t action=pie_ptr(list+8*(uintptr_t)i);
  if(action==pin){
   found_pin=true;
   continue;
  }
  if(!action||!pie_is_look(pie_u32(action+0x13c))||pie_u32(action+0x16c)!=owner_id)continue;
  unsigned flags=pie_u32(action+0x170),index=pie_u32(action+0x184);
  if(!(flags&17)&&(index==anchor||((flags&2)&&anchor==cursor&&index<anchor)))previous=action;
 }
 return found_pin?previous:0;
}

static void pie_commit_pin(uintptr_t pin,uintptr_t expected_owner,unsigned target_id){
 if(!pie_enabled||!pie_installed||!pie_delete_waypoint||!pin||
    !target_id||target_id>=12000||!pie_is_look(pie_u32(pin+0x13c))||
    pie_u32(pin+0x140)!=target_id||(pie_u32(pin+0x170)&17))return;
 unsigned owner_id=pie_u32(pin+0x16c);
 if(!owner_id||owner_id>=12000||owner_id==target_id)return;
 uintptr_t client=pie_ptr(pie_image+0x110ede0),server=pie_ptr(pie_image+0x1110df8);
 if(!client||!server||pie_u32(client+0x7e208)!=8||!pie_ptr(client+0x28)||!pie_ptr(server+0x28))return;
 unsigned index=pie_u32(client+0x10583c);
 if(index>=4)return;
 uintptr_t owner=pie_ptr(server+0x2e8+8*(uintptr_t)owner_id);
 uintptr_t target=pie_ptr(server+0x2e8+8*(uintptr_t)target_id);
 if(!owner||!target||(expected_owner&&owner!=expected_owner)||
    pie_ptr(pie_ptr(owner)+8)!=pie_image+0x2dbda0||pie_ptr(pie_ptr(target)+8)!=pie_image+0x2dbda0||
    pie_u32(owner+0x10)!=owner_id||pie_u32(target+0x10)!=target_id||
    !(pie_u32(owner+0x13c)&(1u<<index))||!pie_alive(owner)||
    !pie_ptr(owner+0x20)||pie_u32(pie_ptr(owner+0x20)+0x100)!=0||
    !pie_alive(target)||pie_u32(target+0x138)==4||!pie_npc_template(target))return;
 for(unsigned n=0;n<4096;n++){
  uintptr_t previous=pie_superseded_look(owner,pin,owner_id);
  if(!previous)break;
  unsigned before=pie_u32(owner+0x1538);
  pie_delete_waypoint((void*)owner,(void*)previous);
  if(pie_u32(owner+0x1538)>=before)break;
 }
}

void gameplay_pie_created(void *owner,void *pin,unsigned target_id){
 if(owner)pie_commit_pin((uintptr_t)pin,(uintptr_t)owner,target_id);
}

static void (*pie_look_edit)(DK2ML_Regs *,bool);
void gameplay_pie_set_look_edit(void (*callback)(DK2ML_Regs *,bool)){
 pie_look_edit=callback;
}

static int pie_edit_pre(DK2ML_Regs *r,void *user){
 (void)user;
 uintptr_t pin=(uintptr_t)r->rcx;
 r->scratch[0]=pin;
 if(pie_look_edit)pie_look_edit(r,true);
 r->scratch[1]=pie_is_look(pie_u32(pin+0x13c))?pie_u32(pin+0x140):0;
 return DK2ML_CALL_ORIGINAL;
}

static void pie_edit_post(DK2ML_Regs *r,void *user){
 (void)user;
 uintptr_t pin=(uintptr_t)r->scratch[0];
 unsigned target_id=pie_u32(pin+0x140);
 if(target_id!=r->scratch[1])pie_commit_pin(pin,0,target_id);
 if(pie_look_edit)pie_look_edit(r,false);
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
 bool valid=pie_diag_symbol("Human_Server::GetType",pie_api->ResolveSymbol("Human_Server::GetType"),0x2dbda0);
 valid=pie_diag_field("Human_Server","m_actionWaypoints",0x1528)&&valid;
 valid=pie_diag_field("ActionWP_Server","m_action",0x13c)&&valid;
 valid=pie_diag_field("sActionWP","type",0)&&valid;
 valid=pie_diag_field("sActionWP","targetId",4)&&valid;
 valid=pie_diag_field("sActionWP","ownerId",0x30)&&valid;
 valid=pie_diag_field("sActionWP","flags",0x34)&&valid;
 uintptr_t address=pie_image+DELETE_ACTION_WAYPOINT_RVA;
 valid=(pie_diag_bytes(address,delete_action_waypoint_entry,sizeof delete_action_waypoint_entry))&&valid;
 if(valid)pie_delete_waypoint=(DeleteActionWaypoint)address;
 return valid;
}
static bool pie_bind_pin_edits(void){
 void *edit=pie_api->ResolveSymbol("ActionWP_Server::OnClientChangedAction");
 static const unsigned char entry[]={0x48,0x8b,0xc4,0x55,0x53,0x41,0x56,0x48,0x8d,0x68,0xa1,0x48,0x81,0xec,0x90,0,0};
 return pie_diag_symbol("ActionWP_Server::OnClientChangedAction",edit,0x2ca730)&&
        pie_diag_bytes((uintptr_t)edit,entry,sizeof entry)&&
        pie_api->CreateSafeHook(edit,pie_edit_pre,pie_edit_post,NULL)==DK2ML_OK&&
        pie_api->EnableHook(edit)==DK2ML_OK;
}
static void pie_changed(const DK2ML_Option *o,void *u){
 (void)o;(void)u;if(pie_config[0])WritePrivateProfileStringW(L"PieTargets",L"Enabled",pie_enabled?L"1":L"0",pie_config);
}
static void pie_draw(void){
 r5k_settings_heading(pie_api,pie_text,"Pie Targeting",true);
 if(pie_checkbox("Pin pie points on civilians, VIPs and HVTs",&pie_enabled))pie_changed(NULL,NULL);
}
static void reset_module_settings(void){
 pie_enabled=true;
 pie_changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule pie_settings={
 {sizeof(R5K_ResettableSettingsModule),"Pie Targeting",pie_draw},reset_module_settings
};
static bool pie_install_bridge(uintptr_t site,const unsigned char *expected,size_t size,void (*bridge)(void)){
 unsigned char original[sizeof pie_original_115],jump[sizeof pie_original_115];
 const unsigned char prefix[]={0xff,0x25,0,0,0,0};
 if(size<sizeof prefix+sizeof bridge||size>sizeof original||
    !pie_read(site,original,size)||memcmp(original,expected,size))return false;
 memset(jump,0x90,size);
 memcpy(jump,prefix,sizeof prefix);
 memcpy(jump+sizeof prefix,&bridge,sizeof bridge);
 DWORD protection,ignored;
 if(!VirtualProtect((void*)site,size,PAGE_EXECUTE_READWRITE,&protection))return false;
 memcpy((void*)site,jump,size);
 VirtualProtect((void*)site,size,protection,&ignored);
 FlushInstructionCache(GetCurrentProcess(),(void*)site,size);
 return true;
}
static bool pie_install(void){
 pie_accept=(void*)(pie_site+sizeof pie_original_115);
 pie_reject=(void*)(pie_site+42);
 return pie_install_bridge(pie_site,pie_original_115,sizeof pie_original_115,pie_target_bridge_115);
}
static bool pie_install_highlight(void){
 // BatchHighlightedObjects applies a pulsing overlay to a waypoint's target.
 // Skip only look actions in this render loop. The waypoint keeps its target ID.
 uintptr_t renderer=(uintptr_t)pie_api->ResolveSymbol("GameRenderer::BatchHighlightedObjects");
 if(renderer!=pie_image+0x1661b0)return false;
 uintptr_t site=renderer+0x6e0,skip=renderer+0xba7;
 static const unsigned char original[]={
  0xf6,0x83,0x24,0x02,0x00,0x00,0x01, // test waypoint flags
  0x0f,0x85,0xba,0x04,0x00,0x00,      // continue with next waypoint
  0x48,0x8d,0x8b,0xf0,0x01,0x00,0x00  // lea rcx, waypoint action
 };
 static const unsigned char resume_bytes[]={0x83,0x39,0x00,0x75,0x0d};
 static const unsigned char skip_bytes[]={0x48,0x8b,0x83,0xd8,0x01,0x00,0x00};
 uintptr_t resume=site+sizeof original;
 if(!pie_diag_bytes(resume,resume_bytes,sizeof resume_bytes)||
    !pie_diag_bytes(skip,skip_bytes,sizeof skip_bytes))return false;
 pie_highlight_resume=(void*)resume;
 pie_highlight_skip=(void*)skip;
 return pie_install_bridge(site,original,sizeof original,pie_highlight_bridge);
}
static void pie_frame(const DK2ML_Event *e,void *u){
 (void)e;(void)u;static bool attempted;if(attempted)return;attempted=true;
 pie_installed=pie_install();
 if(!pie_installed)pie_api->Log("Pie Targeting disabled: target block changed or conflicts with another mod.");
 if(!pie_install_highlight())pie_api->Log("Pie target overlay removal unavailable: renderer block changed or conflicts with another mod.");
}
int gameplay_pie_init(const DK2ML_API *loader,DK2ML_PreFn deletion_trace){
 pie_api=loader;
 if(!gameplay_is_115(loader))return 1;
 uintptr_t capture=(uintptr_t)pie_api->ResolveSymbol("GameInput::Captured_RClickDrag");
 uintptr_t human=(uintptr_t)pie_api->ResolveSymbol("Human_Client::GetType");
 if(!capture)return 1;
 pie_image=capture-(0x148850);
 if(human!=pie_image+(0xb32d0))return 1;
 if(
    (!loader->IsReplaying ||
     (uintptr_t)loader->ResolveSymbol("g_pGameClient")!=pie_image+(0x110ede0) ||
     (uintptr_t)loader->ResolveSymbol("g_pGameServer")!=pie_image+(0x1110df8) ||
     loader->GetFieldOffset("GameClient","m_server")!=0xfe300 ||
     loader->GetFieldOffset("GameClient::Server","clientIndex")!=0x753c ||
     loader->GetFieldOffset("ActionWP_Client","m_action")!=0x1f0 ||
     loader->GetFieldOffset("sActionWP","ownerId")!=0x30 ||
     loader->GetFieldOffset("Human_Client","m_isSurrendered")!=0x332 ||
     loader->GetFieldOffset("Human_Client","m_isControlable")!=0x333))return 1;
 pie_site=capture+(0x1f6);
 unsigned char original[sizeof pie_original_115];
 size_t size=sizeof pie_original_115;
 if(!pie_read(pie_site,original,size)||
    memcmp(original,pie_original_115,size))return 1;
 {
  // Verified 116 predicate retains RSI/RBX and R14D/EDI. It ends at
  // 148a68; QOL capture begins downstream at 148a9f.
  static const unsigned char prefix[]={0x48,0x8b,0x40,0x08,0xff,0x15,0xeb,0x14,0x63,0x00,0x48,0x3b,0x05,0x1c,0xe9,0xfc,0x00,0x75,0x27};
  static const unsigned char tails[]={0x8b,0x7e,0x10,0xeb,0x03,0x41,0x8b,0xfe};
  if(!pie_diag_bytes(pie_site-sizeof prefix,prefix,sizeof prefix)||
     !pie_diag_bytes(pie_site+size,tails,sizeof tails))return 1;
 }

 pie_hidden=(void*)pie_api->ResolveSymbol("Entity_Client::IsHiddenInFog");
 pie_checkbox=(void*)pie_api->ResolveSymbol("ImGui::Checkbox");pie_text=(void*)pie_api->ResolveSymbol("ImGui::Text");
 if(!pie_hidden||!pie_checkbox||!pie_text)return 1;
 const wchar_t *dir=pie_api->GetConfigDir();
 if(dir&&dir[0]&&wcslen(dir)+wcslen(L"pie-targets.ini")<MAX_PATH){
  swprintf(pie_config,MAX_PATH,L"%lspie-targets.ini",dir);
  pie_enabled=GetPrivateProfileIntW(L"PieTargets",L"Enabled",1,pie_config)!=0;
 }
 DK2ML_Option o={0};o.structSize=sizeof o;o.type=DK2ML_OPTION_HEADER;o.label="Pie Targeting";
 if(pie_api->AddOption(&o)!=DK2ML_OK)return 1;
 o.type=DK2ML_OPTION_BOOL;o.label="Pin pie points on civilians, VIPs and HVTs";
 o.tooltip="Allow troopers to keep their attention on civilians, VIPs, surrendered enemies and HVTs as they move, without changing firing permissions.";
 o.value=&pie_enabled;o.onChange=pie_changed;
 if(pie_api->AddOption(&o)!=DK2ML_OK)return 1;
 if(pie_api->PublishInterface("Rake5000.Settings.PieTargets",R5K_SETTINGS_API_VERSION,&pie_settings)!=DK2ML_OK)return 1;
 pie_evacuation_ready=pie_bind_deletion();
 if(!pie_evacuation_ready)pie_api->Log("Pie evacuation deletion: native binding unavailable.");
 if(!pie_evacuation_ready||!pie_bind_pin_edits())
  pie_api->Log("Pie Targeting: replacement on pin edits unavailable.");
 if(deletion_trace){
  // The trace detours the same entry point used by both deletion paths.
  // Bind the original entry before Modloader replaces its prologue.
  void *entry=(void*)pie_delete_waypoint;
  bool ready=pie_evacuation_ready&&
             pie_api->CreateSafeHook(entry,deletion_trace,NULL,NULL)==DK2ML_OK&&
             pie_api->EnableHook(entry)==DK2ML_OK;
  pie_api->Log("PIE-LIFECYCLE 116 diagnostics: delete=%s",ready?"ready":"unavailable");
 }
 return pie_api->Subscribe(DK2ML_EVENT_FRAME,pie_frame,NULL)!=DK2ML_OK;
}
