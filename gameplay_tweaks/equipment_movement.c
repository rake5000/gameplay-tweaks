#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <string.h>

#include "equipment_movement.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"

#define U32(address, offset) (*(uint32_t *)((address) + (offset)))
#define PTR(address, offset) (*(uintptr_t *)((address) + (offset)))

enum {
    MOVE_FLAGS = 0x1fc, STOPPED = 1, SPRINTING = 0x40,
    QUEUE_ENTRIES = 0x318, QUEUE_TAIL = 0x1218, QUEUE_HEAD = 0x121c,
    QUEUE_CAPACITY = 32, COMMAND_SIZE = 0x78, COMMAND_PARAMETER = 4,
    COMMAND_CALLBACK = 0x68
};

static uintptr_t equip, holster, movement_toggle;
static uintptr_t (*action_owner)(uintptr_t action);
static const DK2ML_API *loader;
static bool (*checkbox)(const char *, bool *);
static void (*label_text)(const char *, ...);
static wchar_t config[MAX_PATH];
static bool stow_while_moving, switch_while_moving;
extern bool gameplay_moving_throws_hold_for_fuse(uintptr_t action);

/* Weapon swaps also end in equip/resume. Remember who queued that equip so
   the two options can be used independently. No native command is modified. */
typedef struct WeaponSwitch {
    uintptr_t human;
    uint32_t id, equip_index;
} WeaponSwitch;
static WeaponSwitch switches[64];

static uintptr_t command_at(uintptr_t human, uint32_t index) {
    return human + QUEUE_ENTRIES + (index % QUEUE_CAPACITY) * COMMAND_SIZE;
}

static bool is_resume(uintptr_t command) {
    return PTR(command, COMMAND_CALLBACK) == movement_toggle &&
           U32(command, COMMAND_PARAMETER) == 1;
}

static bool equipment_tail(uintptr_t human, uint32_t head, uint32_t tail) {
    uint32_t count = tail - head;
    if (count < 2 || count > QUEUE_CAPACITY) return false;
    bool equipment = false, resume = false;
    for (uint32_t i = 0; i < count; ++i) {
        uintptr_t command = command_at(human, head + i);
        uintptr_t callback = PTR(command, COMMAND_CALLBACK);
        if (equipment && is_resume(command)) {
            resume = true;
        } else if (!resume && (callback == equip || callback == holster)) {
            equipment = true;
        } else {
            return false;
        }
    }
    return resume;
}

static bool is_weapon_switch(uintptr_t human, uint32_t head) {
    for (unsigned i = 0; i < ARRAYSIZE(switches); ++i) {
        WeaponSwitch *entry = &switches[i];
        if (entry->human != human) continue;
        if (entry->id == U32(human, 0x10) && entry->equip_index == head)
            return true;
        if (entry->id != U32(human, 0x10) ||
            head - entry->equip_index < QUEUE_CAPACITY)
            entry->human = 0;
        break;
    }
    return false;
}

static int switch_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    regs->scratch[0] = 0;
    uintptr_t human = action_owner(regs->rcx);
    if (human && U32(human, 0x138) == 0) {
        regs->scratch[0] = human;
        regs->scratch[1] = U32(human, QUEUE_TAIL);
    }
    return DK2ML_CALL_ORIGINAL;
}

static void switch_post(DK2ML_Regs *regs, void *user) {
    (void)user;
    uintptr_t human = regs->scratch[0];
    if (!human) return;
    uint32_t tail = U32(human, QUEUE_TAIL);
    uint32_t appended = tail - (uint32_t)regs->scratch[1];
    if (appended < 2 || appended > QUEUE_CAPACITY ||
        PTR(command_at(human, tail - 2), COMMAND_CALLBACK) != equip ||
        !is_resume(command_at(human, tail - 1))) return;
    WeaponSwitch *available = NULL;
    for (unsigned i = 0; i < ARRAYSIZE(switches); ++i) {
        if (switches[i].human == human) {
            available = &switches[i];
            break;
        }
        if (!switches[i].human && !available) available = &switches[i];
    }
    if (available)
        *available = (WeaponSwitch){human, U32(human, 0x10), tail - 2};
}

static bool room_to_move(uintptr_t human) {
    uint32_t index = U32(human, 0x15c), count = U32(human, 0x1538);
    uintptr_t actions = PTR(human, 0x1530);
    if (index >= U32(human, 0x180) || count > 256 || (count && !actions))
        return false;
    for (uint32_t i = 0; i < count; ++i) {
        uintptr_t action = PTR(actions, i * sizeof(uintptr_t));
        if (!action || (U32(action, 0x170) & 1)) continue;
        if (i == 0 && (U32(action, 0x170) & 2)) {
            if (U32(action, 0x174) || gameplay_moving_throws_hold_for_fuse(action))
                return false;
        } else if (U32(action, 0x184) <= index + 1) {
            return false;
        }
    }
    return true;
}

