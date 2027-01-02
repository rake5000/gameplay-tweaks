#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
enum {
    WAIT_MOVE_FLAGS = 0x1fc,
    WAIT_LOOK_OWNER = 0x200,
    WAIT_AIM_IN_DIR = 0x04,
    WAIT_LOCK_VIEW_DIR = 0x08,
    WAIT_LOCK_AIM_DIR = 0x10,
    WAIT_AIM_DIRECTION = 0x234,
    WAIT_HEAD_DIRECTION = 0x25c,
    WAIT_BRAIN = 0x14c0,
    WAIT_BRAIN_TYPE = 0x10,
    WAIT_PLAYER_BRAIN = 2,
    WAIT_FIREARM_TARGET = 0x58
};

static bool wait_aim_ready;
/* Optional read-only observer: 0=entry, 1=blend, 2=protect. */
static void (*wait_aim_observer)(void *,int);
static void *(*wait_aim_owner)(void *);
static void (*reload_look_in_direction)(void *,const ContactPoint *);
static void (*wait_aim_in_direction)(void *,const ContactPoint *);
static void (*wait_pie_direction)(const void *,ContactPoint *,float *);

static void preserved_look_log(const char *event,const PreservedLook *pair,
                               uint32_t copy,uint32_t replacement) {
    extern bool gameplay_diagnostics_enabled(void);
    if (gameplay_diagnostics_enabled())
        api->Log("PIE-PRESERVE %s owner=%u source=%u copy=%u replacement=%u",
                 event,pair->owner,pair->source,copy,replacement);
}

// Only inspect live queue entries. A saved pointer is an identity check, never
// a reason to dereference a waypoint that may already have been deleted.
static void replace_preserved_look(void *human,void *replacement) {
    if (!human || !clear_delete_waypoint || AT(int,human,w_type)!=w_good) return;
    uint32_t owner=AT(uint32_t,human,off_id);
    uint32_t id=AT(uint32_t,replacement,off_id);
    unsigned char *action=(unsigned char *)replacement+w_action;
    int type=AT(int,action,w_atype);
    if (!owner || !id || type<4 || type>6 || AT(uint32_t,action,w_ownerid)!=owner ||
        AT(int,action,w_code)!=w_no_code || (AT(unsigned,action,w_flags)&17)) return;
    int anchor=AT(int,action,w_wpindex);
    int cursor=AT(int,human,w_route+w_index);
    void **items=wait_action_list(human,2);
    int count=AT(int,human,w_actions+w_count);
    if (!items || count>4096) return;
    int at=0;
    while (at<count && items[at]!=replacement) ++at;
    if (at==count) return;
    for (int i=count-1;i>=0;i--) {
        void *copy=items[i];
        if (!copy || copy==replacement) continue;
        uint32_t copy_id=AT(uint32_t,copy,off_id);
        if (!copy_id || copy_id>=WAIT_ENTITY_LIMIT) continue;
        PreservedLook *pair=&preserved_looks[copy_id];
        if (pair->copy!=copy || pair->server!=*server_slot || pair->human!=human ||
            pair->owner!=owner || AT(uint32_t,copy,w_action+w_ownerid)!=owner) continue;
        int kind=AT(int,copy,w_action+w_atype);
        if (kind<4 || kind>6 || AT(int,copy,w_action+w_code)!=w_no_code ||
            (AT(unsigned,copy,w_action+w_flags)&17)) continue;
        int saved_anchor=AT(int,copy,w_action+w_wpindex);
        // The throw may already have become a synchronization marker. Its
        // replacement can still refer to the original route index after moving.
        bool current=anchor==cursor || (anchor<cursor && (id==pair->source || wait_active_pie(replacement)));
        if (anchor!=saved_anchor && !(current && saved_anchor<=cursor && wait_active_pie(copy))) continue;

        uint32_t *lock=&AT(uint32_t,human,WAIT_LOOK_OWNER);
        bool owned=*lock==copy_id;
        preserved_look_log("superseded",pair,copy_id,id);
        clear_delete_waypoint(human,copy);
        items=wait_action_list(human,1);
        bool removed=items && AT(int,human,w_actions+w_count)==count-1;
        bool replacement_live=false;
        if (removed) {
            for (int j=0;j<count-1;j++) {
                if (items[j]==copy) removed=false;
                if (items[j]==replacement) replacement_live=true;
            }
        }
        if (!removed || !replacement_live) {
            preserved_look_log("delete-failed",pair,copy_id,id);
            return;
        }
        preserved_look_log("deleted",pair,copy_id,id);
        *pair=(PreservedLook){0};
        if (owned && (*lock==copy_id || !*lock)) {
            if (wait_active_pie(replacement)) *lock=id;
            else {
                *lock=0;
                AT(unsigned,human,WAIT_MOVE_FLAGS)&=~WAIT_LOCK_VIEW_DIR;
            }
        }
        return;
    }
}

