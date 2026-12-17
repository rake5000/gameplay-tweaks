#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include <string.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "waypoint_movement.h"
#define GT_CAPTURE_BRIDGE 1
#include "hotkeys.h"
#include "../enemy_autopause/sdk/include/rake_hotkey_capture.h"

static bool gt_capture_swallowed[256];
static int gameplay_capture_active(void) {
    return gt_active_capture&&gt_active_capture->capturing;
}
static void gameplay_capture_cancel(void) {
    if(gt_active_capture)gt_active_capture->capturing=false;
}
static int gameplay_capture_message(unsigned message,unsigned key) {
    if(message==WM_KILLFOCUS){
        gameplay_capture_cancel();
        memset(gt_capture_swallowed,0,sizeof gt_capture_swallowed);
        return 0;
    }
    bool down=message==WM_KEYDOWN||message==WM_SYSKEYDOWN;
    bool up=message==WM_KEYUP||message==WM_SYSKEYUP;
    if((!down&&!up)||key>=256)return 0;
    if(gt_capture_swallowed[key]){
        if(up)gt_capture_swallowed[key]=false;
        return 1;
    }
    if(!gameplay_capture_active())return 0;
    GT_Hotkey *h=gt_active_capture;
    if(!h->ui_api||!h->ui_api->IsGameFocused()||!h->ui_api->IsGameMenuOpen()){
        gameplay_capture_cancel();return 0;
    }
    if(up)return 1;
    gt_capture_swallowed[key]=true;
    int mods=((GetKeyState(VK_CONTROL)&0x8000)?GT_CTRL:0)|
             ((GetKeyState(VK_SHIFT)&0x8000)?GT_SHIFT:0)|
             ((GetKeyState(VK_MENU)&0x8000)?GT_ALT:0);
    gt_capture_key(h,(int)key,mods,gt_win_down());
    return 1;
}
static const R5K_HotkeyCapture gameplay_capture_interface={
    sizeof(R5K_HotkeyCapture),gameplay_capture_active,gameplay_capture_message,gameplay_capture_cancel
};

DK2ML_PLUGIN_MANIFEST(3,"Rake5000 Gameplay Tweaks","0.5.10-dev","Rake5000","",115);

// Persistent per-feature API copies preserve the legacy configuration namespace.
// Do not merge translation units: their private state intentionally stays isolated.
static DK2ML_API feature_api[6];
static wchar_t feature_config[6][MAX_PATH];
static const wchar_t *config_hvt(void){return feature_config[0];}
extern int gameplay_hvt_init(const DK2ML_API *,const DK2ML_PluginInfo *);
static const wchar_t *config_friendly_fire(void){return feature_config[1];}
extern int gameplay_friendly_fire_init(const DK2ML_API *,const DK2ML_PluginInfo *);
static const wchar_t *config_solid(void){return feature_config[2];}
extern int gameplay_solid_init(const DK2ML_API *,const DK2ML_PluginInfo *);
static const wchar_t *config_reload(void){return feature_config[3];}
extern int gameplay_reload_init(const DK2ML_API *,const DK2ML_PluginInfo *);
static const wchar_t *config_suppression(void){return feature_config[4];}
extern int gameplay_suppression_init(const DK2ML_API *,const DK2ML_PluginInfo *);
static const wchar_t *config_contact(void){return feature_config[5];}
extern int gameplay_contact_init(const DK2ML_API *,const DK2ML_PluginInfo *);
extern void gameplay_friendly_fire_rollback(void);
extern int gameplay_moving_throws_add_option(const DK2ML_API *);
extern int gameplay_moving_throws_init(const DK2ML_API *);
extern int gameplay_pie_init(const DK2ML_API *,const DK2ML_PluginInfo *);
extern void gameplay_hvt_set_pie_rescue_115(void (*)(void *));
extern void gameplay_pie_rescue_115(void *);
// Standalone Reinforcement Overlay checks this export to avoid loading with older suites.
DK2ML_EXPORT void Rake5000GameplayTweaksWithoutOverlay(void){}

DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info){
    if(!loader||loader->apiVersion<3)return 1;
    unsigned game_version=loader->GetGameVersion();
    if(game_version!=112&&game_version!=113&&game_version!=114&&game_version!=115)return 1;
    if(game_version==115&&!gameplay_is_115(loader))return 1;
    const wchar_t *legacy[]={L"Rake5000ControlHVTs",L"Rake5000FriendlyFirePrevention",L"Rake5000SolidCharacters",L"Rake5000ReloadWhileMoving",L"Rake5000MovingSuppression",L"Rake5000PauseOnContact"};
    // Refuse before installing hooks if a legacy copy is already loaded.
    for(unsigned i=0;i<6;i++){
        wchar_t dll[80];swprintf(dll,80,L"%ls.dll",legacy[i]);
        if(GetModuleHandleW(dll)){
            loader->Log("Gameplay Tweaks refused: legacy plugin %ls is also loaded. Remove duplicate installation.",dll);
            return 1;
        }
        // Also reject a sibling that would otherwise load later in discovery order.
        if(info&&info->pluginDir&&wcslen(info->pluginDir)+wcslen(dll)<MAX_PATH){
            wchar_t sibling[MAX_PATH];swprintf(sibling,MAX_PATH,L"%ls%ls",info->pluginDir,dll);
            if(GetFileAttributesW(sibling)!=INVALID_FILE_ATTRIBUTES){
                loader->Log("Gameplay Tweaks refused: legacy sibling %ls must be retired before activation.",dll);
                return 1;
            }
        }
    }
    const wchar_t *directory=loader->GetConfigDir();
    if(!directory||!directory[0]||wcslen(directory)>=MAX_PATH)return 1;
    wchar_t parent[MAX_PATH];wcscpy(parent,directory);
    size_t length=wcslen(parent);
    while(length&&(parent[length-1]==L'\\'||parent[length-1]==L'/'))parent[--length]=0;
    while(length&&parent[length-1]!=L'\\'&&parent[length-1]!=L'/')parent[--length]=0;
    if(!length)return 1;
    const wchar_t *(*get_config[])(void)={config_hvt,config_friendly_fire,config_solid,config_reload,config_suppression,config_contact};
    DK2ML_PluginInitFn initialize[]={gameplay_hvt_init,gameplay_friendly_fire_init,gameplay_solid_init,gameplay_reload_init,gameplay_suppression_init,gameplay_contact_init};
    // Complete all path preparation before any feature registers hooks.
    for(unsigned i=0;i<6;i++){
        if(wcslen(parent)+wcslen(legacy[i])+2>=MAX_PATH)return 1;
        swprintf(feature_config[i],MAX_PATH,L"%ls%ls\\",parent,legacy[i]);
        if(!CreateDirectoryW(feature_config[i],NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 1;
        feature_api[i]=*loader;feature_api[i].GetConfigDir=get_config[i];
    }
    for(unsigned i=0;i<6;i++){
        if(initialize[i](&feature_api[i],info) ||
           (initialize[i]==gameplay_reload_init && gameplay_moving_throws_add_option(loader))){
            gameplay_friendly_fire_rollback();
            loader->Log("Gameplay Tweaks initialization failed in %ls; loader must deactivate this plugin's hooks.",legacy[i]);
            return 1;
        }
    }

    if(gameplay_pie_init(loader,info)||gameplay_moving_throws_init(loader)){
        gameplay_friendly_fire_rollback();
        return 1;
    }
    if(game_version==115)gameplay_hvt_set_pie_rescue_115(gameplay_pie_rescue_115);
    if(!gameplay_install_waypoint_movement(loader)){
        gameplay_friendly_fire_rollback();
        loader->Log("Gameplay Tweaks initialization failed at the waypoint movement boundary.");
        return 1;
    }
    if(loader->PublishInterface&&loader->PublishInterface(R5K_HOTKEY_CAPTURE_INTERFACE,1,&gameplay_capture_interface)!=DK2ML_OK)
        loader->Log("Gameplay Tweaks: shared hotkey capture interface unavailable.");
    loader->Log("Gameplay Tweaks ready (%u): NPC Control, Friendly Fire Prevention, Solid Characters, Reload While Moving, Moving Suppression, Pause On Contact, Pie Targeting, Moving Throws.",game_version);
    return 0;
}
