#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
/* Optional, read-only #24 instrumentation. The enclosing update is observed
 * even if an earlier plugin skips UpdateOrientationOnWaypoints. */
enum { WAIT_FACING_LIMIT=600, WAIT_FACING_SAMPLE_MS=64 };
typedef struct {
    uint32_t id;
    int type,code;
    unsigned flags;
} WaitFacingAction;
typedef struct {
    uint32_t hold,pie,lock,target;
    int timer,cursor,count;
    unsigned flags;
    long recovery;
    bool target_alive;
    WaitFacingAction queue[3];
    ContactPoint body,look_goal,aim,aim_goal,head,pie_direction;
} WaitFacingSample;
typedef struct {
    void *server,*human;
    uint32_t tick,observed_lock,diverging_pie,diverging_since;
    uint32_t decision_hold,decision_pie;
    const char *decision;
    bool divergence_reported;
    bool before_valid,last_valid;
    unsigned entries,blends,protects;
    WaitFacingSample before,last;
} WaitFacingState;

static bool wait_facing_ready;
static unsigned wait_facing_lines;
static WaitFacingState wait_facing_states[WAIT_ENTITY_LIMIT];

// Copy names on the client thread. Server callbacks never follow client pointers.
typedef struct { char text[52]; } WaitName;
static WaitName wait_names[WAIT_ENTITY_LIMIT];
static SRWLOCK wait_name_lock=SRWLOCK_INIT;
static bool wait_names_ready;
static const char *(*wait_localize)(const char *,bool,const char *);

static WaitName wait_name(uint32_t owner) {
    WaitName name={"?"};
    if (owner>=WAIT_ENTITY_LIMIT) return name;
    AcquireSRWLockShared(&wait_name_lock);
    if (wait_names[owner].text[0]) name=wait_names[owner];
    ReleaseSRWLockShared(&wait_name_lock);
    return name;
}

static void wait_cache_name(void *human) {
    uint32_t owner=AT(uint32_t,human,off_id);
    if (!owner || owner>=WAIT_ENTITY_LIMIT) return;
    AcquireSRWLockShared(&wait_name_lock);
    bool cached=wait_names[owner].text[0]!=0;
    ReleaseSRWLockShared(&wait_name_lock);
    if (cached) return;
    const char *name=(const char *)human+0x220;
    if (!*name || !memchr(name,0,sizeof(WaitName))) return;
    if (*name=='@' && wait_localize) {
        const char *translated=wait_localize(name,false,NULL);
        if (translated && *translated && strnlen(translated,sizeof(WaitName))<sizeof(WaitName))
            name=translated;
    }
    WaitName copy={0};
    for (unsigned i=0;name[i] && i<sizeof copy.text-1;i++)
        copy.text[i]=(unsigned char)name[i]<32?' ':name[i];
    AcquireSRWLockExclusive(&wait_name_lock);
    wait_names[owner]=copy;
    ReleaseSRWLockExclusive(&wait_name_lock);
    api->Log("PIE-OWNER owner=%u name=%s",owner,copy.text);
}

typedef struct {
    void *server,*human,*pie;
    uint32_t pie_id,hold_id;
    bool left_queue,completed;
} WaitPieLifecycle;
static WaitPieLifecycle wait_pie_lifecycles[WAIT_ENTITY_LIMIT];

static void wait_pie_lifecycle_log(const char *event,uint32_t owner,
                                  const WaitPieLifecycle *tracked,int detail,int extra) {
    api->Log("PIE-LIFECYCLE %s t=%u wall=%llu owner=%u name=%s hold=%u pie=%u detail=%d extra=%d",
        event,AT(uint32_t,tracked->server,off_time),(unsigned long long)GetTickCount64(),
        owner,wait_name(owner).text,tracked->hold_id,tracked->pie_id,detail,extra);
}

static void wait_pie_lifecycle_track(void *human,uint32_t owner,uint32_t hold_id,uint32_t pie_id) {
    if (!hold_id || !pie_id) return;
    WaitPieLifecycle *tracked=&wait_pie_lifecycles[owner];
    if (tracked->server==*server_slot && tracked->human==human &&
        tracked->hold_id==hold_id && tracked->pie_id==pie_id) return;
    int count=AT(int,human,w_actions+w_count);
    void **items=wait_action_list(human,1);
    if (count<=0 || count>4096 || !items) return;
    for (int i=0;i<count;i++) {
        void *item=items[i];
        if (!item || AT(uint32_t,item,off_id)!=pie_id) continue;
        *tracked=(WaitPieLifecycle){
            .server=*server_slot,.human=human,.pie=item,.pie_id=pie_id,.hold_id=hold_id
        };
        wait_pie_lifecycle_log("track",owner,tracked,i,AT(int,item,w_action+w_atype));
        return;
    }
}

