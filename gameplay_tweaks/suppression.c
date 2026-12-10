#include "../enemy_autopause/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_suppression_init
#define DESCRIPTION gameplay_suppression_description
#define GAMEPLAY_SUITE_BUILD 1
#include "../suppression_moving_research/moving_suppression.c"