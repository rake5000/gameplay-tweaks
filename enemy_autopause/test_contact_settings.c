#include "contact_settings.h"
#include <assert.h>
#include <stdio.h>
static int near(float a,float b){return fabsf(a-b)<0.00001f;}
int main(void){
 assert(CONTACT_DELAY_DEFAULT==.5f&&CONTACT_DELAY_MAX==3.0f);
 assert(!CONTACT_TEXT_DEFAULT&&CONTACT_CODE_DEFAULT==3);
 assert(CONTACT_FRAMING_DEFAULT==FRAME_ENEMY_FOCUSED);
 assert(contact_saved_framing(-1,-1)==FRAME_ENEMY_FOCUSED);
 assert(contact_saved_framing(-1,1)==FRAME_MINIMUM);
 assert(contact_saved_framing(-1,0)==FRAME_ENEMY_ONLY);
 assert(contact_saved_framing(FRAME_BALANCED,-1)==FRAME_BALANCED);
 assert(near(contact_tenths(3.01f,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX,CONTACT_RADIUS_DEFAULT),3.0f));
 assert(near(contact_tenths(3.16f,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX,CONTACT_RADIUS_DEFAULT),3.2f));
 assert(near(contact_tenths(2.9f,CONTACT_SPOTTER_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT),1.0f));
 assert(near(contact_tenths(.05f,CONTACT_SPOTTER_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT),.1f));
 assert(near(contact_tenths(0,CONTACT_TEAMMATE_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT),0));
 assert(near(contact_tenths(NAN,CONTACT_TEAMMATE_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT),.3f));
 puts("PASS: contact defaults, legacy framing, distance increments and bounds");
 return 0;
}
