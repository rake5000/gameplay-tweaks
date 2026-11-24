#include "native_look_fixture.h"
static float fixture_normalize(float*v){float n=sqrtf(v[0]*v[0]+v[1]*v[1]+v[2]*v[2]);if(n>0)for(unsigned k=0;k<3;k++)v[k]/=n;return n;}
static bool fixture_not_destroyed(void*p){(void)p;return false;}
static void test_native_target_tracking(void){
    unsigned char*memory=VirtualAlloc(NULL,65536,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);assert(memory);
    uintptr_t world=(uintptr_t)calloc(1,4096);unsigned char owner[0x100]={0},target[0x100]={0},action[0x54]={0};
    uintptr_t vt[10]={0};vt[9]=(uintptr_t)fixture_not_destroyed;put64((uintptr_t)target,(uintptr_t)vt);putfloat((uintptr_t)target+0x28,100);
    put64(world+0x2e8+8,(uintptr_t)owner);put64(world+0x2e8+16,(uintptr_t)target);
    memcpy(memory,look_bytes,sizeof(look_bytes));
    for(unsigned j=0;j<sizeof(look_calls_fix)/sizeof(look_calls_fix[0]);j++){
        void*fn=(void*)unexpected_native_call;
        if(look_calls_fix[j].rva==0x28aa0)fn=(void*)fixture_normalize;
        else if(look_calls_fix[j].rva==0x6b4b20)fn=(void*)sqrtf;
        unsigned char*stub=memory+4096+j*16;jump(stub,fn);
        int32_t rel=(int32_t)(stub-(memory+look_calls_fix[j].next));memcpy(memory+look_calls_fix[j].offset,&rel,4);
    }
    for(unsigned j=0;j<sizeof(look_rips_fix)/sizeof(look_rips_fix[0]);j++){
        unsigned char*slot=memory+8192+j*16;uint64_t data=look_rips_fix[j].rva==0xff1ef8?world:look_rips_fix[j].value;memcpy(slot,&data,8);
        int32_t rel=(int32_t)(slot-(memory+look_rips_fix[j].next));memcpy(memory+look_rips_fix[j].offset,&rel,4);
    }
    void(*calculate)(void*,float*,float*)=(void*)memory;float direction[3],length;
    uintptr_t a=(uintptr_t)action;put32(a,6);put32(a+0x30,1);put32(a+0x34,14);putfloat(a+8,10);
    calculate(action,direction,&length);assert(fabsf(direction[0]-1)<.00001f&&fabsf(length-10)<.00001f);
    putfloat((uintptr_t)owner+0x74,10);calculate(action,direction,&length);
    assert(fabsf(direction[0]-.70710678f)<.00001f&&fabsf(direction[2]+.70710678f)<.00001f);
    assert(f32(a+8)==10&&f32(a+0x10)==0); // The pie point itself is retained.
    put32(a+4,2);putfloat((uintptr_t)target+0x6c,10);putfloat((uintptr_t)target+0x74,20);
    calculate(action,direction,&length);assert(fabsf(direction[0]-.70710678f)<.00001f&&fabsf(direction[2]-.70710678f)<.00001f);
    put32(a+4,0);put32(a,5);putfloat(a+8,1);putfloat(a+0x10,0);
    calculate(action,direction,&length);assert(direction[0]==1&&direction[2]==0); // Locked direction stays a direction.
    VirtualFree(memory,0,MEM_RELEASE);free((void*)world);
    puts("PASS: extracted native pie calculation tracks its original point from a moved owner, tracks a moved target entity, and preserves a locked direction.");
}