// OnClientChangedAction keeps the same entity throughout a grenade drag.
// Snapshot only a live look and let the native edit commit before inserting
// its successor. Subsequent target updates see a grenade, never a look.
void gameplay_look_edit(DK2ML_Regs *regs,bool before) {
    static _Thread_local _Alignas(8) unsigned char saved[0x54];
    static _Thread_local bool busy;
    void *waypoint=(void *)(uintptr_t)regs->scratch[0];
    unsigned char *action=(unsigned char *)waypoint+w_action;
    if (before) {
        regs->scratch[2]=0;
        if (busy || !wait_pie_ready || !wait_aim_owner || !wait_create_waypoint) return;
        regs->scratch[2]=2; // The throw or its sync marker can become a look again.
        int type=AT(int,action,w_atype);
        if (type<4 || type>6 || AT(int,action,w_code)!=w_no_code ||
            (AT(unsigned,action,w_flags)&17)) return;
        memcpy(saved,action,sizeof saved);
        busy=true;
        regs->scratch[2]=1;
        return;
    }
    if (!regs->scratch[2]) return;
    int type=AT(int,action,w_atype);
    uint32_t edited=AT(uint32_t,waypoint,off_id);
    bool snapshot=regs->scratch[2]==1;
    if (snapshot) busy=false;
    // Route edits can resend an unchanged look. Only a new aim, target,
    // go-code or action makes that copy independent of the throw.
    if (snapshot && type==AT(int,saved,w_atype) &&
        AT(int,action,w_code)==AT(int,saved,w_code) &&
        !memcmp(action+4,saved+4,sizeof(uint32_t)+sizeof(ContactPoint))) return;
    if (edited<WAIT_ENTITY_LIMIT && preserved_looks[edited].copy==waypoint) {
        preserved_look_log("manual-edit",&preserved_looks[edited],edited,edited);
        preserved_looks[edited]=(PreservedLook){0};
    }
    if (type>=4 && type<=6) {
        replace_preserved_look(wait_aim_owner(waypoint),waypoint);
        return;
    }
    if (!snapshot) return;
    _Alignas(8) unsigned char look[0x54];
    memcpy(look,saved,sizeof look);
    if ((type!=1 && type!=WAIT_GRENADE_ACTION) || (AT(unsigned,action,w_flags)&17) ||
        AT(int,action,w_code)!=w_no_code) return;
    void *human=wait_aim_owner(waypoint);
    if (!human || AT(int,human,w_type)!=w_good ||
        AT(uint32_t,human,off_id)!=AT(uint32_t,look,w_ownerid) ||
        AT(uint32_t,action,w_ownerid)!=AT(uint32_t,look,w_ownerid)) return;
    void **items=wait_action_list(human,1);
    int count=AT(int,human,w_actions+w_count);
    if (!items || count>=256) return;
    int index=0;
    while (index<count && items[index]!=waypoint) ++index;
    if (index==count) return;

    // A look placed while paused may not have triggered yet. Only arm it
    // at the trooper's current position, never ahead of the route cursor.
    if (!index && AT(int,look,w_wpindex)<=AT(int,human,w_route+w_index))
        AT(unsigned,look,w_flags)|=2;
    void *previous=wait_creating;
    wait_creating=human;
    void *created=wait_create_waypoint(human,AT(int,human,w_type),look,false,false);
    wait_creating=previous;
    if (!created || created==waypoint) return;

    // Creation can reallocate the list and either prepend or append the look.
    items=wait_action_list(human,2);
    count=AT(int,human,w_actions+w_count);
    if (!items || count>256) return;
    int from=-1,at=-1;
    for (int i=0;i<count;++i) {
        if (items[i]==waypoint) at=i;
        if (items[i]==created) from=i;
    }
    if (from<0 || at<0) return;
    if (from<at) {
        memmove(items+from,items+from+1,(at-from)*sizeof *items);
        items[at]=created;
    } else if (from>at+1) {
        memmove(items+at+2,items+at+1,(from-at-1)*sizeof *items);
        items[at+1]=created;
    }
    uint32_t copy_id=AT(uint32_t,created,off_id);
    if (copy_id && copy_id<WAIT_ENTITY_LIMIT) {
        preserved_looks[copy_id]=(PreservedLook){*server_slot,human,created,
                                                AT(uint32_t,human,off_id),edited};
        preserved_look_log("created",&preserved_looks[copy_id],copy_id,0);
    }
    if (AT(unsigned,look,w_flags)&2) {
        AT(unsigned,created,w_action+w_flags)|=2;
        uint32_t id=AT(uint32_t,waypoint,off_id);
        if (id && AT(uint32_t,human,WAIT_LOOK_OWNER)==id)
            AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,created,off_id);
    }
}

