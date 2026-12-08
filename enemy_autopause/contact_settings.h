#pragma once
#include <math.h>
#include "contact_framing.h"
#define CONTACT_DELAY_DEFAULT 0.5f
#define CONTACT_DELAY_MAX 3.0f
#define CONTACT_RADIUS_DEFAULT 3.0f
#define CONTACT_RADIUS_MIN 0.5f
#define CONTACT_RADIUS_MAX 30.0f
#define CONTACT_TRAVEL_DEFAULT 0.3f
#define CONTACT_SPOTTER_MIN 0.1f
#define CONTACT_TEAMMATE_MIN 0.0f
#define CONTACT_TRAVEL_MAX 1.0f
#define CONTACT_TEXT_DEFAULT false
#define CONTACT_FRAMING_DEFAULT FRAME_ENEMY_FOCUSED
#define CONTACT_CODE_DEFAULT 3
static inline float contact_tenths(float value,float low,float high,float fallback) {
    if(!isfinite(value))value=fallback;
    return fmaxf(low,fminf(high,roundf(value*10.0f)*0.1f));
}
// Slider and loader widgets both operate on integer tenths of a metre.
static inline int contact_distance_ticks(float value,float low,float high,float fallback) {
    return (int)lroundf(contact_tenths(value,low,high,fallback)*10.0f);
}
static inline float contact_distance_metres(int ticks,int low,int high) {
    if(ticks<low)ticks=low;
    if(ticks>high)ticks=high;
    return (float)ticks/10.0f;
}
static inline int contact_saved_framing(int saved,int legacy_keep) {
    if(saved>=0&&saved<FRAME_MODE_COUNT)return saved;
    if(legacy_keep==0||legacy_keep==1)return frame_setting_mode(saved,legacy_keep!=0);
    return CONTACT_FRAMING_DEFAULT;
}
