#pragma once
#include <stdint.h>
#include "smart_throws_policy.h"
#include "../enemy_autopause/sdk/include/dk2ml.h"

/* Shared with the verified 114-B Solid Characters distance hook. */
extern bool gameplay_smart_budget_available;
void gameplay_smart_throw_budget(DK2ML_Regs *r,SmartVec start,SmartSample sample,void *route);