static void wait_pie_lifecycle_check_queue(void *human,uint32_t owner) {
    WaitPieLifecycle *tracked=&wait_pie_lifecycles[owner];
    if (!tracked->pie || tracked->server!=*server_slot ||
        tracked->human!=human || tracked->left_queue) return;
    int count=AT(int,human,w_actions+w_count);
    void **items=wait_action_list(human,1);
    if (count<0 || count>4096 || (count && !items)) return;
    for (int i=0;i<count;i++)
        if (items[i]==tracked->pie && AT(uint32_t,items[i],off_id)==tracked->pie_id) return;
    tracked->left_queue=true;
    wait_pie_lifecycle_log("left-server-queue",owner,tracked,tracked->completed,count);
}

static void wait_pie_lifecycle_release(void *hold,int16_t before,int16_t after) {
    if (!*server_slot) return;
    void *human=wait_aim_owner(hold);
    if (!human) return;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return;
    WaitPieLifecycle *tracked=&wait_pie_lifecycles[owner];
    if (tracked->server==*server_slot && tracked->human==human &&
        tracked->hold_id==AT(uint32_t,hold,off_id))
        wait_pie_lifecycle_log("wait-released",owner,tracked,before,after);
}

static int wait_pie_lifecycle_end_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *pie=(void *)(uintptr_t)regs->rcx;
    if (!pie || !*server_slot) return DK2ML_CALL_ORIGINAL;
    int type=AT(int,pie,w_action+w_atype);
    if (type<4 || type>6) return DK2ML_CALL_ORIGINAL;
    void *human=wait_aim_owner(pie);
    if (!human) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;
    WaitPieLifecycle *tracked=&wait_pie_lifecycles[owner];
    if (tracked->server==*server_slot && tracked->human==human &&
        tracked->pie==pie && tracked->pie_id==AT(uint32_t,pie,off_id)) {
        const uintptr_t caller=regs->stack?regs->stack[0]:0;
        const bool completed=caller==wait_pie_image+0x2cb220;
        tracked->completed|=completed;
        wait_pie_lifecycle_log(completed?"native-completion":"native-end",
                               owner,tracked,AT(unsigned,pie,w_action+w_flags),type);
    }
    return DK2ML_CALL_ORIGINAL;
}

static int wait_pie_lifecycle_delete_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *human=(void *)(uintptr_t)regs->rcx;
    void *pie=(void *)(uintptr_t)regs->rdx;
    if (!human || !pie || !*server_slot) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;
    WaitPieLifecycle *tracked=&wait_pie_lifecycles[owner];
    if (tracked->server==*server_slot && tracked->human==human &&
        tracked->pie==pie && tracked->pie_id==AT(uint32_t,pie,off_id))
        wait_pie_lifecycle_log("delete-action-waypoint",owner,tracked,
                               tracked->completed,AT(int,pie,w_action+w_atype));
    return DK2ML_CALL_ORIGINAL;
}

DK2ML_PreFn gameplay_contact_pie_deletion_trace(void) {
    return wait_facing_ready ? wait_pie_lifecycle_delete_pre : NULL;
}

enum {
    WAIT_CLIENT_TYPE=0x1f0, WAIT_CLIENT_LOOK=0x1f8, WAIT_CLIENT_OWNER=0x220,
    WAIT_CLIENT_FLAGS=0x224, WAIT_CLIENT_CODE=0x228, WAIT_CLIENT_ORIGIN=0x22c,
    WAIT_CLIENT_LOOK_VISUAL=0x270
};
typedef struct {
    void *waypoint,*visual;
    ULONGLONG logged_at;
    int type,code;
    unsigned flags;
    uint32_t owner;
    ContactPoint origin,look;
} WaitClientPie;
static WaitClientPie wait_client_pies[WAIT_ENTITY_LIMIT];

