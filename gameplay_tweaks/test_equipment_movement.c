#undef NDEBUG
#include <assert.h>
#include "equipment_movement.c"

static bool hold_for_fuse;
bool gameplay_moving_throws_hold_for_fuse(uintptr_t action) {
    assert(action);
    return hold_for_fuse;
}

static void set_command(uintptr_t human, uint32_t index, uintptr_t callback, uint32_t parameter) {
    uintptr_t command = command_at(human, index);
    PTR(command, COMMAND_CALLBACK) = callback;
    U32(command, COMMAND_PARAMETER) = parameter;
}

int main(void) {
    uint64_t human_storage[0x1540 / sizeof(uint64_t)] = {0};
    uint64_t action_storage[0x190 / sizeof(uint64_t)] = {0};
    uintptr_t human = (uintptr_t)human_storage, action = (uintptr_t)action_storage;
    uintptr_t actions[] = {action};
    equip = 1;
    holster = 2;
    movement_toggle = 3;
    stow_while_moving = true;
    U32(human, 0x180) = 4;
    U32(human, MOVE_FLAGS) = STOPPED | SPRINTING | 0x20;

    /* A cancelled action can append a second resume. Also exercise queue wrap. */
    uint32_t head = UINT32_MAX - 1;
    U32(human, QUEUE_HEAD) = head;
    U32(human, QUEUE_TAIL) = head + 4;
    set_command(human, head, holster, 0);
    set_command(human, head + 1, equip, 0);
    set_command(human, head + 2, movement_toggle, 1);
    set_command(human, head + 3, movement_toggle, 1);
    uint32_t flags = gameplay_equipment_walk_begin(human);
    assert(flags == (STOPPED | SPRINTING) && U32(human, MOVE_FLAGS) == 0x20);
    gameplay_equipment_walk_end(human, flags);
    assert(U32(human, MOVE_FLAGS) == (STOPPED | SPRINTING | 0x20));

    set_command(human, head, 4, 0); /* An item-use command still owns the stop. */
    assert(!gameplay_equipment_walk_begin(human));
    set_command(human, head, holster, 0);
    set_command(human, head + 3, movement_toggle, 0); /* A separate stop follows. */
    assert(!gameplay_equipment_walk_begin(human));
    set_command(human, head + 3, movement_toggle, 1);

    PTR(human, 0x1530) = (uintptr_t)actions;
    U32(human, 0x1538) = 1;
    U32(action, 0x184) = 1;
    assert(!gameplay_equipment_walk_begin(human));
    U32(action, 0x170) = 2;
    U32(action, 0x174) = 1;
    assert(!gameplay_equipment_walk_begin(human));
    U32(action, 0x174) = 0;
    hold_for_fuse = true;
    assert(!gameplay_equipment_walk_begin(human));
    U32(human, 0x1538) = 0; /* The cancelled waypoint has already been removed. */

    U32(human, QUEUE_HEAD) = head + 1;
    DK2ML_Regs regs = { .scratch = { human, head } };
    /* Tag the switch as if native code just appended equip and resume. */
    U32(human, QUEUE_TAIL) = head + 3;
    switch_post(&regs, NULL);
    assert(!gameplay_equipment_walk_begin(human));
    stow_while_moving = false;
    switch_while_moving = true;
    flags = gameplay_equipment_walk_begin(human);
    assert(flags == (STOPPED | SPRINTING));
    gameplay_equipment_walk_end(human, flags);
    map_loaded(NULL, NULL);
    assert(!gameplay_equipment_walk_begin(human));
    return 0;
}
