#pragma once

#include <stdbool.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"

/* Exact 114-B mapped-image and relative-symbol identity. */
bool gameplay_is_114_b(const DK2ML_API *api);
/* Exact DK2 1.15 mapped image; never aliases the 114-B profile. */
bool gameplay_is_115(const DK2ML_API *api);

/* Scoped callbacks observe the actor in rcx and use scratch for their own state. */
bool gameplay_hook_waypoint_movement(const DK2ML_API *api, DK2ML_PreFn pre, DK2ML_PostFn post);
bool gameplay_install_waypoint_movement(const DK2ML_API *api);