uint32_t gameplay_equipment_walk_begin(uintptr_t human) {
    if ((!stow_while_moving && !switch_while_moving) ||
        !human || U32(human, 0x138) || U32(human, 0x1230)) return 0;
    uint32_t head = U32(human, QUEUE_HEAD);
    if (!equipment_tail(human, head, U32(human, QUEUE_TAIL))) return 0;
    bool switching = is_weapon_switch(human, head);
    if (!(switching ? switch_while_moving : stow_while_moving) ||
        !room_to_move(human)) return 0;

    /* Scope the change to the native movement or snapshot calculation.
       Keep the weapon busy and preserve crouch and the player's run order. */
    uint32_t flags = U32(human, MOVE_FLAGS) & (STOPPED | SPRINTING);
    U32(human, MOVE_FLAGS) &= ~flags;
    return flags;
}

void gameplay_equipment_walk_end(uintptr_t human, uint32_t flags) {
    if (flags) U32(human, MOVE_FLAGS) |= flags;
}

static int move_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    regs->scratch[0] = regs->rcx;
    regs->scratch[1] = gameplay_equipment_walk_begin(regs->rcx);
    if (regs->scratch[1]) regs->scratch[2] = U32(regs->rcx, QUEUE_HEAD);
    return DK2ML_CALL_ORIGINAL;
}

static void move_post(DK2ML_Regs *regs, void *user) {
    (void)user;
    uintptr_t human = regs->scratch[0];
    /* A native action can replace the movement order during this call. */
    if (regs->scratch[1] && regs->scratch[2] == U32(human, QUEUE_HEAD))
        gameplay_equipment_walk_end(human, (uint32_t)regs->scratch[1]);
}

static void map_loaded(const DK2ML_Event *event, void *user) {
    (void)event;
    (void)user;
    memset(switches, 0, sizeof switches);
}

static const char *const stow_label = "Stow equipment while moving";
static const char *const switch_label = "Switch weapons while moving";

static void save_options(const DK2ML_Option *option, void *user) {
    (void)option;
    (void)user;
    WritePrivateProfileStringW(L"EquipmentMovement", L"Stow", stow_while_moving ? L"1" : L"0", config);
    WritePrivateProfileStringW(L"EquipmentMovement", L"Switch", switch_while_moving ? L"1" : L"0", config);
}

void gameplay_equipment_draw(void) {
    r5k_settings_heading(loader, label_text, "Equipment handling", false);
    if (checkbox(stow_label, &stow_while_moving)) save_options(NULL, NULL);
    if (checkbox(switch_label, &switch_while_moving)) save_options(NULL, NULL);
}

void gameplay_equipment_reset(void) {
    stow_while_moving = switch_while_moving = true;
    save_options(NULL, NULL);
}

int gameplay_equipment_add_options(const DK2ML_API *api) {
    const wchar_t *dir = api->GetConfigDir();
    if (!dir || wcslen(dir) + 13 >= MAX_PATH) return 1;
    swprintf(config, MAX_PATH, L"%lssettings.ini", dir);
    stow_while_moving = GetPrivateProfileIntW(L"EquipmentMovement", L"Stow", 1, config) != 0;
    switch_while_moving = GetPrivateProfileIntW(L"EquipmentMovement", L"Switch", 1, config) != 0;
    DK2ML_Option option = {0};
    option.structSize = sizeof option;
    option.type = DK2ML_OPTION_BOOL;
    option.onChange = save_options;
    option.label = stow_label;
    option.tooltip = "Walk while putting equipment away and returning to a weapon, including after cancelling an action.";
    option.value = &stow_while_moving;
    if (api->AddOption(&option) != DK2ML_OK) return 1;
    option.label = switch_label;
    option.tooltip = "Walk during primary and secondary weapon swaps.";
    option.value = &switch_while_moving;
    return api->AddOption(&option) != DK2ML_OK;
}

int gameplay_equipment_init(const DK2ML_API *api) {
    loader = api;
    if (!gameplay_is_115(api)) return 1;
    uintptr_t image = (uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera") - 0x1a67e0;
    equip = (uintptr_t)api->ResolveSymbol("Human_Server::ProcessCmdItemEquip");
    holster = (uintptr_t)api->ResolveSymbol("Human_Server::ProcessCmdItemHolster");
    movement_toggle = (uintptr_t)api->ResolveSymbol("Human_Server::ProcessCmdMovementToggle");
    action_owner = (void *)api->ResolveSymbol("ActionWP_Server::GetOwner");
    void *weapon_switch = api->ResolveSymbol("ActionWP_Server::ActionSwitchWeapon");
    checkbox = (void *)api->ResolveSymbol("ImGui::Checkbox");
    label_text = (void *)api->ResolveSymbol("ImGui::Text");
    if (equip != image + 0x2ed370 || holster != image + 0x2ed5f0 ||
        movement_toggle != image + 0x2eb830 || (uintptr_t)action_owner != image + 0x2caac0 ||
        (uintptr_t)weapon_switch != image + 0x2cf8b0 || !checkbox || !label_text ||
        api->GetFieldOffset("Human_Server", "m_moveFlags") != MOVE_FLAGS ||
        api->GetFieldOffset("Human_Server", "m_commandsQueue") != 0x310)
        return 1;
    return api->CreateSafeHook(weapon_switch, switch_pre, switch_post, NULL) != DK2ML_OK ||
           api->EnableHook(weapon_switch) != DK2ML_OK ||
           api->Subscribe(DK2ML_EVENT_MAP_LOADED, map_loaded, NULL) != DK2ML_OK ||
           !gameplay_hook_waypoint_movement(api, move_pre, move_post);
}
