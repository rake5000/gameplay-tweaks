#pragma once

#include <stdbool.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"

/* Exact DK2 1.16 mapped image and relative symbols. */
bool gameplay_is_115(const DK2ML_API *api);

/* Scoped callbacks observe the actor in rcx and use scratch for their own state. */
bool gameplay_hook_waypoint_movement(const DK2ML_API *api, DK2ML_PreFn pre, DK2ML_PostFn post);
bool gameplay_install_waypoint_movement(const DK2ML_API *api);
