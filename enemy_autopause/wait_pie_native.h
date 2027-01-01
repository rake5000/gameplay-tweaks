#pragma once

/* 114-B native creation and collision both assume that a hold can replace an
 * active look. Keep independent actions so a hold never edits the pie payload
 * or takes over an existing manual go-code. */
enum {
    AUTO_WAIT_REQUEST = 0x52570000,
    WAIT_REQUEST_STATE = 0x4c, /* sActionWP::state, serialized as a VarInt */
    WAIT_CREATE_EVENT_RETURN = 0x2e8555,
    WAIT_STANDING_COLLISION_RETURN = 0x2e425c,
    WAIT_ACTION_EDIT_READ_RETURN = 0x2ca7a2,
    WAIT_SUPPRESSIVE_FIRE_ACTION_115 = 17,
    WAIT_ENTITY_LIMIT = 12000
};

#if defined(GAMEPLAY_SUITE_BUILD)
#include "contact_115_patch.h"
static uintptr_t wait_pie_image;
uintptr_t wait_replace_resume_115,wait_replace_skip_115;
extern void wait_replace_115_bridge(void);
static bool wait_pie_ready;
static int w_flags;
static int64_t w_no_code;
static void (*wait_trigger)(void *);
extern bool gameplay_reload_preserves_look(uintptr_t human);
extern bool gameplay_reload_allows_look(uintptr_t human);
static _Thread_local void *wait_creating;
static void *(*wait_create_waypoint)(void *,int,void *,bool,bool);
static void (*wait_pie_created)(void *owner, void *pin, unsigned target);

void gameplay_contact_set_pie_created(void (*callback)(void *, void *, unsigned)) {
    wait_pie_created=callback;
}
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

static bool wait_suppressing(void *human) {
    if (!wait_pie_ready) return false;
    void **items=wait_action_list(human,1);
    return items && wait_active_action(items[0]) &&
        AT(int,items[0],w_action+w_atype)==WAIT_SUPPRESSIVE_FIRE_ACTION_115;
}

enum { WAIT_GRENADE_ACTION = 23 };

static bool action_preserves_look(void *human,void *action) {
    if (!action || AT(int,action,w_code)!=w_no_code) return false;
    int type=AT(int,action,w_atype);
    return (type==WAIT_GRENADE_ACTION && AT(int,human,w_type)==w_good) ||
           (type==1 && gameplay_reload_preserves_look((uintptr_t)human));
}

/* The grenade command skips turning the body when an older look owns the
   view lock. Yield that lock only for native windup, leaving the waypoint live. */
static int wait_throw_turn_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=0;
    if (!wait_pie_ready) return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    void *command=(void *)(uintptr_t)regs->rdx;
    void **items=wait_action_list(human,2);
    if (!command || AT(uint32_t,command,4)!=0 || !items ||
        !wait_active_action(items[0]) || AT(int,items[0],w_action+w_atype)!=WAIT_GRENADE_ACTION ||
        !wait_active_pie(items[1])) return DK2ML_CALL_ORIGINAL;
    uint32_t look_id=AT(uint32_t,items[1],off_id);
    if (look_id && AT(uint32_t,human,0x200)==look_id && (AT(unsigned,human,0x1fc)&8)) {
        regs->scratch[0]=regs->rcx;
        regs->scratch[1]=look_id;
        AT(unsigned,human,0x1fc)&=~8u;
    }
    return DK2ML_CALL_ORIGINAL;
}

static void wait_throw_turn_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *human=(void *)(uintptr_t)regs->scratch[0];
    if (human && AT(uint32_t,human,0x200)==regs->scratch[1])
        AT(unsigned,human,0x1fc)|=8;
}

