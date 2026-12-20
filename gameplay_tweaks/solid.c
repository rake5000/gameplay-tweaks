#define GT_CAPTURE_BRIDGE 1
#include "../enemy_autopause/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_solid_init
#define DESCRIPTION gameplay_solid_description
#define GT_SMART_THROW_BUDGET 1
#define GT_SUPPRESSION_ENGAGEMENT 1
#include "../solid_characters/solid_loader.c"
