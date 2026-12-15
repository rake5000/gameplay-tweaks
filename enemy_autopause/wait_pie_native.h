#pragma once

/* 114-B native creation and collision both assume that a hold can replace an
 * active look. Keep independent actions so a hold never edits the pie payload
 * or takes over an existing manual go-code. */
enum {
    AUTO_WAIT_REQUEST = 0x52570000,
    WAIT_REQUEST_STATE = 0x4c, /* sActionWP::state, serialized as a VarInt */
    WAIT_CREATE_EVENT_RETURN = 0x2ac5b8,
    WAIT_REPLACE_ACTIVE_RETURN = 0x2bd03e,
    WAIT_STANDING_COLLISION_RETURN = 0x2a87d5,
    WAIT_ENTITY_LIMIT = 12000
};

#if defined(GAMEPLAY_SUITE_BUILD)
#include "contact_115_patch.h"
static uintptr_t wait_pie_image;
static bool wait_pie_115;
uintptr_t wait_replace_resume_115,wait_replace_skip_115;
extern void wait_replace_115_bridge(void);
static bool wait_pie_ready;
static int w_flags;
static int64_t w_no_code;
static void (*wait_trigger)(void *);
static _Thread_local void *wait_creating;
static volatile LONG wait_creation_generation;

static int wait_creation_tag(void) {
    return AUTO_WAIT_REQUEST | (InterlockedCompareExchange(&wait_creation_generation,0,0)&0xffff);
}

static void wait_cancel_creation_requests(void) {
    InterlockedIncrement(&wait_creation_generation);
}
static void *volatile wait_auto_actions[WAIT_ENTITY_LIMIT];
static volatile LONG wait_manual_code_edits[WAIT_ENTITY_LIMIT];
static volatile LONG wait_auto_recorded;
static volatile LONG wait_aim_recovering[WAIT_ENTITY_LIMIT];

static void wait_pie_reset(void) {
    if (!InterlockedExchange(&wait_auto_recorded, 0)) return;
    for (unsigned i=0; i<WAIT_ENTITY_LIMIT; ++i) {
        InterlockedExchangePointer(&wait_auto_actions[i], NULL);
        InterlockedExchange(&wait_aim_recovering[i], 0);
    }
}

static bool wait_active_action(void *entity) {
    return entity && (AT(unsigned,entity,w_action+w_flags)&3)==2;
}

static bool wait_active_pie(void *entity) {
    if (!entity) return false;
    unsigned char *action=(unsigned char *)entity+w_action;
    int type=AT(int,action,w_atype);
    return type>=4 && type<=6 && wait_active_action(entity);
}

static void **wait_action_list(void *human, int minimum) {
    unsigned char *list=(unsigned char *)human+w_actions;
    return AT(int,list,w_count)>=minimum ? AT(void **,list,w_list) : NULL;
}

static int wait_create_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    regs->scratch[0]=0;
    if (!wait_pie_ready || regs->stack[0]!=wait_pie_image+(wait_pie_115?0x2da685:WAIT_CREATE_EVENT_RETURN) ||
        (uint8_t)regs->r9 || (uint8_t)regs->stack[5]) return DK2ML_CALL_ORIGINAL;
    void *action=(void *)(uintptr_t)regs->r8;
    if (!action || AT(int,action,w_atype)!=w_wait) return DK2ML_CALL_ORIGINAL;
    int tag=AT(int,action,WAIT_REQUEST_STATE);
    if (((unsigned)tag&0xffff0000u)!=AUTO_WAIT_REQUEST) return DK2ML_CALL_ORIGINAL;

    // Consume the request-only tag before native SetAction or replication.
    AT(int,action,WAIT_REQUEST_STATE)=0;
    if (!*server_slot) return DK2ML_CALL_ORIGINAL;
    // The native receiver ignores the return value at this guarded call site.
    if (tag!=wait_creation_tag()) return DK2ML_SKIP_ORIGINAL;
    regs->scratch[0]=1;
    regs->scratch[1]=(uintptr_t)wait_creating;
    regs->scratch[2]=regs->rcx;
    wait_creating=(void *)(uintptr_t)regs->rcx;
    return DK2ML_CALL_ORIGINAL;
}

