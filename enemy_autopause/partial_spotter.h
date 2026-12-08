#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
/* Exact native observer/target evidence, never nearest-unit inference. */
enum { PARTIAL_SPOTTER_SLOTS=4096, PARTIAL_SPOTTER_MAX_AGE_MS=1000 };
typedef struct {
    uintptr_t server,target;
    uint32_t enemy,spotter;
    int32_t time;
} PartialSpotter;
static inline void partial_spotter_record(PartialSpotter *cache,uintptr_t server,uintptr_t target,
        uint32_t enemy,uint32_t spotter,int32_t time,bool before,bool after){
    if(!server||!target||enemy==spotter||enemy==UINT32_MAX||spotter==UINT32_MAX||before||!after)return;
    cache[enemy%PARTIAL_SPOTTER_SLOTS]=(PartialSpotter){server,target,enemy,spotter,time};
}
static inline bool partial_spotter_lookup(const PartialSpotter *cache,uintptr_t server,uintptr_t target,
        uint32_t enemy,int32_t time,uint32_t *spotter,int32_t *age){
    const PartialSpotter *entry=&cache[enemy%PARTIAL_SPOTTER_SLOTS];
    int64_t delta=(int64_t)time-entry->time;
    if(!server||!target||entry->server!=server||entry->target!=target||entry->enemy!=enemy||
       delta<0||delta>PARTIAL_SPOTTER_MAX_AGE_MS)return false;
    *spotter=entry->spotter;*age=(int32_t)delta;return true;
}