static void wait_set_direction(void *interpolator,ContactPoint direction) {
    // DirectionInterpolator::SetAll is inlined on 114-B. Preserve acceleration.
    ContactPoint *directions=interpolator;
    directions[0]=direction;
    directions[1]=direction;
    directions[2]=direction;
}

static bool wait_has_live_target(void *brain) {
    void *target=AT(void *,brain,WAIT_FIREARM_TARGET);
    return target && AT(float,target,off_health)>0.0f;
}

static bool wait_can_follow_pie(void *human,void *pie) {
    if (!human || (AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_AIM_DIR) ||
        !wait_active_pie(pie) ||
        AT(uint32_t,pie,off_id)!=AT(uint32_t,human,WAIT_LOOK_OWNER)) return false;
    void *brain=AT(void *,human,WAIT_BRAIN);
    return brain && AT(int,brain,WAIT_BRAIN_TYPE)==WAIT_PLAYER_BRAIN &&
           !wait_has_live_target(brain);
}

static void *wait_pie_aim_action(void *human,void *hold) {
    if (!human) return NULL;
    void **items=wait_action_list(human,2);
    return items && items[0]==hold && wait_can_follow_pie(human,items[1])
           ? (unsigned char *)items[1]+w_action : NULL;
}

static bool wait_read_pie_direction(const void *action,ContactPoint *direction) {
    ContactPoint aim={0};
    float distance=0;
    wait_pie_direction(action,&aim,&distance);
    float length=hypotf(aim.x,aim.z);
    if (!isfinite(length) || length<=0.0001f) return false;
    *direction=(ContactPoint){aim.x/length,0,aim.z/length};
    return true;
}

static bool wait_pie_aim_direction(void *human,void *hold,ContactPoint *direction) {
    const void *action=wait_pie_aim_action(human,hold);
    return action && wait_read_pie_direction(action,direction);
}

