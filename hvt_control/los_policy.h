#ifndef HVT_LOS_POLICY_H
#define HVT_LOS_POLICY_H
#include <stdint.h>
#include <stdbool.h>
typedef struct {bool missing;uint32_t since;} HvtLosClock;
// now is native simulation time in milliseconds; pausing cannot advance the deadline.
static bool hvt_los_expired(HvtLosClock *clock,bool cuffed,bool visible,bool controlled,uint32_t now){
 if(cuffed||visible||!controlled){clock->missing=false;clock->since=now;return false;}
 if(!clock->missing){clock->missing=true;clock->since=now;return false;}
 uint32_t elapsed=now-clock->since;
 if(elapsed>=UINT32_C(0x80000000)){clock->since=now;return false;}
 return elapsed>1000;
}
#endif
