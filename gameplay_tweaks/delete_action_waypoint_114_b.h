#pragma once

/* Human_Server::DeleteActionWaypoint overload taking an ActionWP_Server*. */
enum { DELETE_ACTION_WAYPOINT_114_B = 0x2bdec0 };
typedef void (*DeleteActionWaypoint)(void *owner, void *waypoint);
static const unsigned char delete_action_waypoint_114_b_entry[]={
    0x48,0x89,0x6c,0x24,0x18,0x57,0x48,0x83,0xec,0x20,0x48,0x63,0x81,0x38,0x15,0,0
};