static int wait_create_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    regs->scratch[0]=0;
    regs->scratch[3]=0;
    if (!regs->stack || regs->stack[0]!=wait_pie_image+WAIT_CREATE_EVENT_RETURN ||
        (uint8_t)regs->r9 || (uint8_t)regs->stack[5]) return DK2ML_CALL_ORIGINAL;
    void *action=(void *)(uintptr_t)regs->r8;
    if (!action) return DK2ML_CALL_ORIGINAL;
    int type=AT(int,action,w_atype);
    if (wait_pie_created && type>=4 && type<=6) {
        regs->scratch[2]=regs->rcx;
        regs->scratch[3]=AT(unsigned,action,4); // sActionWP::targetId
    }
    if (!wait_pie_ready) return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    if (action_preserves_look(human,action)) {
        void **items=wait_action_list(human,1);
        if (items && wait_active_pie(items[0]) && AT(int,items[0],w_action+w_code)==w_no_code) {
            // Use the existing native replacement guard without tagging the action as a hold.
            regs->scratch[0]=2;
            regs->scratch[1]=(uintptr_t)wait_creating;
            wait_creating=human;
        }
        return DK2ML_CALL_ORIGINAL;
    }
    if (type!=w_wait) return DK2ML_CALL_ORIGINAL;
    int tag=AT(int,action,WAIT_REQUEST_STATE);
    if (((unsigned)tag&0xffff0000u)!=AUTO_WAIT_REQUEST) return DK2ML_CALL_ORIGINAL;

    // Consume the request-only tag before native SetAction or replication.
    AT(int,action,WAIT_REQUEST_STATE)=0;
    if (!*server_slot) return DK2ML_CALL_ORIGINAL;
    // The native receiver ignores the return value at this guarded call site.
    if (tag!=wait_creation_tag() || wait_suppressing((void *)(uintptr_t)regs->rcx))
        return DK2ML_SKIP_ORIGINAL;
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
    if (!entity) return;
    if (wait_pie_created && regs->scratch[3])
        wait_pie_created((void *)(uintptr_t)regs->scratch[2],entity,(unsigned)regs->scratch[3]);
    if (!wait_pie_ready) return;

    bool automatic=regs->scratch[0]==1;
    uint32_t id=AT(uint32_t,entity,off_id);
    if (id<WAIT_ENTITY_LIMIT) {
        InterlockedExchange(&wait_aim_recovering[id], 0);
        InterlockedExchange(&wait_manual_code_edits[id], 0);
        InterlockedExchangePointer(&wait_auto_actions[id], automatic ? entity : NULL);
        if (automatic) InterlockedExchange(&wait_auto_recorded, 1);
    }
    if (!automatic) return;

    // Terminal creation inserts at the front. Give an in-progress action
    // or an active pie's manual go-code priority over the new hold.
    void **items=wait_action_list((void *)(uintptr_t)regs->scratch[2],2);
    if (items && items[0]==entity && wait_active_action(items[1]) &&
        (!wait_active_pie(items[1]) || AT(int,items[1],w_action+w_code)!=w_no_code)) {
        items[0]=items[1];
        items[1]=entity;
    }
}


bool wait_keep_active_115(void *human) {
    if(!wait_pie_ready||!wait_creating||human!=wait_creating)return false;
    void **items=wait_action_list(human,1);
    return items&&wait_active_action(items[0]);
}

// Track player edits separately so the pie-aim hooks retain their origin record.
static bool wait_is_unedited_automatic(void *waypoint) {
    uint32_t id=AT(uint32_t,waypoint,off_id);
    return id<WAIT_ENTITY_LIMIT &&
           InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==waypoint &&
           !InterlockedCompareExchange(&wait_manual_code_edits[id],0,0);
}

static bool wait_is_coordination_code(int code) {
    for (unsigned i=0;i<4;i++) {
        if (code==w_codes[i]) return true;
    }
    return false;
}

static int wait_action_edit_read_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=0;
    regs->scratch[2]=0;
    // The edit receiver decodes a temporary sActionWP. RBX holds the
    // existing server waypoint at this call, before native replacement.
    if (!wait_pie_ready || regs->stack[0]!=wait_pie_image+WAIT_ACTION_EDIT_READ_RETURN ||
        !regs->rbx || !regs->rcx) return DK2ML_CALL_ORIGINAL;
    void *waypoint=(void *)(uintptr_t)regs->rbx;
    unsigned char *current=(unsigned char *)waypoint+w_action;
    int code=AT(int,current,w_code);
    int type=AT(int,current,w_atype);
    if (type>=4 && type<=6 && code==w_no_code && !(AT(unsigned,current,w_flags)&1)) {
        regs->scratch[2]=(uintptr_t)waypoint;
        regs->scratch[1]=regs->rcx;
        return DK2ML_CALL_ORIGINAL;
    }
    if (type==w_wait && (code==w_waitcode || wait_is_coordination_code(code)) &&
        wait_is_unedited_automatic(waypoint)) {
        regs->scratch[0]=(uintptr_t)current;
        regs->scratch[1]=regs->rcx;
    }
    return DK2ML_CALL_ORIGINAL;
}

