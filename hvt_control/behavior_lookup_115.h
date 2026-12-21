/* 116 inlined FindBehavior: 0x168-byte (360 decimal) records, hash at +8, first match.
 * The caller supplies the verified table extent; no guessed capacity or
 * dereference of an unvalidated count. Use rd for checked native reads. */
static inline void *behavior_lookup_115(uintptr_t table,size_t bytes,int count,uint32_t hash) {
    if(!table||count<=0||(size_t)count>bytes/0x168||bytes>UINTPTR_MAX-table)return NULL;
    for(int i=0;i<count;i++){
        uintptr_t row=table+(size_t)i*0x168;
        uint32_t candidate;
        if(!rd(row+8,&candidate,sizeof candidate))return NULL;
        if(candidate==hash)return (void*)row;
    }
    return NULL;
}
