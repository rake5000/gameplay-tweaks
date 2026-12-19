#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
#include "../gameplay_tweaks/delete_action_waypoint.h"

static bool clear_holds_ready;
uintptr_t clear_post_poll_resume_115;
extern void clear_post_poll_115_bridge(void);
static uintptr_t clear_image;
static DeleteActionWaypoint clear_delete_waypoint;
static SRWLOCK clear_lock=SRWLOCK_INIT;
static void *clear_pending_server,*clear_completed_server;
static bool clear_pending_gocodes_only,clear_completed_gocodes_only;
static bool clear_controllable[WAIT_ENTITY_LIMIT];

static void clear_holds_reset(void) {
    AcquireSRWLockExclusive(&clear_lock);
    clear_pending_server=NULL;
    clear_completed_server=NULL;
    ReleaseSRWLockExclusive(&clear_lock);
}

/* 0 = no completion, 1 = all holds, 2 = go-codes only. */
static int clear_holds_confirm(void *server) {
    AcquireSRWLockExclusive(&clear_lock);
    int completed=server && clear_completed_server==server?(clear_completed_gocodes_only?2:1):0;
    clear_completed_server=NULL;
    ReleaseSRWLockExclusive(&clear_lock);
    return completed;
}

static void clear_holds_queue(void *server,bool gocodes_only) {
    AcquireSRWLockExclusive(&clear_lock);
    if(!gocodes_only)wait_cancel_creation_requests();
    // An already queued full clear must not be narrowed by a second request.
    if(clear_pending_server!=server || !gocodes_only)clear_pending_gocodes_only=gocodes_only;
    memset(clear_controllable,0,sizeof clear_controllable);
    void *head=AT(void *,human_list,off_head),*node=AT(void *,human_list,off_next);
    for(unsigned n=0;node && node!=head && n<WAIT_ENTITY_LIMIT;n++) {
        void *human=AT(void *,node,off_owner);
        node=AT(void *,node,off_next);
        if(!human || !AT(bool,human,w_controllable))continue;
        uint32_t id=AT(uint32_t,human,off_id);
        if(id && id<WAIT_ENTITY_LIMIT)clear_controllable[id]=true;
    }
    clear_pending_server=server;
    ReleaseSRWLockExclusive(&clear_lock);
}

// Track player edits separately so the pie-aim hooks retain their origin record.
static bool clear_is_unedited_automatic(void *waypoint) {
    uint32_t id=AT(uint32_t,waypoint,off_id);
    return id<WAIT_ENTITY_LIMIT &&
           InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==waypoint &&
           !InterlockedCompareExchange(&wait_manual_code_edits[id],0,0);
}

// Moving Suppression owns the native hook and uses scratch[0] and [1].
void gameplay_clear_code_edit_pre(DK2ML_Regs *regs) {
    regs->scratch[2]=regs->scratch[3]=0;
    if(!clear_holds_ready||!regs->rcx)return;
    void *waypoint=(void *)(uintptr_t)regs->rcx;
    if(clear_is_unedited_automatic(waypoint)) {
        regs->scratch[2]=regs->rcx;
        regs->scratch[3]=(uint32_t)AT(int,waypoint,w_action+w_code);
    }
}

void gameplay_clear_code_edit_post(DK2ML_Regs *regs) {
    void *waypoint=(void *)(uintptr_t)regs->scratch[2];
    if(waypoint && AT(int,waypoint,w_action+w_code)!=(int)regs->scratch[3] &&
       clear_is_unedited_automatic(waypoint)) {
        uint32_t id=AT(uint32_t,waypoint,off_id);
        InterlockedExchange(&wait_manual_code_edits[id],1);
    }
}