static void wait_client_pie_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *waypoint=(void *)(uintptr_t)regs->scratch[0];
    if (!waypoint) return;
    uint32_t id=AT(uint32_t,waypoint,off_id);
    if (!id || id>=WAIT_ENTITY_LIMIT) return;
    WaitClientPie *last=&wait_client_pies[id];
    int type=AT(int,waypoint,WAIT_CLIENT_TYPE);
    bool pie=type>=4 && type<=6;
    if (!pie && last->waypoint!=waypoint) return;
    WaitClientPie next={
        .waypoint=waypoint,.visual=AT(void *,waypoint,WAIT_CLIENT_LOOK_VISUAL),
        .type=type,.code=AT(int,waypoint,WAIT_CLIENT_CODE),
        .flags=AT(unsigned,waypoint,WAIT_CLIENT_FLAGS),
        .owner=AT(uint32_t,waypoint,WAIT_CLIENT_OWNER),
        .origin=AT(ContactPoint,waypoint,WAIT_CLIENT_ORIGIN),
        .look=AT(ContactPoint,waypoint,WAIT_CLIENT_LOOK)
    };
    bool same=last->waypoint==waypoint && last->visual==next.visual &&
        last->type==type && last->code==next.code && last->flags==next.flags &&
        last->owner==next.owner;
    if (same && !memcmp(&last->origin,&next.origin,sizeof next.origin) &&
        !memcmp(&last->look,&next.look,sizeof next.look)) return;
    next.logged_at=GetTickCount64();
    // Coalesce drag samples only. Always emit changes to the visual or action state.
    if (same && (next.flags&4) && next.logged_at-last->logged_at<100) return;
    *last=pie?next:(WaitClientPie){0};
    api->Log("PIE-VISUAL wall=%llu owner=%u name=%s action=%u type=%d code=%d flags=%x visual=%u origin=(%.3f,%.3f) look=(%.3f,%.3f)",
             (unsigned long long)next.logged_at,next.owner,wait_name(next.owner).text,id,type,next.code,next.flags,next.visual!=NULL,
             next.origin.x,next.origin.z,next.look.x,next.look.z);
}

static int wait_client_pie_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=regs->rcx;
    return DK2ML_CALL_ORIGINAL;
}

static int wait_client_lifecycle_pre(DK2ML_Regs *regs,void *user) {
    void *waypoint=(void *)(uintptr_t)regs->rcx;
    if (!waypoint) return DK2ML_CALL_ORIGINAL;
    uint32_t id=AT(uint32_t,waypoint,off_id);
    int type=AT(int,waypoint,WAIT_CLIENT_TYPE);
    if (!id || id>=WAIT_ENTITY_LIMIT || type<4 || type>6) return DK2ML_CALL_ORIGINAL;
    bool visual=AT(void *,waypoint,WAIT_CLIENT_LOOK_VISUAL)!=NULL;
    const char *event=user;
    if (!visual && strcmp(event,"client-delete")) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=AT(uint32_t,waypoint,WAIT_CLIENT_OWNER);
    if (!strcmp(event,"client-delete")) wait_client_pies[id]=(WaitClientPie){0};
    else wait_client_pies[id].visual=NULL;
    api->Log("PIE-VISUAL %s wall=%llu owner=%u name=%s action=%u type=%d visual=%u",
        event,(unsigned long long)GetTickCount64(),owner,wait_name(owner).text,
        id,type,visual);
    return DK2ML_CALL_ORIGINAL;
}

static bool wait_diagnostics_active;
static void wait_facing_reset(void) {
    if (!wait_diagnostics_active) return;
    AcquireSRWLockExclusive(&wait_name_lock);
    memset(wait_names,0,sizeof wait_names);
    ReleaseSRWLockExclusive(&wait_name_lock);
    memset(wait_pie_lifecycles,0,sizeof wait_pie_lifecycles);
    memset(wait_client_pies,0,sizeof wait_client_pies);
    if (!wait_facing_ready) return;
    wait_facing_lines=0;
    memset(wait_facing_states,0,sizeof wait_facing_states);
}

