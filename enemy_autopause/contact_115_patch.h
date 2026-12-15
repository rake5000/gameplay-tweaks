#pragma once
/* Seven-byte native sites use a nearby relay, not a 14-byte inline jump.
 * In particular, never overwrite the adjacent QOL speed patch. */
static bool contact_patch_115(uintptr_t site,const unsigned char expected[7],void (*bridge)(void)) {
    if(memcmp((const void *)site,expected,7))return false;
    SYSTEM_INFO si; GetSystemInfo(&si);
    uintptr_t step=si.dwAllocationGranularity,base=site&~(step-1);
    unsigned char *relay=NULL;
    for(uintptr_t d=step;d<0x70000000&&!relay;d+=step){
        if(base>=d)relay=VirtualAlloc((void *)(base-d),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
        if(!relay)relay=VirtualAlloc((void *)(base+d),4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    }
    if(!relay)return false;
    unsigned char jump[14]={0xff,0x25,0,0,0,0};
    uintptr_t dest=(uintptr_t)bridge; memcpy(jump+6,&dest,8); memcpy(relay,jump,14);
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old)){VirtualFree(relay,0,MEM_RELEASE);return false;}
    FlushInstructionCache(GetCurrentProcess(),relay,14);
    int64_t delta=(int64_t)(uintptr_t)relay-(int64_t)(site+5);
    if(delta<INT32_MIN||delta>INT32_MAX||!VirtualProtect((void *)site,7,PAGE_EXECUTE_READWRITE,&old)){
        VirtualFree(relay,0,MEM_RELEASE);return false;
    }
    unsigned char patch[7]={0xe9,0,0,0,0,0x90,0x90}; int32_t rel=(int32_t)delta;
    memcpy(patch+1,&rel,4);memcpy((void *)site,patch,7);
    DWORD ignored;VirtualProtect((void *)site,7,old,&ignored);
    FlushInstructionCache(GetCurrentProcess(),(void *)site,7);
    return true;
}