static int wait_aim_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_aim_ready) return DK2ML_CALL_ORIGINAL;
    void *hold=(void *)(uintptr_t)regs->rcx;
    if (AT(int,hold,w_action+w_atype)!=w_wait ||
        AT(int,hold,w_action+w_code)!=w_waitcode || !wait_active_action(hold))
        return DK2ML_CALL_ORIGINAL;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (id<WAIT_ENTITY_LIMIT &&
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==hold) {
        regs->scratch[0]=regs->rcx;
        regs->scratch[1]=id;
        regs->scratch[2]=(uint16_t)AT(int16_t,hold,w_action+w_clear);
    }
    return DK2ML_CALL_ORIGINAL;
}

static void (*wait_aim_release_observer)(void *hold,int16_t before,int16_t after);

static void wait_aim_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *hold=(void *)(uintptr_t)regs->scratch[0];
    if (!hold) return;

    int16_t before=(int16_t)regs->scratch[2];
    int16_t after=AT(int16_t,hold,w_action+w_clear);
    int code=AT(int,hold,w_action+w_code);
    volatile LONG *recovering=&wait_aim_recovering[regs->scratch[1]];
    if (code==w_waitcode && after>before) {
        // Native combat reset the clear timer. A later countdown may recover again.
        InterlockedExchange(recovering,0);
        return;
    }
    bool complete=code==w_no_code && (uint8_t)regs->rax;
    if (complete && wait_aim_release_observer)
        wait_aim_release_observer(hold,before,after);
    bool countdown=code==w_waitcode && after<before &&
                   !InterlockedCompareExchange(recovering,0,0);
    if (!complete && !countdown) return;

    void *human=wait_aim_owner(hold);
    ContactPoint direction;
    if (!wait_pie_aim_direction(human,hold,&direction)) return;
    if (countdown) {
        // Start the native aim blend while the operator is still waiting.
        wait_aim_in_direction(human,&direction);
        InterlockedExchange(recovering,1);
        return;
    }

    wait_set_direction((unsigned char *)human+WAIT_AIM_DIRECTION,direction);
    wait_set_direction((unsigned char *)human+WAIT_HEAD_DIRECTION,direction);
}

/* Keep the same pie through the released hold and its native sync waypoint.
 * The following pie and normal movement take over as soon as these leave. */
enum { WAIT_SYNC_ACTION = 18, WAIT_SYNC_AIM_MS = 120 };
typedef struct {
    void *server;
    void *human;
    void *hold;
    void *barrier;
    uint32_t hold_id;
    uint32_t barrier_id;
    uint32_t pie_id;
    uint32_t deadline;
} WaitAimRelease;
static WaitAimRelease wait_aim_releases[WAIT_ENTITY_LIMIT];

static int wait_aim_release_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_aim_ready) return DK2ML_CALL_ORIGINAL;
    void *hold=(void *)(uintptr_t)regs->rcx;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (AT(int,hold,w_action+w_atype)==w_wait && id<WAIT_ENTITY_LIMIT &&
        wait_is_coordination_code(AT(int,hold,w_action+w_code)) &&
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==hold)
        regs->scratch[0]=regs->rcx;
    return DK2ML_CALL_ORIGINAL;
}

