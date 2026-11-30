#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <stdio.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "waypoint_movement.h"

DK2ML_PLUGIN_MANIFEST(3,"Gameplay Tweaks","0.2.43-dev","Rake5000","",112);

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
// Standalone Reinforcement Overlay checks this export to avoid loading with older suites.
DK2ML_EXPORT void Rake5000GameplayTweaksWithoutOverlay(void){}

DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info){
    if(!loader||loader->apiVersion<3)return 1;
    unsigned game_version=loader->GetGameVersion();
    if(game_version!=112&&game_version!=113)return 1;
    bool preview_113=game_version==113;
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
        if(preview_113&&(initialize[i]==gameplay_hvt_init ||
                         initialize[i]==gameplay_suppression_init))continue;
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
    if(!gameplay_install_waypoint_movement(loader)){
        gameplay_friendly_fire_rollback();
        loader->Log("Gameplay Tweaks initialization failed at the waypoint movement boundary.");
        return 1;
    }
    if(preview_113){
        loader->Log("Gameplay Tweaks ready (1.13 preview): Friendly Fire Prevention, Solid Characters, Reload While Moving, Moving Throws, Pause On Contact, Pie Targeting.");
        loader->Log("Gameplay Tweaks features pending 1.13 port: NPC Control, Moving Suppression.");
    }else{
        loader->Log("Gameplay Tweaks ready: ControlHVTs, Friendly Fire Prevention, Solid Characters, Reload While Moving, Moving Suppression, Pause On Contact, Pie Targeting, Moving Throws.");
    }
    return 0;
}
