#pragma once
#include "partial_spotter.h"
/* 114-B native evidence: Human_Server::OnVisEntityInView(Entity_Server*)
 * at RVA 0x2a5f60 sets target+0x151c at +0xca and jumps past the
 * m_entitiesInView insertion (observer+0x14a8). The client reports the
 * partial-contact hint in Human_Client::m_partiallyVisible (+0x3a6).
 * Observe the first native false->true transition, never alter visibility.
 * Ordinary fully identified contacts and Wait for clear retain their lookup. */
static bool partial_spotter_supported;
static uintptr_t partial_human_vtable;
static int partial_server_flag,partial_client_flag,partial_server_control;
static SRWLOCK partial_spotter_lock=SRWLOCK_INIT;
static uint64_t partial_generation;
static PartialSpotter partial_spotters[PARTIAL_SPOTTER_SLOTS];

static void partial_reset(void){
    if(!partial_spotter_supported)return;
    AcquireSRWLockExclusive(&partial_spotter_lock);
    ++partial_generation;
    memset(partial_spotters,0,sizeof partial_spotters);
    ReleaseSRWLockExclusive(&partial_spotter_lock);
}
static bool partial_is_human(const void *p){
    return p&&AT(uintptr_t,p,0)==partial_human_vtable;
}
static int partial_vis_pre(DK2ML_Regs *regs,void *user){
    (void)user;
    regs->scratch[0]=0;
    void *observer=(void *)(uintptr_t)DK2ML_Arg(regs,0);
    void *target=(void *)(uintptr_t)DK2ML_Arg(regs,1);
    void *server=*server_slot;
    if(!server||!partial_is_human(observer)||!partial_is_human(target)||
       AT(int,observer,w_type)!=w_good||AT(int,target,w_type)!=badguy||
       !(AT(float,observer,off_health)>0)||!(AT(float,target,off_health)>0)||
       !AT(bool,observer,partial_server_control)||AT(bool,target,partial_server_flag))
        return DK2ML_CALL_ORIGINAL;
    regs->scratch[0]=(uintptr_t)target;
    regs->scratch[1]=AT(uint32_t,observer,off_id);
    regs->scratch[2]=(uintptr_t)server;
    AcquireSRWLockShared(&partial_spotter_lock);
    regs->scratch[3]=partial_generation;
    ReleaseSRWLockShared(&partial_spotter_lock);
    return DK2ML_CALL_ORIGINAL;
}
static void partial_vis_post(DK2ML_Regs *regs,void *user){
    (void)user;
    void *target=(void *)(uintptr_t)regs->scratch[0];
    void *server=(void *)(uintptr_t)regs->scratch[2];
    if(!target||!server||server!=*server_slot||!partial_is_human(target)||
       !AT(bool,target,partial_server_flag))return;
    uint32_t enemy=AT(uint32_t,target,off_id);
    int32_t time=AT(int32_t,server,off_time);
    AcquireSRWLockExclusive(&partial_spotter_lock);
    if(regs->scratch[3]==partial_generation)
        partial_spotter_record(partial_spotters,(uintptr_t)server,(uintptr_t)target,enemy,
            (uint32_t)regs->scratch[1],time,false,true);
    ReleaseSRWLockExclusive(&partial_spotter_lock);
}
static bool partial_find_spotter(void *server,uint32_t enemy,ContactPoint *position,uint32_t *selected_id){
    if(!partial_spotter_supported||!server)return false;
    void *client_target=wait_find(human_list,off_head,off_next,off_owner,enemy);
    bool client_partial=client_target&&AT(bool,client_target,partial_client_flag);
    if(!client_partial){
        return false;
    }
    void *target=wait_find(wait_server_list,w_head,w_next,w_owner,enemy);
    if(!partial_is_human(target)||AT(int,target,w_type)!=badguy||!(AT(float,target,off_health)>0))return false;
    uint32_t id=UINT32_MAX;int32_t age=-1;
    AcquireSRWLockShared(&partial_spotter_lock);
    bool found=partial_spotter_lookup(partial_spotters,(uintptr_t)server,(uintptr_t)target,enemy,
        AT(int32_t,server,off_time),&id,&age);
    ReleaseSRWLockShared(&partial_spotter_lock);
    if(!found){
        return false;
    }
    void *observer=wait_find(wait_server_list,w_head,w_next,w_owner,id);
    void *client_observer=wait_find(human_list,off_head,off_next,off_owner,id);
    if(!partial_is_human(observer)||AT(int,observer,w_type)!=w_good||
       !(AT(float,observer,off_health)>0)||!AT(bool,observer,partial_server_control)||
       !client_observer||!AT(bool,client_observer,w_controllable)||!(AT(float,client_observer,off_health)>0)){
        return false;
    }
    ContactPoint point=AT(ContactPoint,client_observer,off_origin);
    if(!isfinite(point.x)||!isfinite(point.y)||!isfinite(point.z))return false;
    *position=point;*selected_id=id;
    return true;
}
static bool partial_native_init(void){
#ifdef GAMEPLAY_SUITE_BUILD
    bool v115=gameplay_is_115(api);
    if(!v115&&!gameplay_is_114_b(api))return false;
    uintptr_t update=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera");
    if(!update)return false;
    uintptr_t base=update-(v115?0x19ed10:0x187f60);
    void *callback=api->ResolveSymbol("?OnVisEntityInView@Human_Server@@UEAAXPEAVEntity_Server@@@Z");
    if((uintptr_t)callback!=base+(v115?0x2d29f0:0x2a5f60))return false;
    partial_server_flag=api->GetFieldOffset("Human_Server","m_wasPartiallySpottedThisFrame");
    partial_client_flag=api->GetFieldOffset("Human_Client","m_partiallyVisible");
    partial_server_control=api->GetFieldOffset("Human_Server","m_isControlable");
    if(partial_server_flag!=0x151c||partial_client_flag!=0x3a6||partial_server_control!=0x1520||
       w_type!=0x138||w_view!=0x14a8||off_id!=0x10||off_health!=0x28||w_good!=0)return false;
    static const unsigned char head[]={0x48,0x8b,0xc4,0x55,0x53,0x56,0x48,0x8d,0x68,0xa1,0x48,0x81,0xec,0xe0,0x00,0x00,0x00};
    static const unsigned char branch[]={0xc6,0x83,0x1c,0x15,0x00,0x00,0x01,0xe9,0x5f,0x07,0x00,0x00};
    static const unsigned char head_115[]={0x48,0x8b,0xc4,0x56,0x57,0x48,0x81,0xec,0xe8,0,0,0,0x44,0x0f,0x29,0x50,0x88};
    static const unsigned char branch_115[]={0xc6,0x87,0x1c,0x15,0,0,1,0xe9,0x12,4,0,0};
    unsigned char actual[sizeof head_115];SIZE_T got=0;
    size_t head_len=v115?sizeof head_115:sizeof head;
    if(!ReadProcessMemory(GetCurrentProcess(),callback,actual,head_len,&got)||
       got!=head_len||memcmp(actual,v115?head_115:head,head_len))return false;
    if(!ReadProcessMemory(GetCurrentProcess(),(unsigned char *)callback+(v115?0xba:0xca),actual,sizeof branch,&got)||
       got!=sizeof branch||memcmp(actual,v115?branch_115:branch,sizeof branch))return false;
    uintptr_t get_type=0;
    partial_human_vtable=base+(v115?0x806728:0x764008);
    if(!ReadProcessMemory(GetCurrentProcess(),(void *)(partial_human_vtable+8),&get_type,sizeof get_type,&got)||
       got!=sizeof get_type||get_type!=base+(v115?0x2ce0e0:0x2a2320))return false;
    return api->CreateSafeHook(callback,partial_vis_pre,partial_vis_post,NULL)==DK2ML_OK&&
           api->EnableHook(callback)==DK2ML_OK;
#else
    return false;
#endif
}
