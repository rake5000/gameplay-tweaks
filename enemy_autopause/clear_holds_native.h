#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
#include "../gameplay_tweaks/delete_action_waypoint_114_b.h"

enum { CLEAR_UPDATE_GAME = 0x2d35e0, CLEAR_UPDATE_RETURN = 0x2d3530, CLEAR_DISABLE_CODE = 0x298c50 };
static bool clear_holds_ready;
static bool clear_automatic_only_available;
static uintptr_t clear_image;
static DeleteActionWaypoint clear_delete_waypoint;
static void (*clear_disable_code)(void *);
static SRWLOCK clear_lock=SRWLOCK_INIT;
static void *clear_pending_server,*clear_completed_server;
static bool clear_pending_automatic_only,clear_completed_automatic_only;
static bool clear_controllable[WAIT_ENTITY_LIMIT];

static void clear_holds_reset(void) {
    AcquireSRWLockExclusive(&clear_lock);
    clear_pending_server=NULL;
    clear_completed_server=NULL;
    ReleaseSRWLockExclusive(&clear_lock);
}

static bool clear_holds_confirm(void *server,bool *automatic_only) {
    AcquireSRWLockExclusive(&clear_lock);
    bool completed=server && clear_completed_server==server;
    if(completed && automatic_only)*automatic_only=clear_completed_automatic_only;
    clear_completed_server=NULL;
    ReleaseSRWLockExclusive(&clear_lock);
    return completed;
}

static void clear_holds_queue(void *server,bool automatic_only) {
    AcquireSRWLockExclusive(&clear_lock);
    wait_cancel_creation_requests();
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
    clear_pending_automatic_only=automatic_only;
    ReleaseSRWLockExclusive(&clear_lock);
}

// Track player edits separately so the pie-aim hooks retain their origin record.
static bool clear_is_unedited_automatic(void *waypoint) {
    uint32_t id=AT(uint32_t,waypoint,off_id);
    return id<WAIT_ENTITY_LIMIT &&
           InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==waypoint &&
           !InterlockedCompareExchange(&wait_manual_code_edits[id],0,0);
}

static int clear_code_edit_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *waypoint=(void *)(uintptr_t)regs->rcx;
    if(clear_is_unedited_automatic(waypoint)) {
        regs->scratch[0]=regs->rcx;
        regs->scratch[1]=(uint32_t)AT(int,waypoint,w_action+w_code);
    }
    return DK2ML_CALL_ORIGINAL;
}

static void clear_code_edit_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *waypoint=(void *)(uintptr_t)regs->scratch[0];
    if(waypoint && AT(int,waypoint,w_action+w_code)!=(int)regs->scratch[1] &&
       clear_is_unedited_automatic(waypoint)) {
        uint32_t id=AT(uint32_t,waypoint,off_id);
        InterlockedExchange(&wait_manual_code_edits[id],1);
    }
}

static void clear_holds_for_owner(void *human,uint32_t id,bool automatic_only) {
    void *actions=(unsigned char *)human+w_actions;
    int count=AT(int,actions,w_count);
    void **items=AT(void **,actions,w_list);
    if(!items || count<0 || count>4096)return;

    // Native deletion compacts the array in place. Active holds live in the
    // same array and teardown releases their movement gate.
    for(int i=count-1;i>=0;i--) {
        void *waypoint=items[i];
        if(!waypoint)continue;
        void *action=(unsigned char *)waypoint+w_action;
        if(AT(uint32_t,action,w_ownerid)!=id)continue;
        int code=AT(int,action,w_code);
        if(code!=w_waitcode && code!=w_codes[0] && code!=w_codes[1] &&
           code!=w_codes[2] && code!=w_codes[3])continue;
        bool standalone=AT(int,action,w_atype)==w_wait;
        if(automatic_only && (!standalone || !clear_is_unedited_automatic(waypoint)))continue;
        if(standalone)clear_delete_waypoint(human,waypoint);
        else clear_disable_code(waypoint);
    }
}

