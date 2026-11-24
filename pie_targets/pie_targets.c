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
static const DK2ML_API *pie_api;
static uintptr_t pie_image,pie_site;
static bool pie_enabled=true,pie_installed;
static uintptr_t pie_brightness_site;
static const unsigned char pie_brightness_original[]={
 0xf3,0x44,0x0f,0x5f,0xd9,                    // maxss xmm11, xmm1
 0xf3,0x44,0x0f,0x11,0x9d,0x18,0x02,0,0      // movss [rbp+0x218], xmm11
};
bool pie_full_brightness=true;
void *pie_brightness_resume;
extern void pie_brightness_bridge(void);
static wchar_t pie_config[MAX_PATH];
static bool (*pie_hidden)(void*);
static bool (*pie_checkbox)(const char*,bool*);
static void (*pie_text)(const char*,...);
void *pie_accept,*pie_reject;
extern void pie_target_bridge(void);
static bool pie_read(uintptr_t p,void *out,size_t size){SIZE_T got=0;return p&&ReadProcessMemory(GetCurrentProcess(),(void*)p,out,size,&got)&&got==size;}
static uintptr_t pie_ptr(uintptr_t p){uintptr_t v=0;pie_read(p,&v,8);return v;}
static unsigned pie_u32(uintptr_t p){unsigned v=0;pie_read(p,&v,4);return v;}
static unsigned char pie_byte(uintptr_t p){unsigned char v=0;pie_read(p,&v,1);return v;}
static bool pie_alive(uintptr_t p){float health=0;return pie_read(p+0x28,&health,4)&&health>0;}
// This is reached only after the native ray hit was verified as Human_Client.
int pie_target_allowed(uintptr_t human,uintptr_t waypoint){
 uintptr_t templ=pie_ptr(human+0x20);unsigned type=pie_u32(templ+0x100);
 bool native=type==1&&!pie_byte(templ+0x37d)&&!pie_byte(human+0x332);
 if(native||!pie_enabled)return native;
 if(!(type==1||type==2||type==3||(type==0&&pie_byte(templ+0x37d))))return false;
 if(!pie_alive(human)||!pie_hidden||pie_hidden((void*)human))return false;
 uintptr_t client=pie_ptr(pie_image+0xff0ea8),server=pie_ptr(pie_image+0xff2838);
 if(!client||!server||pie_u32(client+0x7e208)!=8||pie_u32(client+0x290)!=1||
    pie_ptr(pie_image+0x137cdb8)||pie_ptr(client+0xfe2e0+0x18))return false;
 unsigned owner_id=pie_u32(waypoint+0x220),id=pie_u32(human+0x10),index=pie_u32(client+0x10581c);
 if(!owner_id||owner_id>=12000||!id||id>=12000||id==owner_id||index>=4)return false;
 uintptr_t owner=pie_ptr(client+0x2e8+8*(uintptr_t)owner_id);
 if(!owner||pie_ptr(pie_ptr(owner)+8)!=pie_image+0xab830||!pie_alive(owner)||
    pie_u32(pie_ptr(owner+0x20)+0x100)!=0||!pie_byte(owner+0x333)||
    !(pie_u32(owner+0x32c)&(1u<<index)))return false;
 if(pie_ptr(client+0x2e8+8*(uintptr_t)id)!=human)return false;
 uintptr_t authoritative=pie_ptr(server+0x2e8+8*(uintptr_t)id);
 if(!authoritative||pie_u32(authoritative+0x10)!=id||pie_u32(authoritative+0x138)==4)return false;
 return true;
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
 unsigned char original[sizeof pie_original];
 if(!pie_read(pie_site,original,sizeof original)||memcmp(original,pie_original,sizeof original))return false;
 unsigned char jump[sizeof pie_original];memset(jump,0x90,sizeof jump);
 const unsigned char prefix[]={0xff,0x25,0,0,0,0};memcpy(jump,prefix,6);
 void *bridge=(void*)pie_target_bridge;memcpy(jump+6,&bridge,8);
 pie_accept=(void*)(pie_site+31);pie_reject=(void*)(pie_site+41);
 DWORD protection,ignored;
 if(!VirtualProtect((void*)pie_site,sizeof jump,PAGE_EXECUTE_READWRITE,&protection))return false;
 memcpy((void*)pie_site,jump,sizeof jump);
 VirtualProtect((void*)pie_site,sizeof jump,protection,&ignored);
 FlushInstructionCache(GetCurrentProcess(),(void*)pie_site,sizeof jump);return true;
}
static bool pie_install_brightness(void){
 unsigned char original[sizeof pie_brightness_original];
 if(!pie_read(pie_brightness_site,original,sizeof original)||
    memcmp(original,pie_brightness_original,sizeof original))return false;
 unsigned char jump[sizeof pie_brightness_original]={0xff,0x25,0,0,0,0};
 void *bridge=(void*)pie_brightness_bridge;memcpy(jump+6,&bridge,8);
 DWORD protection,ignored;
 if(!VirtualProtect((void*)pie_brightness_site,sizeof jump,PAGE_EXECUTE_READWRITE,&protection))return false;
 pie_brightness_resume=(void*)(pie_brightness_site+sizeof original);
 memcpy((void*)pie_brightness_site,jump,sizeof jump);
 VirtualProtect((void*)pie_brightness_site,sizeof jump,protection,&ignored);
 FlushInstructionCache(GetCurrentProcess(),(void*)pie_brightness_site,sizeof jump);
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
 uintptr_t capture=(uintptr_t)pie_api->ResolveSymbol("GameInput::Captured_RClickDrag");
 uintptr_t human=(uintptr_t)pie_api->ResolveSymbol("Human_Client::GetType");
 if(!capture||human!=capture-0x1349e0+0xab830)return 1;
 pie_image=capture-0x1349e0;pie_site=capture+0x245;
 uintptr_t preview=(uintptr_t)pie_api->ResolveSymbol("GameRenderer::RenderPaths_HoverFOVPreview");
 pie_brightness_site=preview==pie_image+0x171160?preview+0x9dc:0;
 unsigned char original[sizeof pie_original];if(!pie_read(pie_site,original,sizeof original)||memcmp(original,pie_original,sizeof original))return 1;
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
 return pie_api->Subscribe(DK2ML_EVENT_FRAME,pie_frame,NULL)!=DK2ML_OK;
}