static bool wait_facing_take(void *human,WaitFacingSample *s) {
    *s=(WaitFacingSample){0};
    int count=AT(int,human,w_actions+w_count);
    void **items=wait_action_list(human,1);
    if (count<0 || count>4096 || (count && !items)) return false;
    s->lock=AT(uint32_t,human,WAIT_LOOK_OWNER);
    void *hold=NULL,*pie=NULL;
    for (int i=0;i<count && i<3;i++) {
        void *item=items[i];
        if (!item) continue;
        WaitFacingAction *a=&s->queue[i];
        a->id=AT(uint32_t,item,off_id);
        a->type=AT(int,item,w_action+w_atype);
        a->code=AT(int,item,w_action+w_code);
        a->flags=AT(unsigned,item,w_action+w_flags);
        if (a->type==w_wait && a->id<WAIT_ENTITY_LIMIT &&
            InterlockedCompareExchangePointer(&wait_auto_actions[a->id],NULL,NULL)==item &&
            (!hold || wait_active_action(item))) hold=item;
        if (a->type>=4 && a->type<=6 &&
            (!pie || a->id==s->lock)) pie=item;
    }
    bool relevant=hold && pie;
    if (hold) {
        s->hold=AT(uint32_t,hold,off_id);
        s->timer=AT(int16_t,hold,w_action+w_clear);
        s->recovery=InterlockedCompareExchange(&wait_aim_recovering[s->hold],0,0);
    }
    if (pie) {
        s->pie=AT(uint32_t,pie,off_id);
        s->pie_direction=AT(ContactPoint,pie,w_action+w_direction);
    }
    s->flags=AT(unsigned,human,WAIT_MOVE_FLAGS);
    s->body=AT(ContactPoint,human,0x90);
    s->look_goal=AT(ContactPoint,human,0x224);
    s->aim=AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x0c);
    s->aim_goal=AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x18);
    s->head=AT(ContactPoint,human,WAIT_HEAD_DIRECTION+0x0c);
    void *route=(unsigned char *)human+w_route;
    s->cursor=AT(int,route,w_index);
    s->count=AT(int,route,w_points+w_count);
    void *brain=AT(void *,human,WAIT_BRAIN);
    void *target=brain && AT(int,brain,WAIT_BRAIN_TYPE)==WAIT_PLAYER_BRAIN
                 ? AT(void *,brain,WAIT_FIREARM_TARGET):NULL;
    if (target) {
        s->target=AT(uint32_t,target,off_id);
        s->target_alive=AT(float,target,off_health)>0.0f;
    }
    return relevant;
}

static bool wait_facing_state_changed(const WaitFacingSample *a,const WaitFacingSample *b) {
    if (a->hold!=b->hold || a->pie!=b->pie || a->lock!=b->lock ||
        a->target!=b->target || a->target_alive!=b->target_alive ||
        a->flags!=b->flags || a->recovery!=b->recovery ||
        a->timer/100!=b->timer/100 ||
        (a->cursor>=a->count)!=(b->cursor>=b->count)) return true;
    for (int i=0;i<3;i++)
        if (a->queue[i].id!=b->queue[i].id || a->queue[i].type!=b->queue[i].type ||
            a->queue[i].code!=b->queue[i].code || a->queue[i].flags!=b->queue[i].flags)
            return true;
    return false;
}
static bool wait_facing_turned(ContactPoint a,ContactPoint b) {
    float x=a.x-b.x,z=a.z-b.z;
    return x*x+z*z>0.04f;
}
static bool wait_facing_direction_changed(const WaitFacingSample *a,const WaitFacingSample *b) {
    return wait_facing_turned(a->body,b->body) ||
           wait_facing_turned(a->aim,b->aim) ||
           wait_facing_turned(a->aim_goal,b->aim_goal) ||
           wait_facing_turned(a->look_goal,b->look_goal) ||
           wait_facing_turned(a->head,b->head);
}
static void wait_facing_log(const char *phase,uint32_t now,uint32_t owner,
                            const WaitFacingSample *s,const WaitFacingState *state) {
    if (wait_facing_lines>=WAIT_FACING_LIMIT) return;
    ++wait_facing_lines;
    api->Log("WAIT-FACING %s t=%u owner=%u hold=%u pie=%u lock=%u timer=%d route=%d/%d "
             "flags=%08x recovery=%ld target=%u/%d orientation=%u blend=%u protect=%u "
             "queue=%u/%d/%d/%x,%u/%d/%d/%x,%u/%d/%d/%x "
             "body=(%.3f,%.3f) look-goal=(%.3f,%.3f) aim=(%.3f,%.3f) "
             "aim-goal=(%.3f,%.3f) head=(%.3f,%.3f) pie-raw=(%.3f,%.3f) name=%s",
        phase,now,owner,s->hold,s->pie,s->lock,s->timer,s->cursor,s->count,
        s->flags,s->recovery,s->target,(int)s->target_alive,
        state->entries,state->blends,state->protects,
        s->queue[0].id,s->queue[0].type,s->queue[0].code,s->queue[0].flags,
        s->queue[1].id,s->queue[1].type,s->queue[1].code,s->queue[1].flags,
        s->queue[2].id,s->queue[2].type,s->queue[2].code,s->queue[2].flags,
        (double)s->body.x,(double)s->body.z,(double)s->look_goal.x,(double)s->look_goal.z,
        (double)s->aim.x,(double)s->aim.z,(double)s->aim_goal.x,(double)s->aim_goal.z,
        (double)s->head.x,(double)s->head.z,(double)s->pie_direction.x,(double)s->pie_direction.z,wait_name(owner).text);
    if (wait_facing_lines==WAIT_FACING_LIMIT) api->Log("WAIT-FACING map record limit reached (600)");
}