static void wait_aim_record_release(void *human,bool from_release_hook) {
    if (!wait_aim_ready) return;
    void *server=*server_slot;
    if (!server || !human) return;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return;
    void **items=wait_action_list(human,2);
    void *hold=items?items[0]:NULL;
    if (!hold || AT(int,hold,w_action+w_atype)!=w_wait ||
        AT(int,hold,w_action+w_code)!=w_no_code) return;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (id>=WAIT_ENTITY_LIMIT ||
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)!=hold ||
        (!from_release_hook && !wait_is_unedited_automatic(hold))) return;

    void *barrier=items[1];
    if (barrier && AT(int,barrier,w_action+w_atype)==WAIT_SYNC_ACTION) {
        if (!wait_action_list(human,3) || !wait_can_follow_pie(human,items[2])) return;
    } else {
        if (!from_release_hook || !wait_can_follow_pie(human,items[1])) return;
        barrier=NULL;
    }

    uint32_t now=AT(uint32_t,server,off_time);
    uint32_t pie=AT(uint32_t,human,WAIT_LOOK_OWNER);
    WaitAimRelease *release=&wait_aim_releases[owner];
    if (release->server==server && release->human==human && release->hold==hold &&
        release->hold_id==id && release->pie_id==pie) {
        // Sync may be inserted after DisableGoCode returns. Keep the original deadline.
        if (barrier && !release->barrier && release->deadline-now<=WAIT_SYNC_AIM_MS) {
            release->barrier=barrier;
            release->barrier_id=AT(uint32_t,barrier,off_id);
        }
        return;
    }
    *release=(WaitAimRelease){
        .server=server,.human=human,.hold=hold,.barrier=barrier,.hold_id=id,
        .barrier_id=barrier?AT(uint32_t,barrier,off_id):0,
        .pie_id=pie,.deadline=now+WAIT_SYNC_AIM_MS
    };
}

static void wait_aim_release_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *hold=(void *)(uintptr_t)regs->scratch[0];
    if (!hold) return;
    void *human=wait_aim_owner(hold);
    void **items=human?wait_action_list(human,2):NULL;
    if (items && items[0]==hold) wait_aim_record_release(human,true);
}

static bool wait_aim_releasing(void *human,void *first) {
    void *server=*server_slot;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (!server || !first || owner>=WAIT_ENTITY_LIMIT) return false;
    const WaitAimRelease *release=&wait_aim_releases[owner];
    if (release->server!=server || release->human!=human ||
        release->deadline-AT(uint32_t,server,off_time)>WAIT_SYNC_AIM_MS ||
        AT(uint32_t,human,WAIT_LOOK_OWNER)!=release->pie_id) return false;
    uint32_t id=AT(uint32_t,first,off_id);
    bool at_hold=first==release->hold && id==release->hold_id &&
                 AT(int,first,w_action+w_code)==w_no_code;
    bool at_barrier=first==release->barrier && id==release->barrier_id;
    if (!at_hold && !at_barrier) return false;
    int pie_index=at_hold && release->barrier ? 2 : 1;
    void **items=wait_action_list(human,pie_index+1);
    return items && (pie_index==1 || items[1]==release->barrier) &&
           wait_can_follow_pie(human,items[pie_index]);
}

typedef struct {
    void *human,*hold,*pie;
    uint32_t hold_id,pie_id;
} WaitCombatPie;
static WaitCombatPie wait_combat_pies[WAIT_ENTITY_LIMIT];
static void (*wait_recovery_observer)(void *human,void *hold,void *pie,const char *reason);

