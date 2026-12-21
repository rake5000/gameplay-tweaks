#pragma once

/* DK2 1.16 Human_Server::DeleteActionWaypoint overload taking an ActionWP_Server*. */
enum { DELETE_ACTION_WAYPOINT_RVA = 0x2eefb0 };
typedef void (*DeleteActionWaypoint)(void *owner, void *waypoint);
static const unsigned char delete_action_waypoint_entry[]={
    0x48,0x89,0x5c,0x24,0x10,0x56,0x48,0x83,0xec,0x20
};