static void wait_trace_lock(WaitFacingState *state,uint32_t owner,uint32_t lock,
                            const WaitFacingSample *sample,const char *phase) {
    uint32_t old=state->observed_lock;
    if (old==lock) return;
    state->observed_lock=lock;
    const char *change=!old?"acquired":!lock?"lost":"replaced";
    api->Log("PIE-LOCK %s t=%u owner=%u name=%s old=%u new=%u phase=%s front=%u type=%d hold=%u pie=%u target=%u",
        change,AT(uint32_t,state->server,off_time),owner,wait_name(owner).text,old,lock,phase,
        sample->queue[0].id,sample->queue[0].type,sample->hold,sample->pie,sample->target);
}

static void wait_trace_recovery(void *human,void *hold,void *pie,const char *reason) {
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT || !*server_slot) return;
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot) return;
    uint32_t hold_id=hold?AT(uint32_t,hold,off_id):0;
    uint32_t pie_id=pie?AT(uint32_t,pie,off_id):0;
    bool restored=!strcmp(reason,"restored");
    if (!restored && state->decision && state->decision_hold==hold_id &&
        state->decision_pie==pie_id && !strcmp(state->decision,reason)) return;
    state->decision=reason;
    state->decision_hold=hold_id;
    state->decision_pie=pie_id;
    uint32_t lock=AT(uint32_t,human,WAIT_LOOK_OWNER);
    if (restored) wait_trace_lock(state,owner,lock,&state->before,"combat-recovery");
    api->Log("PIE-RECOVERY t=%u owner=%u name=%s hold=%u pie=%u lock=%u result=%s reason=%s",
        AT(uint32_t,state->server,off_time),owner,wait_name(owner).text,hold_id,pie_id,lock,
        restored?"restored":"skipped",reason);
}

static void wait_trace_divergence(WaitFacingState *state,uint32_t owner,uint32_t now,
                                  const WaitFacingSample *sample) {
    void *human=state->human;
    int count=AT(int,human,w_actions+w_count);
    void **items=wait_action_list(human,1);
    void *pie=NULL;
    if (!sample->target_alive && items && count<=4096) {
        for (int i=0;i<count;i++) {
            void *item=items[i];
            if (!wait_active_pie(item) || AT(uint32_t,item,w_action+w_ownerid)!=owner) continue;
            if (!pie) pie=item;
            if (AT(uint32_t,item,off_id)==sample->lock) {
                pie=item;
                break;
            }
        }
    }
    ContactPoint dir;
    float length=hypotf(sample->aim.x,sample->aim.z);
    if (!pie || !isfinite(length) || length<=0.0001f ||
        !wait_read_pie_direction((unsigned char *)pie+w_action,&dir)) {
        state->diverging_pie=0;
        return;
    }
    float dot=(dir.x*sample->aim.x+dir.z*sample->aim.z)/length;
    uint32_t id=AT(uint32_t,pie,off_id);
    if (!isfinite(dot) || dot>=0.8660254f || !id) {
        state->diverging_pie=0;
        return;
    }
    if (state->diverging_pie!=id) {
        state->diverging_pie=id;
        state->diverging_since=now;
        state->divergence_reported=false;
    }
    uint32_t elapsed=now-state->diverging_since;
    if (elapsed<=200 || state->divergence_reported) return;
    state->divergence_reported=true;
    api->Log("PIE-DIVERGENCE t=%u owner=%u name=%s pie=%u lock=%u hold=%u front=%u type=%d ms=%u degrees=%.1f aim=(%.3f,%.3f) expected=(%.3f,%.3f)",
        now,owner,wait_name(owner).text,id,sample->lock,sample->hold,sample->queue[0].id,
        sample->queue[0].type,elapsed,acosf(fmaxf(-1.0f,dot))*57.29578f,
        sample->aim.x,sample->aim.z,dir.x,dir.z);
}

