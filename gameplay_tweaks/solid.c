#include "../enemy_autopause/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_solid_init
#define DESCRIPTION gameplay_solid_description
#include "../solid_characters/solid_loader.c"