static int clear_holds_server_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    // GameServer::Update calls here after the message poll and before
    // simulation/replication, including when the game is paused.
    if(!clear_holds_ready || regs->stack[0]!=clear_image+CLEAR_UPDATE_RETURN)
        return DK2ML_CALL_ORIGINAL;
    void *server=(void *)(uintptr_t)regs->rcx;
    AcquireSRWLockExclusive(&clear_lock);
    if(clear_pending_server && clear_pending_server==server) {
        clear_pending_server=NULL;
        if(server==*server_slot && single_player(server)) {
            void *head=AT(void *,wait_server_list,w_head),*node=AT(void *,wait_server_list,w_next);
            for(unsigned n=0;node && node!=head && n<WAIT_ENTITY_LIMIT;n++) {
                void *human=AT(void *,node,w_owner);
                node=AT(void *,node,w_next);
                if(!human || AT(int,human,w_type)!=w_good)continue;
                uint32_t id=AT(uint32_t,human,off_id);
                if(id<WAIT_ENTITY_LIMIT && clear_controllable[id])
                    clear_holds_for_owner(human,id,clear_pending_automatic_only);
            }
            clear_completed_server=server;
            clear_completed_automatic_only=clear_pending_automatic_only;
        }
    }
    ReleaseSRWLockExclusive(&clear_lock);
    return DK2ML_CALL_ORIGINAL;
}

static bool clear_holds_init(void) {
    if(!gameplay_is_114_b(api))return false;
    if(!wait_pie_ready) {
        api->Log("Clear Wait for Clear and go-codes: automatic request handler unavailable");
        return false;
    }
    clear_image=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-0x187f60;
    void *update=api->ResolveSymbol("GameServer::UpdateGame");
    void *disable=api->ResolveSymbol("ActionWP_Server::DisableGoCode");
    void *deletion=(void *)(clear_image+DELETE_ACTION_WAYPOINT_114_B);
    static const unsigned char update_entry[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x74,0x24,0x20};
    static const unsigned char update_call[]={0xe8,0xb0,0,0,0};
    static const unsigned char disable_entry[]={0x40,0x53,0x48,0x83,0xec,0x20,0x83,0xb9,0x74,1,0,0,0};
    if((uintptr_t)update!=clear_image+CLEAR_UPDATE_GAME ||
       (uintptr_t)disable!=clear_image+CLEAR_DISABLE_CODE ||
       (uintptr_t)api->ResolveSymbol("Human_Server::GetType")!=clear_image+0x2a2320 ||
       w_actions!=0x1528 || w_list!=8 || w_count!=0x10 || w_action!=0x13c ||
       w_action_size!=0x54 || w_atype!=0 || w_ownerid!=0x30 || w_code!=0x38 ||
       api->GetFieldOffset("sActionWP","flags")!=0x34 ||
       api->GetFieldOffset("sActionWP","targetId")!=4 ||
       memcmp(deletion,delete_action_waypoint_114_b_entry,sizeof delete_action_waypoint_114_b_entry) ||
       memcmp(update,update_entry,sizeof update_entry) ||
       memcmp((const void *)(clear_image+CLEAR_UPDATE_RETURN-5),update_call,sizeof update_call) ||
       memcmp(disable,disable_entry,sizeof disable_entry)) {
        api->Log("Clear Wait for Clear and go-codes: 114-B native contract mismatch");
        return false;
    }
    clear_delete_waypoint=(DeleteActionWaypoint)deletion;
    clear_disable_code=(void (*)(void *))disable;
    bool installed=api->CreateSafeHook(update,clear_holds_server_pre,NULL,NULL)==DK2ML_OK &&
                   api->EnableHook(update)==DK2ML_OK;
    api->Log("Clear Wait for Clear and go-codes: 114-B hook %s",installed?"ready":"unavailable");
    if(installed) {
        void *edit=api->ResolveSymbol("ActionWP_Server::OnClientChangedAction");
        static const unsigned char edit_entry[]={0x48,0x8b,0xc4,0x55,0x57,0x48,0x8d,0x68,0xa1};
        static const unsigned char receive_edit[]={0x48,0x8b,0x54,0x24,0x28,0xe9,0x8c,0x06,0,0};
        clear_automatic_only_available=(uintptr_t)edit==clear_image+0x294790 &&
            !memcmp(edit,edit_entry,sizeof edit_entry) &&
            !memcmp((const void *)(clear_image+0x2940fa),receive_edit,sizeof receive_edit) &&
            api->CreateSafeHook(edit,clear_code_edit_pre,clear_code_edit_post,NULL)==DK2ML_OK &&
            api->EnableHook(edit)==DK2ML_OK;
        api->Log("Automatic-only hold clearing: 114-B client edit hook %s",
                 clear_automatic_only_available?"ready":"unavailable");
    }
    return installed;
}
#else
static bool clear_holds_ready,clear_automatic_only_available;
static void clear_holds_reset(void) {}
static bool clear_holds_confirm(void *server,bool *automatic_only) {
    (void)server;(void)automatic_only;return false;
}
static void clear_holds_queue(void *server,bool automatic_only) { (void)server;(void)automatic_only; }
static bool clear_holds_init(void) { return false; }
#endif
