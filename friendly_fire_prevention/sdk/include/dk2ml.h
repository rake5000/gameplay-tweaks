/* ABI-compatible subset of DK2 ModLoader API v3, for this plugin only.
 * Based on https://github.com/gabrweu/doorkickers-modloader/include/dk2ml.h
 * Original project is MIT licensed. Prefer the full upstream header for new development.
 * ONLY fields through PublishInterface are declared; extension must preserve prefix.
 */
#ifndef R5K_MINI_DK2ML_H
#define R5K_MINI_DK2ML_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#define DK2ML_API_VERSION 3
typedef enum DK2ML_Status { DK2ML_OK=0, DK2ML_ERROR=1 } DK2ML_Status;
typedef struct DK2ML_Xmm { uint64_t lo,hi; } DK2ML_Xmm;
typedef struct DK2ML_Regs {
    uint64_t rax,rbx,rcx,rdx,rsi,rdi,rbp,r8,r9,r10,r11,r12,r13,r14,r15,rflags;
    DK2ML_Xmm xmm[16];
    uint64_t *stack;
    uint64_t scratch[4];
} DK2ML_Regs;
#define DK2ML_CALL_ORIGINAL 0
#define DK2ML_SKIP_ORIGINAL 1
typedef int (*DK2ML_PreFn)(DK2ML_Regs*,void*);
typedef void (*DK2ML_PostFn)(DK2ML_Regs*,void*);
typedef enum DK2ML_OptionType {
    DK2ML_OPTION_HEADER=0, DK2ML_OPTION_BOOL=1, DK2ML_OPTION_FLOAT=2,
    DK2ML_OPTION_INT=3, DK2ML_OPTION_CHOICE=4, DK2ML_OPTION_KEY=5, DK2ML_OPTION_BUTTON=6
} DK2ML_OptionType;
typedef struct DK2ML_Option {
    uint32_t structSize;
    DK2ML_OptionType type;
    const char* label;
    const char* tooltip;
    void* value;
    float min,max;
    const char* format;
    const char* const* choices;
    int choiceCount;
    void (*onChange)(const struct DK2ML_Option*,void*);
    void* user;
} DK2ML_Option;
typedef enum DK2ML_EventType {
    DK2ML_EVENT_FRAME=1,DK2ML_EVENT_GUI_LOADED=2,DK2ML_EVENT_STATE_CHANGED=3,
    DK2ML_EVENT_MAP_LOADED=4,DK2ML_EVENT_PLUGINS_LOADED=5,DK2ML_EVENT_GUI_EVENT=6,DK2ML_EVENT_WINDOW_RESIZED=7
} DK2ML_EventType;
typedef struct DK2ML_Event {
    uint32_t structSize;
    DK2ML_EventType type;
    void *gameClient;
    int64_t oldState,newState;
    uint32_t guiEventId;
    const void *guiEventParams;
    int32_t width,height;
} DK2ML_Event;
typedef void (*DK2ML_EventFn)(const DK2ML_Event*,void*);
typedef void (*DK2ML_TaskFn)(void*);
typedef struct DK2ML_API {
    uint32_t apiVersion,structSize;
    void* (*ResolveSymbol)(const char*);
    int32_t (*GetFieldOffset)(const char*,const char*);
    uint32_t (*GetTypeSize)(const char*);
    DK2ML_Status (*GetEnumValue)(const char*,const char*,int64_t*);
    DK2ML_Status (*CreateSafeHook)(void*,DK2ML_PreFn,DK2ML_PostFn,void*);
    DK2ML_Status (*EnableHook)(void*);
    DK2ML_Status (*DisableHook)(void*);
    void (*Log)(const char*,...);
    const wchar_t* (*GetGameDir)(void);
    const wchar_t* (*GetConfigDir)(void);
    int (*IsGameFocused)(void);
    int64_t (*GetGameState)(void);
    uint32_t (*GetGameVersion)(void);
    void* (*GetGameWindow)(void);
    DK2ML_Status (*AddOption)(const DK2ML_Option*);
    DK2ML_Status (*Subscribe)(DK2ML_EventType,DK2ML_EventFn,void*);
    DK2ML_Status (*SubscribeGuiEvent)(uint32_t,DK2ML_EventFn,void*);
    DK2ML_Status (*PublishInterface)(const char*,uint32_t,const void*);
} DK2ML_API;
typedef struct DK2ML_PluginInfo {
    const wchar_t* pluginPath;
    const wchar_t* pluginDir;
    const wchar_t* modDir;
} DK2ML_PluginInfo;
typedef struct DK2ML_Manifest {
    uint32_t structSize,minApiVersion;
    char name[64],version[32],author[64],url[160];
    uint32_t gameVersion;
} DK2ML_Manifest;
#define DK2ML_EXPORT __declspec(dllexport)
#define DK2ML_PLUGIN_MANIFEST(api,name,version,author,url,game) \
    DK2ML_EXPORT const DK2ML_Manifest DK2ML_PluginManifest={sizeof(DK2ML_Manifest),api,name,version,author,url,game}
#endif
