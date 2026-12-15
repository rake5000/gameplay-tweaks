#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include "waypoint_movement.h"

bool gameplay_is_114_b(const DK2ML_API *api) {
    if (!api || !api->GetGameVersion || api->GetGameVersion()!=114 || !api->ResolveSymbol) return false;
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if (camera<0x187f60) return false;
    uintptr_t base=camera-0x187f60;
    if ((uintptr_t)api->ResolveSymbol("g_pGameClient")!=base+0x1039c60 ||
        (uintptr_t)api->ResolveSymbol("g_pGameServer")!=base+0x103bc18 ||
        (uintptr_t)api->ResolveSymbol("g_pGameInput")!=base+0x100f700) return false;
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS64 nt; SIZE_T got=0;
    return ReadProcessMemory(GetCurrentProcess(),(void*)base,&dos,sizeof dos,&got) &&
        got==sizeof dos && dos.e_magic==IMAGE_DOS_SIGNATURE && dos.e_lfanew>0 && dos.e_lfanew<4096 &&
        ReadProcessMemory(GetCurrentProcess(),(void*)(base+dos.e_lfanew),&nt,sizeof nt,&got) &&
        got==sizeof nt && nt.Signature==IMAGE_NT_SIGNATURE && nt.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
        nt.FileHeader.TimeDateStamp==0x6b0fe9fc && nt.OptionalHeader.SizeOfImage==0x14a5000;
}