static bool wait_aim_restore_combat_pie(void *human,void *hold,void *pie) {
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return false;
    WaitCombatPie *previous=&wait_combat_pies[owner];
    void *brain=AT(void *,human,WAIT_BRAIN);
    uint32_t lock=AT(uint32_t,human,WAIT_LOOK_OWNER);
    if (!hold || !wait_active_pie(pie) || !brain ||
        AT(int,brain,WAIT_BRAIN_TYPE)!=WAIT_PLAYER_BRAIN ||
        (AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_AIM_DIR)) {
        if (wait_recovery_observer && (previous->pie || (hold && pie)))
            wait_recovery_observer(human,hold,pie,!hold?"hold-ended":
                !wait_active_pie(pie)?"pie-inactive":
                !brain || AT(int,brain,WAIT_BRAIN_TYPE)!=WAIT_PLAYER_BRAIN?"no-player-brain":"aim-locked");
        *previous=(WaitCombatPie){0};
        return false;
    }
    uint32_t hold_id=AT(uint32_t,hold,off_id),pie_id=AT(uint32_t,pie,off_id);
    if (previous->human!=human || previous->hold!=hold || previous->pie!=pie ||
        previous->hold_id!=hold_id || previous->pie_id!=pie_id || (lock && lock!=pie_id))
        *previous=(WaitCombatPie){0};
    if (wait_has_live_target(brain)) {
        if (wait_recovery_observer) wait_recovery_observer(human,hold,pie,"combat-target");
        if (lock==pie_id) *previous=(WaitCombatPie){human,hold,pie,hold_id,pie_id};
        return false;
    }
    if (!previous->pie || lock) {
        if (wait_recovery_observer)
            wait_recovery_observer(human,hold,pie,lock==pie_id?"already-locked":
                                   lock?"other-owner":"no-matching-combat-pie");
        return false;
    }

    // Combat cleanup can drop the lock again during the same clear countdown.
    // Keep the observed pair until the hold, pie or lock owner changes.
    ContactPoint direction;
    bool valid=wait_read_pie_direction((unsigned char *)pie+w_action,&direction);
    if (!valid || AT(int,hold,w_action+w_code)!=w_waitcode)
        *previous=(WaitCombatPie){0};
    if (!valid) {
        if (wait_recovery_observer) wait_recovery_observer(human,hold,pie,"invalid-direction");
        return false;
    }
    AT(uint32_t,human,WAIT_LOOK_OWNER)=pie_id;
    if (wait_recovery_observer) wait_recovery_observer(human,hold,pie,"restored");
    if (wait_aim_observer) wait_aim_observer(human,1);
    wait_aim_in_direction(human,&direction);
    if (AT(int,hold,w_action+w_code)==w_waitcode)
        InterlockedExchange(&wait_aim_recovering[hold_id],1);
    return true;
}

static void wait_aim_reset(void) {
    memset(preserved_looks,0,sizeof preserved_looks);
    memset(wait_combat_pies,0,sizeof wait_combat_pies);
    memset(wait_aim_releases,0,sizeof wait_aim_releases);
}

/* The same waypoint may be edited in place, replaced or deleted between ticks.
   Read only the executing order, including a look behind the reload/run marker. */
static bool follow_reload_look(void *human) {
    void **items=wait_action_list(human,1);
    if (!items || !items[0]) return false;
    void *look=items[0];
    int type=AT(int,look,w_action+w_atype);
    bool native_reload=false;
    if ((type==1 || type==8) && AT(int,look,w_action+w_code)==w_no_code &&
        wait_active_action(look) && wait_action_list(human,2)) {
        int state=AT(int,look,w_action+WAIT_REQUEST_STATE);
        native_reload=type==1 && state>=1 && state<=3 &&
                      AT(uint32_t,look,w_action+w_ownerid)==AT(uint32_t,human,off_id);
        look=items[1];
    }
    if (!wait_active_pie(look) || AT(int,look,w_action+w_code)!=w_no_code ||
        AT(uint32_t,look,w_action+w_ownerid)!=AT(uint32_t,human,off_id) ||
        !gameplay_reload_allows_look((uintptr_t)human)) return false;

    unsigned *flags=(unsigned *)((unsigned char *)human+WAIT_MOVE_FLAGS);
    uint32_t owner=AT(uint32_t,human,WAIT_LOOK_OWNER);
    if (owner && owner!=AT(uint32_t,look,off_id)) return false;
    unsigned locks=*flags&(WAIT_LOCK_VIEW_DIR|WAIT_LOCK_AIM_DIR);
    // ActionReload owns both anonymous locks while stopped. Other actions
    // retain exclusive control of their aim and any anonymous view lock.
    bool reload_locked=native_reload && !owner && locks==(WAIT_LOCK_VIEW_DIR|WAIT_LOCK_AIM_DIR);
    if (!reload_locked && ((locks&WAIT_LOCK_AIM_DIR) || (!owner && locks))) return false;
    void *brain=AT(void *,human,WAIT_BRAIN);
    if (!brain || AT(int,brain,WAIT_BRAIN_TYPE)!=WAIT_PLAYER_BRAIN ||
        wait_has_live_target(brain)) return false;

    ContactPoint direction;
    if (!wait_read_pie_direction((unsigned char *)look+w_action,&direction)) return false;
    // CmdLookInDirection ignores locked views. Borrow only this order's lock
    // for the call and leave ownership and normal waypoint retirement intact.
    unsigned view_lock=*flags&WAIT_LOCK_VIEW_DIR;
    *flags&=~WAIT_LOCK_VIEW_DIR;
    reload_look_in_direction(human,&direction);
    *flags|=view_lock;
    if (reload_locked) *flags&=~WAIT_LOCK_AIM_DIR;
    wait_aim_in_direction(human,&direction);
    *flags|=locks&WAIT_LOCK_AIM_DIR;
    return true;
}