static void wait_create_post(DK2ML_Regs *regs, void *user) {
    (void)user;
    void *entity=(void *)(uintptr_t)regs->rax;
    if (regs->scratch[0]) wait_creating=(void *)(uintptr_t)regs->scratch[1];
    if (!wait_pie_ready || !entity) return;

    uint32_t id=AT(uint32_t,entity,off_id);
    if (id<WAIT_ENTITY_LIMIT) {
        InterlockedExchange(&wait_aim_recovering[id], 0);
        InterlockedExchange(&wait_manual_code_edits[id], 0);
        InterlockedExchangePointer(&wait_auto_actions[id], regs->scratch[0] ? entity : NULL);
        if (regs->scratch[0]) InterlockedExchange(&wait_auto_recorded, 1);
    }
    if (!regs->scratch[0]) return;

    // Terminal creation inserts at the front. Give an in-progress action
    // or an active pie's manual go-code priority over the new hold.
    void **items=wait_action_list((void *)(uintptr_t)regs->scratch[2],2);
    if (items && items[0]==entity && wait_active_action(items[1]) &&
        (!wait_active_pie(items[1]) || AT(int,items[1],w_action+w_code)!=w_no_code)) {
        items[0]=items[1];
        items[1]=entity;
    }
}

static int wait_keep_pie_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    void *human=(void *)(uintptr_t)regs->rcx;
    if (!wait_creating || human!=wait_creating || (int)regs->rdx!=0 ||
        regs->stack[0]!=wait_pie_image+WAIT_REPLACE_ACTIVE_RETURN)
        return DK2ML_CALL_ORIGINAL;
    void **items=wait_action_list(human,1);
    if (!items || !wait_active_action(items[0])) return DK2ML_CALL_ORIGINAL;
    return DK2ML_SKIP_ORIGINAL;
}

bool wait_keep_active_115(void *human) {
    if(!wait_pie_ready||!wait_creating||human!=wait_creating)return false;
    void **items=wait_action_list(human,1);
    return items&&wait_active_action(items[0]);
}

static bool wait_is_automatic(void *entity) {
    if (!entity || AT(int,entity,w_action+w_atype)!=w_wait ||
        AT(int,entity,w_action+w_code)==w_no_code ||
        (AT(unsigned,entity,w_action+w_flags)&3)!=0) return false;
    uint32_t id=AT(uint32_t,entity,off_id);
    return id<WAIT_ENTITY_LIMIT &&
           InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==entity;
}

static int wait_collision_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    regs->scratch[0]=0;
    if (!wait_pie_ready) return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    void *hold=(void *)(uintptr_t)regs->rdx;
    void **items=wait_action_list(human,1);
    if (!items) return DK2ML_CALL_ORIGINAL;

    void *route=(unsigned char *)human+w_route;
    int cursor=AT(int,route,w_index);
    int count=AT(int,route,w_points+w_count);
    bool terminal=cursor>=count && regs->stack[0]==wait_pie_image+(wait_pie_115?0x2d633c:WAIT_STANDING_COLLISION_RETURN);
    // At rest the native caller only checks the first item. The next hold
    // can now become first if that item is a pie with no pending go-code.
    if (wait_active_pie(items[0]) && AT(int,items[0],w_action+w_code)==w_no_code &&
        wait_action_list(human,2) && (hold==items[1] || (terminal && hold==items[0])) &&
        wait_is_automatic(items[1])) {
        regs->scratch[0]=(uintptr_t)items[0];
        hold=items[1];
        regs->scratch[1]=(uintptr_t)hold;
        regs->scratch[2]=(uintptr_t)human;
        items[1]=items[0];
        items[0]=hold;
        regs->rdx=(uintptr_t)hold;
    }
    if (terminal && items[0]==hold && wait_is_automatic(hold) &&
        AT(int,hold,w_action+w_wpindex)==cursor) {
        ContactPoint point=AT(ContactPoint,hold,w_action+w_origin);
        ContactPoint current=AT(ContactPoint,human,off_origin);
        double dx=(double)point.x-current.x,dz=(double)point.z-current.z;
        if (dx*dx+dz*dz<=0.0001 && *server_slot && !is_paused(*server_slot)) {
            // CanTriggerWaypoint rejects the exhausted cursor itself. This
            // call is already inside the native standing movement tick.
            wait_trigger(hold);
        }
    }
    return DK2ML_CALL_ORIGINAL;
}