bool gameplay_is_115(const DK2ML_API *api) {
    if (!api || !api->GetGameVersion || api->GetGameVersion()!=115 || !api->ResolveSymbol) return false;
    uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if (camera<0x19ed10) return false;
    uintptr_t base=camera-0x19ed10;
    if ((uintptr_t)api->ResolveSymbol("g_pGameClient")!=base+0x10ec2b0 ||
        (uintptr_t)api->ResolveSymbol("g_pGameServer")!=base+0x10ee298 ||
        (uintptr_t)api->ResolveSymbol("g_pGameInput")!=base+0x10c1d40) return false;
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS64 nt; SIZE_T got=0;
    return ReadProcessMemory(GetCurrentProcess(),(void*)base,&dos,sizeof dos,&got) &&
        got==sizeof dos && dos.e_magic==IMAGE_DOS_SIGNATURE && dos.e_lfanew>0 && dos.e_lfanew<4096 &&
        ReadProcessMemory(GetCurrentProcess(),(void*)(base+dos.e_lfanew),&nt,sizeof nt,&got) &&
        got==sizeof nt && nt.Signature==IMAGE_NT_SIGNATURE && nt.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
        nt.FileHeader.TimeDateStamp==0x6b212e63 && nt.OptionalHeader.SizeOfImage==0x155d000;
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

void *waypoint_movement_enter_resume;
void *waypoint_movement_leave_resume;
const float *waypoint_movement_constant;
extern void waypoint_movement_enter_bridge(void);
extern void waypoint_movement_leave_bridge(void);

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

/* 114-B outlines the native movement calculation again. One safe hook
   brackets both callbacks in the same order as the inline 113/114-A bridge. */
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
    unsigned version = api->GetGameVersion();
    if (version == 112) {
        void *target = api->ResolveSymbol("Human_Server::UpdateWaypointsMove");
        uintptr_t camera = (uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
        return target && camera && (uintptr_t)target == camera - 0x187f70 + 0x298580 &&
               api->CreateSafeHook(target, pre, post, NULL) == DK2ML_OK &&
               api->EnableHook(target) == DK2ML_OK;
    }
    if ((version != 113 && version != 114 && version != 115) || callback_count == FEATURE_COUNT) return false;
    callbacks[callback_count].pre = pre;
    callbacks[callback_count++].post = post;
    return true;
}

/* The installed 1.13 executable inlines movement in Human_Server::Update.
   Both incoming edges enter through the first block. Every movement path
   joins the second block before the later waypoint orientation work. */
enum { UPDATE_RVA = 0x2bdb40, ENTER_RVA = 0x2bdf3b, LEAVE_RVA = 0x2be828 };
static const unsigned char enter_original[] = {
    0x81,0xa7,0xfc,0x01,0,0,0x7f,0xff,0xff,0xff, // and [rdi+1fc], -129
    0x44,0x8b,0xb7,0xfc,0x01,0,0,                 // mov r14d, [rdi+1fc]
};
static const unsigned char leave_original[] = {
    0x8b,0x87,0x80,0x01,0,0,                       // mov eax, [rdi+180]
    0xf3,0x44,0x0f,0x10,0x3d,0xd9,0x0f,0x4d,0,   // movss xmm15, [rip+4d0fd9]
};

static const unsigned char leave_original_114[] = {
    0x8b,0x87,0x80,0x01,0,0,
    0xf3,0x44,0x0f,0x10,0x3d,0x79,0x09,0x4d,0
};
static bool read_bytes(const void *address, void *buffer, size_t length) {
    SIZE_T bytes = 0;
    return ReadProcessMemory(GetCurrentProcess(), address, buffer, length, &bytes) && bytes == length;
}

static void write_jump(void *site, size_t length, void (*bridge)(void)) {
    static const unsigned char indirect_jump[] = {0xff,0x25,0,0,0,0};
    unsigned char patch[sizeof enter_original];
    memset(patch, 0x90, length);
    memcpy(patch, indirect_jump, sizeof indirect_jump);
    memcpy(patch + sizeof indirect_jump, &bridge, sizeof bridge);
    memcpy(site, patch, length);
}

bool gameplay_install_waypoint_movement(const DK2ML_API *api) {
    unsigned version=api->GetGameVersion();
    if (version == 112 || !callback_count) return true;
    if(version!=113&&version!=114&&version!=115)return false;
    if(version==115) {
        if(!gameplay_is_115(api))return false;
        uintptr_t base=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-0x19ed10;
        void *target=api->ResolveSymbol("Human_Server::UpdateWaypointsMove");
        void *update=api->ResolveSymbol("Human_Server::Update");
        void *orient=api->ResolveSymbol("Human_Server::UpdateOrientationOnWaypoints");
        static const unsigned char entry[]={0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x48,0x8d,0x6c,0x24,0xe0};
        static const unsigned char move_call[]={0xe8,0xa2,0x20,0,0};
        static const unsigned char orient_call[]={0xe8,0xba,0x2e,0,0};
        unsigned char bytes[sizeof entry];
        if((uintptr_t)target!=base+0x2d61d0 || (uintptr_t)update!=base+0x2d3cc0 ||
           (uintptr_t)orient!=base+0x2d6ff0 ||
           !read_bytes(target,bytes,sizeof entry)||memcmp(bytes,entry,sizeof entry)||
           !read_bytes((void*)(base+0x2d4129),bytes,sizeof move_call)||memcmp(bytes,move_call,sizeof move_call)||
           !read_bytes((void*)(base+0x2d4131),bytes,sizeof orient_call)||memcmp(bytes,orient_call,sizeof orient_call))return false;
        return api->CreateSafeHook(target,outlined_move_pre,outlined_move_post,NULL)==DK2ML_OK &&
               api->EnableHook(target)==DK2ML_OK;
    }
    if(gameplay_is_114_b(api)) {
        uintptr_t camera=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
        uintptr_t base=camera-0x187f60;
        void *target=api->ResolveSymbol("Human_Server::UpdateWaypointsMove");
        void *update=api->ResolveSymbol("Human_Server::Update");
        void *orient=api->ResolveSymbol("Human_Server::UpdateOrientationOnWaypoints");
        static const unsigned char entry[]={0x40,0x55,0x53,0x57,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xf0};
        static const unsigned char move_call[]={0xe8,0xf7,0x17,0x00,0x00};
        static const unsigned char orient_call[]={0xe8,0x2f,0x25,0x00,0x00};
        unsigned char bytes[sizeof entry];
        if((uintptr_t)target!=base+0x2a82a0 || (uintptr_t)update!=base+0x2a6990 ||
           (uintptr_t)orient!=base+0x2a8fe0 ||
           !read_bytes(target,bytes,sizeof entry)||memcmp(bytes,entry,sizeof entry)||
           !read_bytes((void*)(base+0x2a6aa4),bytes,sizeof move_call)||memcmp(bytes,move_call,sizeof move_call)||
           !read_bytes((void*)(base+0x2a6aac),bytes,sizeof orient_call)||memcmp(bytes,orient_call,sizeof orient_call))return false;
        return api->CreateSafeHook(target,outlined_move_pre,outlined_move_post,NULL)==DK2ML_OK &&
               api->EnableHook(target)==DK2ML_OK;
    }
    bool v114=version==114;
    void *update = api->ResolveSymbol("Human_Server::Update");
    MEMORY_BASIC_INFORMATION region;
    if (!update || !VirtualQuery(update, &region, sizeof region)) return false;
    unsigned char *image = region.AllocationBase;
    IMAGE_DOS_HEADER dos;
    IMAGE_NT_HEADERS64 nt;
    if ((uintptr_t)update != (uintptr_t)image +(v114?0x2be2e0:UPDATE_RVA) ||
        !read_bytes(image, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        dos.e_lfanew <= 0 || !read_bytes(image + dos.e_lfanew, &nt, sizeof nt) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt.FileHeader.TimeDateStamp != (v114?0x6b0f18c3:0x6b0b39d0) || nt.OptionalHeader.SizeOfImage != 0x14c6000) return false;

    unsigned char *enter = image + (v114?0x2be6db:ENTER_RVA);
    unsigned char *leave = image + (v114?0x2befc8:LEAVE_RVA);
    unsigned char enter_bytes[sizeof enter_original], leave_bytes[sizeof leave_original];
    if (!read_bytes(enter, enter_bytes, sizeof enter_bytes) ||
        !read_bytes(leave, leave_bytes, sizeof leave_bytes) ||
        memcmp(enter_bytes, enter_original, sizeof enter_bytes) ||
        memcmp(leave_bytes, v114?leave_original_114:leave_original, sizeof leave_bytes)) return false;

    DWORD enter_protect, leave_protect, ignored;
    if (!VirtualProtect(enter, sizeof enter_bytes, PAGE_EXECUTE_READWRITE, &enter_protect)) return false;
    if (!VirtualProtect(leave, sizeof leave_bytes, PAGE_EXECUTE_READWRITE, &leave_protect)) {
        VirtualProtect(enter, sizeof enter_bytes, enter_protect, &ignored);
        return false;
    }
    waypoint_movement_enter_resume = enter + sizeof enter_bytes;
    waypoint_movement_leave_resume = leave + sizeof leave_bytes;
    waypoint_movement_constant = (const float *)(leave + sizeof leave_bytes + (v114?0x4d0979:0x4d0fd9));
    write_jump(leave, sizeof leave_bytes, waypoint_movement_leave_bridge);
    write_jump(enter, sizeof enter_bytes, waypoint_movement_enter_bridge);
    VirtualProtect(leave, sizeof leave_bytes, leave_protect, &ignored);
    VirtualProtect(enter, sizeof enter_bytes, enter_protect, &ignored);
    FlushInstructionCache(GetCurrentProcess(), enter, sizeof enter_bytes);
    FlushInstructionCache(GetCurrentProcess(), leave, sizeof leave_bytes);
    return true;
}
