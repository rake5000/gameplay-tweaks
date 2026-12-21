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
    uint32_t tick;
    bool before_valid,last_valid;
    unsigned entries,blends,protects;
    WaitFacingSample before,last;
} WaitFacingState;

static bool wait_facing_ready;
static unsigned wait_facing_lines;
static WaitFacingState wait_facing_states[WAIT_ENTITY_LIMIT];

enum {
    WAIT_CLIENT_TYPE=0x1f0, WAIT_CLIENT_LOOK=0x1f8, WAIT_CLIENT_OWNER=0x220,
    WAIT_CLIENT_FLAGS=0x224, WAIT_CLIENT_CODE=0x228, WAIT_CLIENT_ORIGIN=0x22c,
    WAIT_CLIENT_LOOK_VISUAL=0x270
};
typedef struct {
    void *waypoint,*visual;
    int type,code;
    unsigned flags;
    uint32_t owner;
    ContactPoint origin,look;
} WaitClientPie;
static WaitClientPie wait_client_pies[WAIT_ENTITY_LIMIT];
static unsigned wait_client_pie_lines;

static void wait_client_pie_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *waypoint=(void *)(uintptr_t)regs->scratch[0];
    if (!waypoint || wait_client_pie_lines>=WAIT_FACING_LIMIT) return;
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
    if (last->waypoint==waypoint && last->visual==next.visual &&
        last->type==type && last->code==next.code && last->flags==next.flags &&
        last->owner==next.owner && !memcmp(&last->origin,&next.origin,sizeof next.origin) &&
        !memcmp(&last->look,&next.look,sizeof next.look)) return;
    *last=pie?next:(WaitClientPie){0};
    ++wait_client_pie_lines;
    api->Log("PIE-VISUAL owner=%u action=%u type=%d code=%d flags=%x visual=%u origin=(%.3f,%.3f) look=(%.3f,%.3f)",
             next.owner,id,type,next.code,next.flags,next.visual!=NULL,
             next.origin.x,next.origin.z,next.look.x,next.look.z);
    if (wait_client_pie_lines==WAIT_FACING_LIMIT) api->Log("PIE-VISUAL map record limit reached (600)");
}

static int wait_client_pie_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=regs->rcx;
    return DK2ML_CALL_ORIGINAL;
}

static void wait_facing_reset(void) {
    wait_client_pie_lines=0;
    memset(wait_client_pies,0,sizeof wait_client_pies);
    if (!wait_facing_ready) return;
    wait_facing_lines=0;
    memset(wait_facing_states,0,sizeof wait_facing_states);
}

static bool wait_facing_take(void *human,WaitFacingSample *s,bool force) {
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
    if (!relevant && !force) return false;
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
             "aim-goal=(%.3f,%.3f) head=(%.3f,%.3f) pie-raw=(%.3f,%.3f)",
        phase,now,owner,s->hold,s->pie,s->lock,s->timer,s->cursor,s->count,
        s->flags,s->recovery,s->target,(int)s->target_alive,
        state->entries,state->blends,state->protects,
        s->queue[0].id,s->queue[0].type,s->queue[0].code,s->queue[0].flags,
        s->queue[1].id,s->queue[1].type,s->queue[1].code,s->queue[1].flags,
        s->queue[2].id,s->queue[2].type,s->queue[2].code,s->queue[2].flags,
        (double)s->body.x,(double)s->body.z,(double)s->look_goal.x,(double)s->look_goal.z,
        (double)s->aim.x,(double)s->aim.z,(double)s->aim_goal.x,(double)s->aim_goal.z,
        (double)s->head.x,(double)s->head.z,(double)s->pie_direction.x,(double)s->pie_direction.z);
    if (wait_facing_lines==WAIT_FACING_LIMIT) api->Log("WAIT-FACING map record limit reached (600)");
}

static void wait_facing_orientation(void *human,int phase) {
    if (!wait_facing_ready || wait_facing_lines>=WAIT_FACING_LIMIT || !*server_slot) return;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return;
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot) return;
    if (phase==0) ++state->entries;
    else if (phase==1) ++state->blends;
    else if (phase==2) ++state->protects;
}
static int wait_facing_update_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    regs->scratch[0]=0;
    if (!wait_facing_ready || wait_facing_lines>=WAIT_FACING_LIMIT || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    if (!human || AT(int,human,w_type)!=w_good || !(AT(float,human,off_health)>0)) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot)
        *state=(WaitFacingState){.human=human,.server=*server_slot};
    state->entries=state->blends=state->protects=0;
    /* Capture the pre-update snapshot even if a hold is added during the update. */
    state->before_valid=wait_facing_take(human,&state->before,true);
    regs->scratch[0]=(uintptr_t)human;
    regs->scratch[1]=owner;
    return DK2ML_CALL_ORIGINAL;
}
static void wait_facing_update_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *human=(void *)(uintptr_t)regs->scratch[0];
    if (!human || !*server_slot || wait_facing_lines>=WAIT_FACING_LIMIT) return;
    uint32_t owner=(uint32_t)regs->scratch[1];
    WaitFacingState *state=&wait_facing_states[owner];
    if (state->human!=human || state->server!=*server_slot ||
        AT(uint32_t,human,off_id)!=owner) return;
    WaitFacingSample after;
    bool valid=wait_facing_take(human,&after,state->before_valid || state->last_valid);
    if (!valid && !state->before_valid && !state->last_valid) return;
    uint32_t now=AT(uint32_t,*server_slot,off_time);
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

static void wait_facing_init(void) {
    if (!wait_aim_ready) return;
    void *update=api->ResolveSymbol("Human_Server::Update");
    if ((uintptr_t)update!=wait_pie_image+0x2d6fa0 ||
        api->GetFieldOffset("Entity_Common","m_forward")!=0x90 ||
        api->GetFieldOffset("Human_Server","m_lookDirection")!=0x20c ||
        w_direction<0 || (unsigned)w_direction+sizeof(ContactPoint)>w_action_size) {
        api->Log("WAIT-FACING unavailable: 116 diagnostic contract mismatch");
        return;
    }
    wait_facing_ready=api->CreateSafeHook(update,wait_facing_update_pre,wait_facing_update_post,NULL)==DK2ML_OK &&
                      api->EnableHook(update)==DK2ML_OK;
    if (wait_facing_ready) wait_aim_observer=wait_facing_orientation;
    api->Log("WAIT-FACING 116 diagnostics %s",wait_facing_ready?"ready":"unavailable");

    void *visuals=api->ResolveSymbol("ActionWP_Client::UpdateVisuals");
    bool client_ready=(uintptr_t)visuals==wait_pie_image+0xa1850 &&
        api->GetFieldOffset("ActionWP_Client","m_action")==WAIT_CLIENT_TYPE;
    if (client_ready) {
        static const unsigned char entry[]={0x48,0x8b,0xc4,0x53,0x55,0x56,0x57,0x41,0x54};
        client_ready=!memcmp(visuals,entry,sizeof entry) &&
            api->CreateSafeHook(visuals,wait_client_pie_pre,wait_client_pie_post,NULL)==DK2ML_OK &&
            api->EnableHook(visuals)==DK2ML_OK;
    }
    api->Log("PIE-VISUAL 116 diagnostics %s",client_ready?"ready":"unavailable");
}
#else
static void wait_facing_reset(void) {}
static void wait_facing_init(void) {}
#endif
