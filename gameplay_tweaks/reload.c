#define GT_CAPTURE_BRIDGE 1
#include "../enemy_autopause/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_reload_init
#define DESCRIPTION gameplay_reload_description
#define RWM_SETTINGS_TITLE "Reloading"
#define RWM_RELOAD_LABEL "Reload while moving"
#define RWM_GAMEPLAY_HOTKEY 1
#include "waypoint_movement.h"
#include "equipment_movement.h"
#define INSTALL_WAYPOINT_MOVEMENT gameplay_hook_waypoint_movement
extern void gameplay_moving_throws_draw(void);
extern void gameplay_moving_throws_reset(void);
static void draw_moving_action_settings(void) {
    gameplay_equipment_draw();
    gameplay_moving_throws_draw();
}
static void reset_moving_action_settings(void) {
    gameplay_equipment_reset();
    gameplay_moving_throws_reset();
}
#define RWM_DRAW_RELATED_SETTINGS draw_moving_action_settings
#define RWM_RESET_RELATED_SETTINGS reset_moving_action_settings
#include "../reload_walking_research/reload_while_moving.c"