static void wait_split_throw_edit(void *waypoint,void *incoming) {
    if (!wait_create_waypoint || !*server_slot || AT(int,incoming,w_code)!=w_no_code) return;
    void *current=(unsigned char *)waypoint+w_action;
    uint32_t owner=AT(uint32_t,current,w_ownerid);
    if (!owner || owner>=WAIT_ENTITY_LIMIT) return;
    void *human=AT(void *,*server_slot,0x2e8+owner*sizeof(void *));
    if (!human || AT(uint32_t,human,off_id)!=owner || !action_preserves_look(human,incoming)) return;
    int count=AT(int,human,w_actions+w_count);
    void **items=wait_action_list(human,1);
    if (!items || count>256) return;
    int index=0;
    while (index<count && items[index]!=waypoint) ++index;
    if (index==count) return;

    _Alignas(8) unsigned char grenade[0x54];
    memcpy(grenade,incoming,sizeof grenade);
    AT(unsigned,grenade,w_flags)&=~3u;
    AT(uint32_t,grenade,WAIT_REQUEST_STATE)=0;
    void *previous=wait_creating;
    wait_creating=human;
    void *created=wait_create_waypoint(human,AT(int,human,w_type),grenade,false,false);
    wait_creating=previous;
    if (created) memcpy(incoming,current,sizeof grenade);
}

