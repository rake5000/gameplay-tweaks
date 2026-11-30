#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <windows.h>
#include "waypoint_movement.h"

extern void waypoint_movement_enter(uintptr_t);
extern void waypoint_movement_leave(uintptr_t);
extern void *waypoint_movement_enter_resume;
extern void *waypoint_movement_leave_resume;
extern const float *waypoint_movement_constant;
extern bool run_waypoint_bridges(void *);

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

static uint32_t game_version(void) { return 113; }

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

    static const float native_constant = 1.0f;
    waypoint_movement_constant = &native_constant;
    assert(run_waypoint_bridges(outer));
    assert(outer[0x1fc / 4] == 0x41 && visits == 12);
    puts("Waypoint movement: paired callbacks, independent nested scratch, native flag and register replay passed.");
}
