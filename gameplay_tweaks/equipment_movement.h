#pragma once

#include "waypoint_movement.h"

int gameplay_equipment_add_options(const DK2ML_API *api);
int gameplay_equipment_init(const DK2ML_API *api);
void gameplay_equipment_draw(void);
void gameplay_equipment_reset(void);
uint32_t gameplay_equipment_walk_begin(uintptr_t human);
void gameplay_equipment_walk_end(uintptr_t human, uint32_t flags);
