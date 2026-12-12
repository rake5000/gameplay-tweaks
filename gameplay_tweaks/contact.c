#define GT_CAPTURE_BRIDGE 1
#include "../enemy_autopause/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_contact_init
#define DESCRIPTION gameplay_contact_description
#include "waypoint_movement.h"
#define GAMEPLAY_SUITE_BUILD 1
#include "../enemy_autopause/enemy_autopause.c"
/* Use the exact same centered two-second notification as the contact toggle. */
void gameplay_contact_toggle_notice(const char *message) {
    if(!message)return;
    snprintf(notification,sizeof notification,"%s",message);
    notification_is_contact=false;
    notification_until=GetTickCount64()+2000;
}
