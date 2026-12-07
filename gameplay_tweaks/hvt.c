#include "../enemy_autopause/sdk/include/dk2ml.h"
#undef DK2ML_PLUGIN_MANIFEST
#define DK2ML_PLUGIN_MANIFEST(...)
#define DK2ML_PluginInit gameplay_hvt_init
#define DESCRIPTION gameplay_hvt_description
#include "../hvt_control/hvt_control.c"

bool gameplay_hvt_local_session(void) {
    return local_game();
}