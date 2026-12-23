#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "waypoint_movement.h"


bool gameplay_is_115(const DK2ML_API *api) {
    if (!api || !api->GetGameVersion || api->GetGameVersion()!=116 || !api->ResolveSymbol) return false;
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if (camera<0x1a67e0) return false;
    uintptr_t base=camera-0x1a67e0;
    if ((uintptr_t)api->ResolveSymbol("g_pGameClient")!=base+0x110ede0 ||
        (uintptr_t)api->ResolveSymbol("g_pGameServer")!=base+0x1110df8 ||
        (uintptr_t)api->ResolveSymbol("g_pGameInput")!=base+0x10e4870) return false;
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS64 nt; SIZE_T got=0;
    return ReadProcessMemory(GetCurrentProcess(),(void*)base,&dos,sizeof dos,&got) &&
        got==sizeof dos && dos.e_magic==IMAGE_DOS_SIGNATURE && dos.e_lfanew>0 && dos.e_lfanew<4096 &&
        ReadProcessMemory(GetCurrentProcess(),(void*)(base+dos.e_lfanew),&nt,sizeof nt,&got) &&
        got==sizeof nt && nt.Signature==IMAGE_NT_SIGNATURE && nt.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
        nt.FileHeader.TimeDateStamp==0x6b2bada8 && nt.OptionalHeader.SizeOfImage==0x1586000;
}

enum { FEATURE_COUNT = 2, MAX_MOVEMENT_DEPTH = 64 };
static struct {
    DK2ML_PreFn pre;
    DK2ML_PostFn post;
} callbacks[FEATURE_COUNT];
static unsigned callback_count;

static _Thread_local struct {
    unsigned depth;
    uint64_t scratch[MAX_MOVEMENT_DEPTH][FEATURE_COUNT][4];
} movement;

void waypoint_movement_enter(uintptr_t actor) {
    unsigned depth = movement.depth++;
    if (depth >= MAX_MOVEMENT_DEPTH) return;
    for (unsigned i = 0; i < callback_count; ++i) {
        DK2ML_Regs regs = {.rcx = actor};
        callbacks[i].pre(&regs, NULL);
        memcpy(movement.scratch[depth][i], regs.scratch, sizeof regs.scratch);
    }
}

void waypoint_movement_leave(uintptr_t actor) {
    if (!movement.depth) return;
    unsigned depth = --movement.depth;
    if (depth >= MAX_MOVEMENT_DEPTH) return;
    for (unsigned i = callback_count; i > 0; --i) {
        DK2ML_Regs regs = {.rcx = actor};
        memcpy(regs.scratch, movement.scratch[depth][i - 1], sizeof regs.scratch);
        callbacks[i - 1].post(&regs, NULL);
    }
}

/* The outlined call brackets both callbacks with independent scratch. */
static int outlined_move_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=regs->rcx;
    waypoint_movement_enter(regs->rcx);
    return DK2ML_CALL_ORIGINAL;
}
static void outlined_move_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    waypoint_movement_leave(regs->scratch[0]);
}

bool gameplay_hook_waypoint_movement(const DK2ML_API *api, DK2ML_PreFn pre, DK2ML_PostFn post) {
    if(api->GetGameVersion()!=116||callback_count==FEATURE_COUNT)return false;
    callbacks[callback_count].pre = pre;
    callbacks[callback_count++].post = post;
    return true;
}

static bool read_bytes(const void *address, void *buffer, size_t length) {
    SIZE_T bytes = 0;
    return ReadProcessMemory(GetCurrentProcess(), address, buffer, length, &bytes) && bytes == length;
}


bool gameplay_install_waypoint_movement(const DK2ML_API *api) {
    if(api->GetGameVersion()!=116)return false;
    if(!callback_count)return true;
    if(!gameplay_is_115(api))return false;
    uintptr_t base=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-0x1a67e0;
    void *target=api->ResolveSymbol("Human_Server::UpdateWaypointsMove");
    void *update=api->ResolveSymbol("Human_Server::Update");
    void *orient=api->ResolveSymbol("Human_Server::UpdateOrientationOnWaypoints");
    static const unsigned char entry[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x48,0x8d,0x6c,0x24,0xc0};
    static const unsigned char move_call[]={0xe8,0x02,0x21,0x00,0x00};
    static const unsigned char orient_call[]={0xe8,0x3a,0x2f,0x00,0x00};
    unsigned char bytes[sizeof entry];
    if((uintptr_t)target!=base+0x2e40e0 || (uintptr_t)update!=base+0x2e1b20 ||
       (uintptr_t)orient!=base+0x2e4f20 ||
       !read_bytes(target,bytes,sizeof entry)||memcmp(bytes,entry,sizeof entry)||
       !read_bytes((void*)(base+0x2e1fd9),bytes,sizeof move_call)||memcmp(bytes,move_call,sizeof move_call)||
       !read_bytes((void*)(base+0x2e1fe1),bytes,sizeof orient_call)||memcmp(bytes,orient_call,sizeof orient_call))return false;
    return api->CreateSafeHook(target,outlined_move_pre,outlined_move_post,NULL)==DK2ML_OK &&
           api->EnableHook(target)==DK2ML_OK;
}