static void wait_action_edit_read_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *waypoint=(void *)(uintptr_t)regs->scratch[2];
    void *incoming=(void *)(uintptr_t)regs->scratch[1];
    if (waypoint && AT(int,incoming,w_atype)==WAIT_GRENADE_ACTION)
        wait_split_throw_edit(waypoint,incoming);
    const void *current=(const void *)(uintptr_t)regs->scratch[0];
    if (!current) return;
    int type=AT(int,incoming,w_atype);
    if (type<4 || type>6) return;
    // A look edit can inherit the automatic hold's code and turn it into
    // a second active pie. Leave explicit changes to the code to the game.
    int code=AT(int,current,w_code);
    int incoming_code=AT(int,incoming,w_code);
    extern bool gameplay_diagnostics_enabled(void);
    if (gameplay_diagnostics_enabled()) {
        const void *waypoint=(const unsigned char *)current-w_action;
        api->Log("HOLD-EDIT owner=%u hold=%u code=%d look=%d incoming-code=%d result=%s",
                 AT(uint32_t,current,w_ownerid),AT(uint32_t,waypoint,off_id),code,type,
                 incoming_code,code==incoming_code?"preserved":"code changed");
    }
    if (code==incoming_code) memcpy(incoming,current,w_action_size);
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
    bool terminal=cursor>=count && regs->stack[0]==wait_pie_image+WAIT_STANDING_COLLISION_RETURN;
    // At rest the native caller only checks the first item. The next hold
    // can now become first if that item is a pie with no pending go-code.
    if (wait_active_pie(items[0]) && AT(int,items[0],w_action+w_code)==w_no_code &&
        wait_action_list(human,2) && (hold==items[1] || (terminal && hold==items[0])) &&
        (wait_is_automatic(items[1]) ||
         (items[1] && !(AT(unsigned,items[1],w_action+w_flags)&3) &&
          action_preserves_look(human,(unsigned char *)items[1]+w_action)))) {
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
    if(!gameplay_is_115(api))return;
    wait_pie_image=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-(0x1a67e0);
    void *create=api->ResolveSymbol("Human_Server::OnPlayerRequestedWaypointCreation");
    void *collision=api->ResolveSymbol("Human_Server::OnActionWaypointCollision");
    void *trigger=api->ResolveSymbol("ActionWP_Server::Trigger");
    void *throw_command=api->ResolveSymbol("Human_Server::ProcessCmdGrenadeThrow");
    if ((uintptr_t)throw_command!=wait_pie_image+0x2ef8e0 ||
        api->GetFieldOffset("Human_Server","m_moveFlags")!=0x1fc ||
        api->GetFieldOffset("Human_Server","m_lookLockOwner")!=0x200) return;
    w_flags=api->GetFieldOffset("sActionWP","flags");
    static const unsigned char replace_115[]={0x48,0x8b,0x87,0x30,0x15,0x00,0x00};
    static const unsigned char join_115[]={0x33,0xf6,0xeb,0x32};
    static const unsigned char create_call_115[]={0xe8,0xdb,0x06,0x01,0x00};
    static const unsigned char collision_call_115[]={0xe8,0x24,0x61,0x01,0x00};
    static const unsigned char edit_read_call_115[]={0xe8,0xae,0x25,0xf4,0xff};
    static const unsigned char edit_read_entry_115[]={0x40,0x53,0x56,0x57,0x41,0x56,0x48,0x83,0xec,0x28};
    void *edit_read=(void *)(wait_pie_image+0x20cd50);
    if ((uintptr_t)create!=wait_pie_image+(0x2f8c30) ||
        (uintptr_t)collision!=wait_pie_image+(0x2fa380) ||
        (uintptr_t)trigger!=wait_pie_image+(0x2cab10) ||
        ((memcmp((void *)(wait_pie_image+0x2f8f73),replace_115,sizeof replace_115) ||
         memcmp((void *)(wait_pie_image+0x2f8fdd),join_115,sizeof join_115) ||
         memcmp((void *)(wait_pie_image+0x2e8550),create_call_115,sizeof create_call_115) ||
         memcmp((void *)(wait_pie_image+0x2e4257),collision_call_115,sizeof collision_call_115) ||
         memcmp((void *)(wait_pie_image+WAIT_ACTION_EDIT_READ_RETURN-5),edit_read_call_115,sizeof edit_read_call_115) ||
         memcmp(edit_read,edit_read_entry_115,sizeof edit_read_entry_115))) ||
        api->GetFieldOffset("sActionWP","state")!=WAIT_REQUEST_STATE ||
        api->GetFieldOffset("sActionWP","targetId")!=4 ||
        w_action_size!=0x54 || w_flags!=0x34 || w_action!=0x13c ||
        w_actions!=0x1528 || w_list!=8 || w_count!=0x10 ||
        w_route!=0x148 || w_points!=0x28 || w_index!=0x14 ||
        api->GetEnumValue("eGoCode","GOCODE_NONE",&w_no_code)!=DK2ML_OK || w_no_code!=0) {
        api->Log("Wait for Clear: independent holds unavailable: native contract mismatch");
        return;
    }
    wait_create_waypoint=(void *(*)(void *,int,void *,bool,bool))create;
    wait_trigger=(void (*)(void *))trigger;
    wait_pie_ready=
        api->CreateSafeHook(throw_command,wait_throw_turn_pre,wait_throw_turn_post,NULL)==DK2ML_OK &&
        api->EnableHook(throw_command)==DK2ML_OK &&
        api->CreateSafeHook(collision,wait_collision_pre,wait_collision_post,NULL)==DK2ML_OK &&
        api->EnableHook(collision)==DK2ML_OK &&
        api->CreateSafeHook(create,wait_create_pre,wait_create_post,NULL)==DK2ML_OK &&
        api->EnableHook(create)==DK2ML_OK &&
        api->CreateSafeHook(edit_read,wait_action_edit_read_pre,wait_action_edit_read_post,NULL)==DK2ML_OK &&
        api->EnableHook(edit_read)==DK2ML_OK;
    if(wait_pie_ready){
        wait_replace_resume_115=wait_pie_image+0x2f8f7a;
        wait_replace_skip_115=wait_pie_image+0x2f8fdd;
        wait_pie_ready=contact_patch_115(wait_pie_image+0x2f8f73,replace_115,wait_replace_115_bridge);
    }
    if(!wait_pie_ready)api->Log("Wait for Clear: independent hold hook installation failed.");
}
#else
static const bool wait_pie_ready=false;
static bool wait_suppressing(void *human) { (void)human; return false; }
static bool wait_is_unedited_automatic(void *waypoint) { (void)waypoint; return false; }
static int wait_creation_tag(void) { return 0; }
static void wait_pie_reset(void) {}
static void wait_pie_init(void) {}
#endif