static void wait_facing_orientation(void *human,int phase) {
    if (!wait_facing_ready || !*server_slot) return;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return;
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot) return;
    if (phase==0) {
        wait_trace_lock(state,owner,AT(uint32_t,human,WAIT_LOOK_OWNER),&state->before,"before-orientation");
        ++state->entries;
    }
    else if (phase==1) ++state->blends;
    else if (phase==2) ++state->protects;
}
static int wait_facing_update_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=0;
    if (!*server_slot) return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    if (!human || AT(int,human,w_type)!=w_good || !(AT(float,human,off_health)>0)) return DK2ML_CALL_ORIGINAL;
    // Update may pop the completed hold before calling the orientation routine.
    wait_aim_record_release(human,false);
    if (!wait_facing_ready) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot)
        *state=(WaitFacingState){.human=human,.server=*server_slot};
    state->entries=state->blends=state->protects=0;
    /* Capture the pre-update snapshot even if a hold is added during the update. */
    state->before_valid=wait_facing_take(human,&state->before);
    wait_trace_lock(state,owner,state->before.lock,&state->before,"before-update");
    wait_pie_lifecycle_check_queue(human,owner);
    if (state->before_valid)
        wait_pie_lifecycle_track(human,owner,state->before.hold,state->before.pie);
    regs->scratch[0]=(uintptr_t)human;
    regs->scratch[1]=owner;
    return DK2ML_CALL_ORIGINAL;
}
static void wait_facing_update_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *human=(void *)(uintptr_t)regs->scratch[0];
    if (!human || !*server_slot) return;
    uint32_t owner=(uint32_t)regs->scratch[1];
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot ||
        AT(uint32_t,human,off_id)!=owner) return;
    WaitFacingSample after;
    bool valid=wait_facing_take(human,&after);
    uint32_t now=AT(uint32_t,*server_slot,off_time);
    wait_trace_lock(state,owner,after.lock,&after,"during-update");
    wait_trace_divergence(state,owner,now,&after);
    if (!after.hold) state->decision=NULL;
    wait_pie_lifecycle_check_queue(human,owner);
    if (valid) wait_pie_lifecycle_track(human,owner,after.hold,after.pie);
    if (wait_facing_lines>=WAIT_FACING_LIMIT) return;
    if (!valid && !state->before_valid && !state->last_valid) return;
    bool changed=!state->last_valid || valid!=state->last_valid ||
        wait_facing_state_changed(&state->last,&after) ||
        wait_facing_state_changed(&state->before,&after);
    bool moved=wait_facing_direction_changed(&state->last,&after) ||
               wait_facing_direction_changed(&state->before,&after);
    if (changed || (moved && now-state->tick>=WAIT_FACING_SAMPLE_MS)) {
        wait_facing_log("update-before",now,owner,&state->before,state);
        wait_facing_log("update-after",now,owner,&after,state);
        state->last=after;
        state->last_valid=valid;
        state->tick=now;
    }
}

