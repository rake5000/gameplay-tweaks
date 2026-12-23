#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include "waypoint_movement.h"

extern void waypoint_movement_enter(uintptr_t);
extern void waypoint_movement_leave(uintptr_t);

static unsigned visits;

static int first_pre(DK2ML_Regs *regs, void *user) {
    assert(!user);
    uint32_t *flags = (void *)(uintptr_t)(regs->rcx + 0x1fc);
    regs->scratch[0] = *flags;
    *flags &= ~0x40u;
    ++visits;
    return DK2ML_CALL_ORIGINAL;
}

static void first_post(DK2ML_Regs *regs, void *user) {
    assert(!user);
    uint32_t *flags = (void *)(uintptr_t)(regs->rcx + 0x1fc);
    assert((*flags & 1) == (regs->scratch[0] & 1));
    *flags |= regs->scratch[0] & 0x40;
    ++visits;
}

static int second_pre(DK2ML_Regs *regs, void *user) {
    assert(!user && !regs->scratch[0]);
    uint32_t *flags = (void *)(uintptr_t)(regs->rcx + 0x1fc);
    assert(!(*flags & 0x40));
    regs->scratch[0] = *flags;
    *flags &= ~1u;
    ++visits;
    return DK2ML_CALL_ORIGINAL;
}

static void second_post(DK2ML_Regs *regs, void *user) {
    assert(!user);
    uint32_t *flags = (void *)(uintptr_t)(regs->rcx + 0x1fc);
    assert(!(*flags & 0x41));
    *flags |= regs->scratch[0] & 1;
    ++visits;
}


static unsigned char *fixture_image;
static unsigned fixture_version=116, hook_count, enable_count;
static DK2ML_PreFn outlined_pre;
static DK2ML_PostFn outlined_post;
static void *fixture_resolve(const char *name) {
        static const struct { const char *name; uintptr_t rva; } modern[]={
            {"GameClient::UpdateCamera",0x1a67e0},{"g_pGameClient",0x110ede0},
            {"g_pGameServer",0x1110df8},{"g_pGameInput",0x10e4870},
            {"Human_Server::UpdateWaypointsMove",0x2e40e0},
            {"Human_Server::Update",0x2e1b20},{"Human_Server::UpdateOrientationOnWaypoints",0x2e4f20}
        };
        for(unsigned i=0;i<sizeof modern/sizeof *modern;i++)
            if(!strcmp(name,modern[i].name))return fixture_image+modern[i].rva;
    return NULL;
}
static DK2ML_Status fixture_hook(void *target,DK2ML_PreFn pre,DK2ML_PostFn post,void *user) {
    assert(target==fixture_image+0x2e40e0 && pre && post && !user);
    outlined_pre=pre; outlined_post=post; ++hook_count;
    return DK2ML_OK;
}
static DK2ML_Status fixture_enable(void *target) {
    assert(target==fixture_image+0x2e40e0); ++enable_count;
    return DK2ML_OK;
}

static void test_outlined_115(DK2ML_API *api,uint32_t *outer,uint32_t *inner) {
    fixture_image=VirtualAlloc(NULL,0x1586000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    assert(fixture_image);
    IMAGE_DOS_HEADER *dos=(void*)fixture_image;
    dos->e_magic=IMAGE_DOS_SIGNATURE;dos->e_lfanew=0x100;
    IMAGE_NT_HEADERS64 *nt=(void*)(fixture_image+0x100);
    nt->Signature=IMAGE_NT_SIGNATURE;nt->FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;
    nt->FileHeader.TimeDateStamp=0x6b2bada8;nt->OptionalHeader.SizeOfImage=0x1586000;
    const unsigned char entry[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x48,0x8d,0x6c,0x24,0xc0};
    const unsigned char move[]={0xe8,0x02,0x21,0x00,0x00},orient[]={0xe8,0x3a,0x2f,0x00,0x00};
    memcpy(fixture_image+0x2e40e0,entry,sizeof entry);
    memcpy(fixture_image+0x2e1fd9,move,sizeof move);
    memcpy(fixture_image+0x2e1fe1,orient,sizeof orient);
    api->ResolveSymbol=fixture_resolve;
    api->CreateSafeHook=fixture_hook;api->EnableHook=fixture_enable;
    assert(gameplay_is_115(api));
    ++nt->FileHeader.TimeDateStamp;
    assert(!gameplay_is_115(api)&&!gameplay_install_waypoint_movement(api)&&!hook_count);
    --nt->FileHeader.TimeDateStamp;
    fixture_image[0x2e1fe2]^=1;
    assert(!gameplay_install_waypoint_movement(api)&&!hook_count);
    fixture_image[0x2e1fe2]^=1;
    assert(gameplay_install_waypoint_movement(api)&&hook_count==1&&enable_count==1);
    outer[0x1fc/4]=0xc1;inner[0x1fc/4]=0x40;
    DK2ML_Regs a={.rcx=(uintptr_t)outer},b={.rcx=(uintptr_t)inner};
    unsigned before=visits;
    assert(outlined_pre(&a,NULL)==DK2ML_CALL_ORIGINAL);
    assert(outlined_pre(&b,NULL)==DK2ML_CALL_ORIGINAL);
    assert(outer[0x1fc/4]==0x80&&inner[0x1fc/4]==0);
    a.rcx=0;b.rcx=0;
    outlined_post(&b,NULL);outlined_post(&a,NULL);
    assert(outer[0x1fc/4]==0xc1&&inner[0x1fc/4]==0x40&&visits==before+8);
    VirtualFree(fixture_image,0,MEM_RELEASE);fixture_image=NULL;
    puts("116 outlined movement: exact guards and nested callbacks passed.");
}

static uint32_t game_version(void) { return fixture_version; }

int main(void) {
    DK2ML_API api = {.GetGameVersion = game_version};
    assert(gameplay_hook_waypoint_movement(&api, first_pre, first_post));
    assert(gameplay_hook_waypoint_movement(&api, second_pre, second_post));

    uint32_t outer[0x200 / sizeof(uint32_t)] = {[0x180 / 4] = 17, [0x1fc / 4] = 0xc1};
    uint32_t inner[0x200 / sizeof(uint32_t)] = {[0x1fc / 4] = 0x40};
    waypoint_movement_enter((uintptr_t)outer);
    waypoint_movement_enter((uintptr_t)inner);
    assert(outer[0x1fc / 4] == 0x80 && inner[0x1fc / 4] == 0);
    waypoint_movement_leave((uintptr_t)inner);
    waypoint_movement_leave((uintptr_t)outer);
    assert(outer[0x1fc / 4] == 0xc1 && inner[0x1fc / 4] == 0x40 && visits == 8);

    test_outlined_115(&api,outer,inner);
    puts("Waypoint movement: paired callbacks, independent nested scratch, native call guards passed.");
}