static void clear_holds_for_owner(void *human,uint32_t id,bool gocodes_only) {
    void *actions=(unsigned char *)human+w_actions;
    int count=AT(int,actions,w_count);
    void **items=AT(void **,actions,w_list);
    if(!items || count<0 || count>4096)return;

    // Native deletion compacts the array in place. Active holds live in the
    // same array and teardown releases their movement gate.
    for(int i=count-1;i>=0;i--) {
        void *waypoint=items[i];
        if(!waypoint || !clear_is_unedited_automatic(waypoint))continue;
        void *action=(unsigned char *)waypoint+w_action;
        if(AT(uint32_t,action,w_ownerid)!=id || AT(int,action,w_atype)!=w_wait)continue;
        int code=AT(int,action,w_code);
        if(gocodes_only && code==w_waitcode)continue;
        if(code!=w_waitcode && code!=w_codes[0] && code!=w_codes[1] &&
           code!=w_codes[2] && code!=w_codes[3])continue;
        clear_delete_waypoint(human,waypoint);
    }
}

void clear_holds_post_poll_115(void *server) {
    if(!clear_holds_ready)return;
    AcquireSRWLockExclusive(&clear_lock);
    if(clear_pending_server && clear_pending_server==server) {
        clear_pending_server=NULL;
        if(server==*server_slot) {
            void *head=AT(void *,wait_server_list,w_head),*node=AT(void *,wait_server_list,w_next);
            for(unsigned n=0;node && node!=head && n<WAIT_ENTITY_LIMIT;n++) {
                void *human=AT(void *,node,w_owner);
                node=AT(void *,node,w_next);
                if(!human || AT(int,human,w_type)!=w_good)continue;
                uint32_t id=AT(uint32_t,human,off_id);
                if(id<WAIT_ENTITY_LIMIT && clear_controllable[id])
                    clear_holds_for_owner(human,id,clear_pending_gocodes_only);
            }
            clear_completed_server=server;
            clear_completed_gocodes_only=clear_pending_gocodes_only;
        }
    }
    ReleaseSRWLockExclusive(&clear_lock);
}



static bool clear_holds_init(void) {
    if(!gameplay_is_115(api))return false;
    if(!wait_pie_ready) {
        api->Log("Clear Wait for Clear and go-codes: automatic request handler unavailable");
        return false;
    }
    clear_image=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-(0x19ed10);
    void *update=api->ResolveSymbol("GameServer::Update");
    void *deletion=(void *)(clear_image+DELETE_ACTION_WAYPOINT_RVA);
    static const unsigned char post_poll[]={0x41,0x8b,0x9d,0x90,0x02,0,0};
    static const unsigned char after_poll[]={0x41,0x0f,0x28,0xc7};
    if((uintptr_t)update!=clear_image+(0x304090) ||
       (uintptr_t)api->ResolveSymbol("Human_Server::GetType")!=clear_image+(0x2ce0e0) ||
       w_actions!=0x1528 || w_list!=8 || w_count!=0x10 || w_action!=0x13c ||
       w_action_size!=0x54 || w_atype!=0 || w_ownerid!=0x30 || w_code!=0x38 ||
       api->GetFieldOffset("sActionWP","flags")!=0x34 ||
       api->GetFieldOffset("sActionWP","targetId")!=4 ||
       ((memcmp(deletion,delete_action_waypoint_entry,sizeof delete_action_waypoint_entry) ||
        memcmp((void *)(clear_image+0x3044ea),post_poll,sizeof post_poll) ||
        memcmp((void *)(clear_image+0x3044f1),after_poll,sizeof after_poll)))) {
        api->Log("Clear Wait for Clear and go-codes: native contract mismatch");
        return false;
    }
    clear_delete_waypoint=(DeleteActionWaypoint)deletion;
    clear_post_poll_resume_115=clear_image+0x3044f1;
    bool installed=contact_patch_115(clear_image+0x3044ea,post_poll,clear_post_poll_115_bridge);
    if(!installed)api->Log("Clear Wait for Clear and go-codes: hook installation failed.");
    return installed;
}
#else
static bool clear_holds_ready;
static void clear_holds_reset(void) {}
static int clear_holds_confirm(void *server) { (void)server;return 0; }
static void clear_holds_queue(void *server,bool gocodes_only) { (void)server;(void)gocodes_only; }
static bool clear_holds_init(void) { return false; }
#endif