static void wait_facing_init(bool diagnostics) {
    if (!wait_aim_ready) {
        if (diagnostics) api->Log("PIE-LIFECYCLE unavailable: automatic wait hook is unavailable");
        return;
    }
    void *update=api->ResolveSymbol("Human_Server::Update");
    if ((uintptr_t)update!=wait_pie_image+0x2e1b20 ||
        api->CreateSafeHook(update,wait_facing_update_pre,diagnostics?wait_facing_update_post:NULL,NULL)!=DK2ML_OK ||
        api->EnableHook(update)!=DK2ML_OK) {
        api->Log("Wait for Clear: released hold observation hook unavailable");
        return;
    }
    if (!diagnostics) return;
    wait_diagnostics_active=true;
    wait_names_ready=api->GetFieldOffset("Human_Client","m_humanId")==0x220;
    void *localize=api->ResolveSymbol("?GetTextForId@Loca@@YAPEBDPEBD_N1@Z");
    if ((uintptr_t)localize==wait_pie_image+0x1a3ad0)
        wait_localize=(const char *(*)(const char *,bool,const char *))localize;
    wait_facing_ready=api->GetFieldOffset("Entity_Common","m_forward")==0x90 &&
        api->GetFieldOffset("Human_Server","m_lookDirection")==0x20c &&
        w_direction>=0 && (unsigned)w_direction+sizeof(ContactPoint)<=w_action_size;
    if (wait_facing_ready) {
        wait_aim_observer=wait_facing_orientation;
        wait_recovery_observer=wait_trace_recovery;
        wait_aim_release_observer=wait_pie_lifecycle_release;
        /* In 1.16 DoAction calls this end routine when the pie update returns true.
         * Observe the caller because the routine also accepts other end requests. */
        static const unsigned char end_entry[]={0x40,0x53,0x48,0x83,0xec,0x20,0x8b,0x81,0x70,0x01,0x00,0x00};
        static const unsigned char completion[]={0x84,0xc0,0x74,0x08,0x48,0x8b,0xcb,0xe8,0x90,0xfc,0xff,0xff};
        void *end=api->ResolveSymbol("ActionWP_Server::Disable");
        bool end_ready=(uintptr_t)end==wait_pie_image+0x2caeb0 && !memcmp(end,end_entry,sizeof end_entry) &&
            !memcmp((void *)(wait_pie_image+0x2cb214),completion,sizeof completion) &&
            api->CreateSafeHook(end,wait_pie_lifecycle_end_pre,NULL,NULL)==DK2ML_OK &&
            api->EnableHook(end)==DK2ML_OK;
        api->Log("PIE-LIFECYCLE 116 diagnostics: wait=ready queue=ready end=%s",
                 end_ready?"ready":"unavailable");
    }
    api->Log("WAIT-FACING 116 diagnostics %s",wait_facing_ready?"ready":"unavailable");

    void *visuals=api->ResolveSymbol("ActionWP_Client::UpdateVisuals");
    bool client_layout=api->GetFieldOffset("ActionWP_Client","m_action")==WAIT_CLIENT_TYPE;
    bool client_ready=client_layout && (uintptr_t)visuals==wait_pie_image+0xa2940;
    if (client_ready) {
        static const unsigned char entry[]={0x48,0x8b,0xc4,0x53,0x55,0x56,0x57,0x41,0x54};
        client_ready=!memcmp(visuals,entry,sizeof entry) &&
            api->CreateSafeHook(visuals,wait_client_pie_pre,wait_client_pie_post,NULL)==DK2ML_OK &&
            api->EnableHook(visuals)==DK2ML_OK;
    }
    static const unsigned char remove_entry[]={0x40,0x53,0x41,0x55,0x48,0x81,0xec,0x68,0x01,0x00,0x00};
    static const unsigned char delete_entry[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20};
    void *remove=api->ResolveSymbol("ActionWP_Client::RemoveVisuals");
    void *delete_client=api->ResolveSymbol("ActionWP_Client::OnDelete");
    bool remove_ready=client_layout && (uintptr_t)remove==wait_pie_image+0xa31f0 &&
        !memcmp(remove,remove_entry,sizeof remove_entry) &&
        api->CreateSafeHook(remove,wait_client_lifecycle_pre,NULL,(void *)"remove-visuals")==DK2ML_OK &&
        api->EnableHook(remove)==DK2ML_OK;
    bool delete_ready=client_layout && (uintptr_t)delete_client==wait_pie_image+0xa1830 &&
        !memcmp(delete_client,delete_entry,sizeof delete_entry) &&
        api->CreateSafeHook(delete_client,wait_client_lifecycle_pre,NULL,(void *)"client-delete")==DK2ML_OK &&
        api->EnableHook(delete_client)==DK2ML_OK;
    api->Log("PIE-VISUAL 116 diagnostics: update=%s remove=%s delete=%s",
             client_ready?"ready":"unavailable",remove_ready?"ready":"unavailable",
             delete_ready?"ready":"unavailable");
}
#else
static void wait_facing_reset(void) {}
#endif
