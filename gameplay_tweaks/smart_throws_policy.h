#pragma once
#include <stdbool.h>
#include <math.h>

typedef struct SmartVec {float x,y,z;} SmartVec;
typedef bool (*SmartSample)(void *ctx,float after,float *budget,SmartVec *position);
typedef bool (*SmartTrial)(void *ctx,SmartVec position);

typedef enum { SMART_CAP_CLEAR, SMART_CAP_BASELINE, SMART_CAP_OBSTRUCTION,
               SMART_CAP_PREDICT, SMART_CAP_LIMIT } SmartCapReason;
typedef struct {float distance; SmartCapReason reason;} SmartCap;
static inline bool smart_same(SmartVec a,SmartVec b) {
    return a.x==b.x && a.y==b.y && a.z==b.z;
}
/* Budget-ordered samples include path corners supplied by the caller.
   Never search across an unchecked invalid interval. Bound work per tick. */
static inline SmartCap smart_cap(SmartVec start,float budget,SmartSample sample,
                                 void *route,SmartTrial trial,void *ctx) {
    SmartCap result={0,SMART_CAP_BASELINE};
    if(!isfinite(budget)||budget<=0)return result;
    if(!trial(ctx,start))return result;
    SmartVec last=start;
    for(unsigned n=0;n<16 && result.distance<budget;n++) {
        float next=fminf(budget,result.distance+.05f);
        SmartVec pos;
        if(!sample(route,result.distance,&next,&pos)||
           !isfinite(next)||next<=result.distance||next>budget) {
            result.reason=SMART_CAP_PREDICT;return result;
        }
        if(!smart_same(last,pos)&&!trial(ctx,pos)) {
            float lo=result.distance,hi=next;
            for(unsigned k=0;k<4;k++) {
                float mid=lo+(hi-lo)*.5f;
                SmartVec candidate;
                if(!sample(route,lo,&mid,&candidate)||mid<=lo||mid>=hi)break;
                if(trial(ctx,candidate))lo=mid;else hi=mid;
            }
            result.distance=lo;result.reason=SMART_CAP_OBSTRUCTION;return result;
        }
        result.distance=next;last=pos;
    }
    result.reason=result.distance>=budget?SMART_CAP_CLEAR:SMART_CAP_LIMIT;
    return result;
}
