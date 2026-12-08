#pragma once
#include "partial_spotter.h"
#include <assert.h>
#include <stdio.h>
static void test_partial_spotter(void){
    static PartialSpotter cache[PARTIAL_SPOTTER_SLOTS];
    uint32_t id=UINT32_MAX;int32_t age=-1;
    assert(!partial_spotter_lookup(cache,1,2,3141,50,&id,&age));
    partial_spotter_record(cache,1,2,3141,42,50,false,false);
    assert(!partial_spotter_lookup(cache,1,2,3141,50,&id,&age));
    partial_spotter_record(cache,1,2,3141,42,50,true,true);
    assert(!partial_spotter_lookup(cache,1,2,3141,50,&id,&age));
    partial_spotter_record(cache,1,2,3141,42,50,false,true);
    assert(partial_spotter_lookup(cache,1,2,3141,50,&id,&age)&&id==42&&age==0);
    partial_spotter_record(cache,1,2,3141,43,51,true,true);
    assert(partial_spotter_lookup(cache,1,2,3141,1050,&id,&age)&&id==42&&age==1000);
    assert(!partial_spotter_lookup(cache,1,2,3141,1051,&id,&age));
    assert(!partial_spotter_lookup(cache,1,2,3141,49,&id,&age));
    assert(!partial_spotter_lookup(cache,3,2,3141,50,&id,&age));
    assert(!partial_spotter_lookup(cache,1,3,3141,50,&id,&age));
    assert(!partial_spotter_lookup(cache,1,2,3142,50,&id,&age));
    partial_spotter_record(cache,1,3,3141+PARTIAL_SPOTTER_SLOTS,43,60,false,true);
    assert(!partial_spotter_lookup(cache,1,2,3141,60,&id,&age));
    assert(partial_spotter_lookup(cache,1,3,3141+PARTIAL_SPOTTER_SLOTS,60,&id,&age)&&id==43);
    memset(cache,0,sizeof cache);
    assert(!partial_spotter_lookup(cache,1,3,3141+PARTIAL_SPOTTER_SLOTS,60,&id,&age));
    puts("PASS: exact partial-contact evidence, first setter, age, identity, collision and reset");
}