static int wait_aim_orientation_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_aim_ready) return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    if (wait_aim_observer) wait_aim_observer(human,0);
    if (follow_reload_look(human)) return DK2ML_CALL_ORIGINAL;
    unsigned *flags=(unsigned *)((unsigned char *)human+WAIT_MOVE_FLAGS);
    void **items=wait_action_list(human,2);
    void *hold=items?items[0]:NULL;
    void *automatic=NULL;
    if (hold && AT(int,hold,w_action+w_atype)==w_wait && wait_active_action(hold)) {
        uint32_t id=AT(uint32_t,hold,off_id);
        int code=AT(int,hold,w_action+w_code);
        if (id<WAIT_ENTITY_LIMIT && (code==w_waitcode || wait_is_coordination_code(code)) &&
            InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==hold)
            automatic=hold;
    }
    if (wait_aim_restore_combat_pie(human,automatic,automatic?items[1]:NULL) ||
        (*flags&(WAIT_AIM_IN_DIR|WAIT_LOCK_AIM_DIR))) return DK2ML_CALL_ORIGINAL;
    wait_aim_record_release(human,false);
    if (!wait_aim_releasing(human,hold)) {
        if (!automatic) return DK2ML_CALL_ORIGINAL;
        uint32_t id=AT(uint32_t,hold,off_id);
        int code=AT(int,hold,w_action+w_code);
        if (wait_is_coordination_code(code)) {
            ContactPoint direction;
            if (!wait_pie_aim_direction(human,hold,&direction)) return DK2ML_CALL_ORIGINAL;
            ContactPoint goal=AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x18);
            float dx=goal.x-direction.x,dy=goal.y-direction.y,dz=goal.z-direction.z;
            if (dx*dx+dy*dy+dz*dz>0.0004f) {
                // Combat left a different aim goal. Start the native blend once
                // the operator is free to aim at the pie again.
                if (wait_aim_observer) wait_aim_observer(human,1);
                wait_aim_in_direction(human,&direction);
                return DK2ML_CALL_ORIGINAL;
            }
        } else if (code!=w_waitcode || !InterlockedCompareExchange(&wait_aim_recovering[id],0,0) ||
                   !wait_pie_aim_action(human,hold)) return DK2ML_CALL_ORIGINAL;
    }

    // The native orientation update otherwise replaces settled aim and head
    // goals with travel direction, even while the pie owns the look lock.
    if (wait_aim_observer) wait_aim_observer(human,2);
    regs->scratch[0]=(uintptr_t)flags;
    *flags|=WAIT_AIM_IN_DIR;
    return DK2ML_CALL_ORIGINAL;
}

static void wait_aim_orientation_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    unsigned *flags=(unsigned *)(uintptr_t)regs->scratch[0];
    if (flags) *flags&=~WAIT_AIM_IN_DIR;
}

