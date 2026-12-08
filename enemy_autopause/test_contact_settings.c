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
 // Every representable integer tick round-trips through persistent metres.
 for(int i=5;i<=300;i++){
  float metres=contact_distance_metres(i,5,300);
  assert(contact_distance_ticks(metres,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX,CONTACT_RADIUS_DEFAULT)==i);
 }
 for(int i=0;i<=10;i++){
  float metres=contact_distance_metres(i,0,10);
  assert(contact_distance_ticks(metres,CONTACT_TEAMMATE_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT)==i);
  assert(near(contact_distance_metres(i,1,10),(i?i:1)/10.0f));
 }
 assert(near(contact_distance_metres(-10,5,300),.5f));
 assert(near(contact_distance_metres(301,5,300),30.0f));
 assert(contact_distance_ticks(3.0f,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX,CONTACT_RADIUS_DEFAULT)==30);
 puts("PASS: contact defaults, legacy framing, integer distance ticks, round trips and bounds");
 return 0;
}
