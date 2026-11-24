#include "../friendly_fire_prevention/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_friendly_fire_init
#define DESCRIPTION gameplay_friendly_fire_description
#include "../friendly_fire_prevention/friendly_fire_modloader.c"
void gameplay_friendly_fire_rollback(void){restore_radius_instruction();}