static void wait_aim_init(void) {
    if (!wait_pie_ready) return;
    void *timer=api->ResolveSymbol("ActionWP_Server::ActionWaitForGoCode");
    void *owner=api->ResolveSymbol("ActionWP_Server::GetOwner");
    void *direction=api->ResolveSymbol("sActionWP::GetLookAtDir");
    void *look=api->ResolveSymbol("Human_Server::CmdLookInDirection");
    void *aim=api->ResolveSymbol("Human_Server::CmdAimInDirection");
    void *orientation=api->ResolveSymbol("Human_Server::UpdateOrientationOnWaypoints");
    void *release=api->ResolveSymbol("ActionWP_Server::DisableGoCode");
    static const unsigned char fallback_115[]={0xf6,0x83,0xfc,0x01,0x00,0x00,0x14};
    if ((uintptr_t)look!=wait_pie_image+0x2eab30 ||
        (uintptr_t)timer!=wait_pie_image+(0x2cffd0) || (uintptr_t)owner!=wait_pie_image+(0x2caac0) ||
        (uintptr_t)direction!=wait_pie_image+(0x20d540) || (uintptr_t)aim!=wait_pie_image+(0x2eab90) ||
        (uintptr_t)orientation!=wait_pie_image+(0x2e4f20) || (uintptr_t)release!=wait_pie_image+(0x2d00f0) ||
        (memcmp((void *)(wait_pie_image+0x2e558d),fallback_115,sizeof fallback_115)) ||
        w_clear!=0x50 ||
        api->GetFieldOffset("Human_Server","m_moveFlags")!=WAIT_MOVE_FLAGS ||
        api->GetFieldOffset("Human_Server","m_lookLockOwner")!=WAIT_LOOK_OWNER ||
        api->GetFieldOffset("Human_Server","m_aimDirection")!=WAIT_AIM_DIRECTION ||
        api->GetFieldOffset("Human_Server","m_headDirection")!=WAIT_HEAD_DIRECTION ||
        api->GetFieldOffset("Human_Server","m_pBrain")!=WAIT_BRAIN ||
        api->GetFieldOffset("AI::Brain","m_eBrainType")!=WAIT_BRAIN_TYPE ||
        api->GetFieldOffset("AI::BrainPlayer","m_currentTarget")!=WAIT_FIREARM_TARGET ||
        api->GetFieldOffset("AI::sFirearmTarget","pHuman")!=0 ||
        api->GetFieldOffset("DirectionInterpolator","current")!=0x0c ||
        api->GetFieldOffset("DirectionInterpolator","next")!=0x18 ||
        api->GetFieldOffset("DirectionInterpolator","fAcceleration")!=0x24 ||
        api->GetTypeSize("DirectionInterpolator")!=0x28) {
        api->Log("Wait for Clear: pie aim handoff unavailable (native contract mismatch)");
        return;
    }
    wait_aim_owner=(void *(*)(void *))owner;
    reload_look_in_direction=(void (*)(void *,const ContactPoint *))look;
    wait_aim_in_direction=(void (*)(void *,const ContactPoint *))aim;
    wait_pie_direction=(void (*)(const void *,ContactPoint *,float *))direction;
    wait_aim_ready=api->CreateSafeHook(timer,wait_aim_pre,wait_aim_post,NULL)==DK2ML_OK &&
                   api->EnableHook(timer)==DK2ML_OK &&
                   api->CreateSafeHook(orientation,wait_aim_orientation_pre,wait_aim_orientation_post,NULL)==DK2ML_OK &&
                   api->EnableHook(orientation)==DK2ML_OK &&
                   api->CreateSafeHook(release,wait_aim_release_pre,wait_aim_release_post,NULL)==DK2ML_OK &&
                   api->EnableHook(release)==DK2ML_OK;
    if(!wait_aim_ready)api->Log("Wait for Clear: pie aim handoff hook installation failed.");
}
#else
static void wait_aim_init(void) {}
static void wait_aim_reset(void) {}
#endif
