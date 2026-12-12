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
#define INSTALL_WAYPOINT_MOVEMENT gameplay_hook_waypoint_movement
extern void gameplay_moving_throws_draw(void);
#define RWM_DRAW_RELATED_SETTINGS gameplay_moving_throws_draw
extern void gameplay_moving_throws_reset(void);
#define RWM_RESET_RELATED_SETTINGS gameplay_moving_throws_reset
#include "../reload_walking_research/reload_while_moving.c"