static void wait_collision_post(DK2ML_Regs *regs, void *user) {
    (void)user;
    if (!regs->scratch[0]) return;
    void *pie=(void *)(uintptr_t)regs->scratch[0];
    void *hold=(void *)(uintptr_t)regs->scratch[1];
    void **items=wait_action_list((void *)(uintptr_t)regs->scratch[2],2);
    if (items && items[0]==hold && items[1]==pie &&
        !(AT(unsigned,hold,w_action+w_flags)&2)) {
        // The native collision test rejected this hold. Keep route order.
        items[0]=pie;
        items[1]=hold;
    }
}

static void wait_pie_init(void) {
    wait_pie_115=gameplay_is_115(api);
    if (!wait_pie_115&&!gameplay_is_114_b(api)) return;
    wait_pie_image=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-(wait_pie_115?0x19ed10:0x187f60);
    void *create=api->ResolveSymbol("Human_Server::OnPlayerRequestedWaypointCreation");
    void *collision=api->ResolveSymbol("Human_Server::OnActionWaypointCollision");
    void *trigger=api->ResolveSymbol("ActionWP_Server::Trigger");
    void *delete_index=(void *)(wait_pie_image+0x2bdfe0);
    static const unsigned char replace_call[]={0xe8,0xa2,0x0f,0,0};
    static const unsigned char delete_entry[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x10};
    w_flags=api->GetFieldOffset("sActionWP","flags");
    static const unsigned char replace_115[]={0x48,0x8b,0x87,0x30,0x15,0,0};
    static const unsigned char join_115[]={0x33,0xf6,0xeb,0x32};
    static const unsigned char create_call_115[]={0xe8,0xfb,0x03,0x01,0};
    static const unsigned char collision_call_115[]={0xe8,0xc4,0x5e,0x01,0};
    if ((uintptr_t)create!=wait_pie_image+(wait_pie_115?0x2eaa80:0x2bce20) ||
        (uintptr_t)collision!=wait_pie_image+(wait_pie_115?0x2ec200:0x2be4a0) ||
        (uintptr_t)trigger!=wait_pie_image+(wait_pie_115?0x2bcf40:0x294b20) ||
        (wait_pie_115 ? (memcmp((void *)(wait_pie_image+0x2ead9e),replace_115,sizeof replace_115) ||
         memcmp((void *)(wait_pie_image+0x2eae0d),join_115,sizeof join_115) ||
         memcmp((void *)(wait_pie_image+0x2da680),create_call_115,sizeof create_call_115) ||
         memcmp((void *)(wait_pie_image+0x2d6337),collision_call_115,sizeof collision_call_115)) :
         (memcmp((void *)(wait_pie_image+0x2bd039),replace_call,sizeof replace_call) ||
         memcmp(delete_index,delete_entry,sizeof delete_entry))) ||
        api->GetFieldOffset("sActionWP","state")!=WAIT_REQUEST_STATE ||
        w_action_size!=0x54 || w_flags!=0x34 || w_action!=0x13c ||
        w_actions!=0x1528 || w_list!=8 || w_count!=0x10 ||
        w_route!=0x148 || w_points!=0x28 || w_index!=0x14 ||
        api->GetEnumValue("eGoCode","GOCODE_NONE",&w_no_code)!=DK2ML_OK || w_no_code!=0) {
        api->Log("Wait for Clear: independent holds unavailable: native contract mismatch");
        return;
    }
    wait_trigger=(void (*)(void *))trigger;
    wait_pie_ready=
        (wait_pie_115 || (api->CreateSafeHook(delete_index,wait_keep_pie_pre,NULL,NULL)==DK2ML_OK &&
        api->EnableHook(delete_index)==DK2ML_OK)) &&
        api->CreateSafeHook(collision,wait_collision_pre,wait_collision_post,NULL)==DK2ML_OK &&
        api->EnableHook(collision)==DK2ML_OK &&
        api->CreateSafeHook(create,wait_create_pre,wait_create_post,NULL)==DK2ML_OK &&
        api->EnableHook(create)==DK2ML_OK;
    if(wait_pie_ready&&wait_pie_115){
        wait_replace_resume_115=wait_pie_image+0x2eada5;
        wait_replace_skip_115=wait_pie_image+0x2eae0d;
        wait_pie_ready=contact_patch_115(wait_pie_image+0x2ead9e,replace_115,wait_replace_115_bridge);
    }
    api->Log("Wait for Clear: %s independent holds %s",wait_pie_115?"115":"114-B",wait_pie_ready?"ready":"unavailable");
}
#else
static const bool wait_pie_ready=false;
static int wait_creation_tag(void) { return 0; }
static void wait_pie_reset(void) {}
static void wait_pie_init(void) {}
#endif
