#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
/* Temporary, read-only 114-B trace of an automatic Wait for Clear completing. */
static bool wait_facing_ready;
static unsigned wait_facing_lines;
static void *(*wait_facing_owner)(void *);

typedef struct {
    void *server;
    void *human;
    uint32_t hold;
    uint32_t until;
    uint32_t last_sample;
    uint32_t last_orientation;
} WaitFacingWindow;
static WaitFacingWindow wait_facing_windows[WAIT_ENTITY_LIMIT];

static void wait_facing_snapshot(const char *phase, void *human, uint32_t hold, int timer) {
    if (wait_facing_lines>=600) return;
    if (++wait_facing_lines==600) api->Log("WAIT-FACING limit reached (600 records)");
    void **items=wait_action_list(human,1);
    void *head=items?items[0]:NULL;
    void **pair=wait_action_list(human,2);
    void *next=pair?pair[1]:NULL;
    void **triple=wait_action_list(human,3);
    void *third=triple?triple[2]:NULL;
    int count=AT(int,human,w_actions+w_count);
    long recovering=hold<WAIT_ENTITY_LIMIT?InterlockedCompareExchange(&wait_aim_recovering[hold],0,0):0;
    ContactPoint body=AT(ContactPoint,human,0x90);
    ContactPoint look=AT(ContactPoint,human,0x218);
    ContactPoint goal=AT(ContactPoint,human,0x224);
    ContactPoint aim=AT(ContactPoint,human,0x240);
    ContactPoint face=AT(ContactPoint,human,0x268);
    ContactPoint aim_goal=AT(ContactPoint,human,0x24c);
    void *brain=AT(void *,human,WAIT_BRAIN);
    bool player=brain && AT(int,brain,WAIT_BRAIN_TYPE)==WAIT_PLAYER_BRAIN;
    void *target=player?AT(void *,brain,WAIT_FIREARM_TARGET):NULL;
    void *route=(unsigned char *)human+w_route;
    api->Log("WAIT-FACING %s t=%u owner=%u hold=%u timer=%d route=%d/%d flags=%08x lock=%u "
             "queue=%d recovery=%ld head=%u/%d/%d/%x next=%u/%d/%d/%x third=%u/%d/%d/%x body=(%.3f,%.3f) look=(%.3f,%.3f) "
             "goal=(%.3f,%.3f) aim=(%.3f,%.3f) aim-goal=(%.3f,%.3f) face=(%.3f,%.3f) target=%u/%.1f state=%d",
        phase,AT(uint32_t,*server_slot,off_time),AT(uint32_t,human,off_id),hold,timer,
        AT(int,route,w_index),AT(int,route,w_points+w_count),AT(unsigned,human,0x1fc),
        AT(uint32_t,human,0x200),count,recovering,
        head?AT(uint32_t,head,off_id):0,head?AT(int,head,w_action+w_atype):0,
        head?AT(int,head,w_action+w_code):0,head?AT(unsigned,head,w_action+w_flags):0,
        next?AT(uint32_t,next,off_id):0,next?AT(int,next,w_action+w_atype):0,
        next?AT(int,next,w_action+w_code):0,next?AT(unsigned,next,w_action+w_flags):0,
        third?AT(uint32_t,third,off_id):0,third?AT(int,third,w_action+w_atype):0,
        third?AT(int,third,w_action+w_code):0,third?AT(unsigned,third,w_action+w_flags):0,
        (double)body.x,(double)body.z,(double)look.x,(double)look.z,(double)goal.x,(double)goal.z,
        (double)aim.x,(double)aim.z,(double)aim_goal.x,(double)aim_goal.z,(double)face.x,(double)face.z,
        target?AT(uint32_t,target,off_id):0,target?(double)AT(float,target,off_health):0.0,
        player?AT(int,brain,0x80):-1);
}

static int wait_facing_timer_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=600 || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *hold=(void *)(uintptr_t)regs->rcx;
    if (AT(int,hold,w_action+w_code)!=w_waitcode) return DK2ML_CALL_ORIGINAL;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (id>=WAIT_ENTITY_LIMIT ||
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)!=hold)
        return DK2ML_CALL_ORIGINAL;
    int16_t timer=AT(int16_t,hold,w_action+w_clear);
    void *human=wait_facing_owner(hold);
    if (!human) return DK2ML_CALL_ORIGINAL;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;

    regs->scratch[0]=(uintptr_t)hold;
    regs->scratch[1]=(uintptr_t)human;
    regs->scratch[2]=owner;
    regs->scratch[3]=(uint16_t)timer;
    return DK2ML_CALL_ORIGINAL;
}

static void wait_facing_timer_post(DK2ML_Regs *regs, void *user) {
    (void)user;
    void *hold=(void *)(uintptr_t)regs->scratch[0];
    if (!hold || !*server_slot) return;
    void *human=(void *)(uintptr_t)regs->scratch[1];
    WaitFacingWindow *window=&wait_facing_windows[regs->scratch[2]];
    void *server=*server_slot;
    uint32_t now=AT(uint32_t,server,off_time);
    int16_t before=(int16_t)regs->scratch[3];
    int16_t after=AT(int16_t,hold,w_action+w_clear);
    uint32_t id=AT(uint32_t,hold,off_id);
    int code=AT(int,hold,w_action+w_code);
    if (code==w_no_code) {
        *window=(WaitFacingWindow){.server=server,.human=human,.hold=id,.until=now+180,.last_sample=now-32,.last_orientation=now-48};
        wait_facing_snapshot("complete",human,id,after);
    } else if (after>before) {
        *window=(WaitFacingWindow){0};
        wait_facing_snapshot("reset",human,id,after);
    } else if (after<before && (window->server!=server || window->human!=human || window->hold!=id)) {
        *window=(WaitFacingWindow){.server=server,.human=human,.hold=id,.until=now+500,.last_sample=now-32,.last_orientation=now-48};
        wait_facing_snapshot("countdown-start",human,id,after);
    } else if (after<before && window->server==server && window->human==human && window->hold==id) {
        // Keep sampling even when a countdown lasts longer than 500ms.
        window->until=now+180;
    }
}

static int wait_facing_update_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=600 || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;
    WaitFacingWindow *window=&wait_facing_windows[owner];
    uint32_t now=AT(uint32_t,*server_slot,off_time);
    if (window->server!=*server_slot || window->human!=human ||
        window->until-now>500 || now-window->last_sample<32) return DK2ML_CALL_ORIGINAL;
    window->last_sample=now;
    regs->scratch[0]=regs->rcx;
    regs->scratch[1]=window->hold;
    wait_facing_snapshot("aim-before",human,window->hold,-1);
    return DK2ML_CALL_ORIGINAL;
}

static void wait_facing_update_post(DK2ML_Regs *regs, void *user) {
    (void)user;
    if (!regs->scratch[0] || !*server_slot) return;
    wait_facing_snapshot("aim-after",(void *)(uintptr_t)regs->scratch[0],(uint32_t)regs->scratch[1],-1);
}

/* Registered after the production orientation hook. These callbacks
 * observe the flags it passes to native code and the resulting aim goal;
 * they do not alter flags, direction, or movement. */
static int wait_facing_orientation_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=600 || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return DK2ML_CALL_ORIGINAL;
    WaitFacingWindow *window=&wait_facing_windows[owner];
    uint32_t now=AT(uint32_t,*server_slot,off_time);
    if (window->server!=*server_slot || window->human!=human ||
        window->until-now>500 || now-window->last_orientation<48)
        return DK2ML_CALL_ORIGINAL;
    window->last_orientation=now;
    regs->scratch[0]=regs->rcx;
    regs->scratch[1]=window->hold;
    wait_facing_snapshot("orientation-before",human,window->hold,-1);
    return DK2ML_CALL_ORIGINAL;
}
static void wait_facing_orientation_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (regs->scratch[0] && *server_slot)
        wait_facing_snapshot("orientation-after",(void *)(uintptr_t)regs->scratch[0],(uint32_t)regs->scratch[1],-1);
}

static int wait_facing_cmd_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=600 || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    void **items=wait_action_list(human,1);
    void *hold=items?items[0]:NULL;
    if (!hold) return DK2ML_CALL_ORIGINAL;
    int code=AT(int,hold,w_action+w_code);
    bool coordination=wait_is_coordination_code(code);
    if (!coordination && (code!=w_waitcode || AT(int16_t,hold,w_action+w_clear)>=500))
        return DK2ML_CALL_ORIGINAL;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (id>=WAIT_ENTITY_LIMIT ||
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)!=hold)
        return DK2ML_CALL_ORIGINAL;
    void *server=*server_slot;
    uint32_t now=AT(uint32_t,server,off_time);
    uint32_t owner=AT(uint32_t,human,off_id);
    uintptr_t caller=regs->stack[0]-wait_pie_image;
    if (coordination && owner<WAIT_ENTITY_LIMIT && caller>=0x14a5000)
        wait_facing_windows[owner]=(WaitFacingWindow){.server=server,.human=human,.hold=id,.until=now+240,.last_sample=now-32,.last_orientation=now-48};
    ContactPoint direction=*(const ContactPoint *)(uintptr_t)regs->rdx;
    ++wait_facing_lines;
    api->Log("WAIT-FACING aim-command t=%u owner=%u hold=%u timer=%d callerRVA=%llx dir=(%.3f,%.3f)",
        now,owner,id,
        (int)AT(int16_t,hold,w_action+w_clear),(unsigned long long)(caller<0x14a5000?caller:0),
        (double)direction.x,(double)direction.z);
    return DK2ML_CALL_ORIGINAL;
}

static int wait_facing_coord_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=600 || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *hold=(void *)(uintptr_t)regs->rcx;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (!wait_is_coordination_code(AT(int,hold,w_action+w_code)) ||
        id>=WAIT_ENTITY_LIMIT ||
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)!=hold)
        return DK2ML_CALL_ORIGINAL;
    void *human=wait_facing_owner(hold);
    if (!human) return DK2ML_CALL_ORIGINAL;
    regs->scratch[0]=(uintptr_t)human;
    regs->scratch[1]=id;
    regs->scratch[2]=regs->rcx;
    wait_facing_snapshot(user?"coord-release-before":"coord-arrival-before",human,id,-1);
    return DK2ML_CALL_ORIGINAL;
}

static void wait_facing_coord_post(DK2ML_Regs *regs,void *user) {
    void *human=(void *)(uintptr_t)regs->scratch[0];
    if (!human || !*server_slot) return;
    void *hold=(void *)(uintptr_t)regs->scratch[2];
    if (user ? AT(int,hold,w_action+w_code)!=w_no_code : !wait_active_action(hold)) return;
    uint32_t id=(uint32_t)regs->scratch[1];
    uint32_t owner=AT(uint32_t,human,off_id);
    if (owner>=WAIT_ENTITY_LIMIT) return;
    void *server=*server_slot;
    uint32_t now=AT(uint32_t,server,off_time);
    wait_facing_windows[owner]=(WaitFacingWindow){.server=server,.human=human,.hold=id,.until=now+240,.last_sample=now-32,.last_orientation=now-48};
    wait_facing_snapshot(user?"coord-release-after":"coord-arrival-after",human,id,-1);
}

static void wait_facing_init(void) {
    if (!wait_pie_ready) return;
    void *timer=api->ResolveSymbol("ActionWP_Server::ActionWaitForGoCode");
    void *aim=api->ResolveSymbol("Human_Server::UpdateAimLookDirections");
    void *orientation=api->ResolveSymbol("Human_Server::UpdateOrientationOnWaypoints");
    void *owner=api->ResolveSymbol("ActionWP_Server::GetOwner");
    void *command=api->ResolveSymbol("Human_Server::CmdAimInDirection");
    void *trigger=api->ResolveSymbol("ActionWP_Server::Trigger");
    void *disable=api->ResolveSymbol("ActionWP_Server::DisableGoCode");
    if ((uintptr_t)timer!=wait_pie_image+0x298b10 || (uintptr_t)aim!=wait_pie_image+0x2a9890 ||
        (uintptr_t)orientation!=wait_pie_image+0x2a8fe0 ||
        (uintptr_t)owner!=wait_pie_image+0x294ad0 ||
        (uintptr_t)command!=wait_pie_image+0x2aed20 ||
        (uintptr_t)trigger!=wait_pie_image+0x294b20 ||
        (uintptr_t)disable!=wait_pie_image+0x298c50 ||
        api->GetFieldOffset("Human_Server","m_pBrain")!=WAIT_BRAIN ||
        api->GetFieldOffset("AI::Brain","m_eBrainType")!=WAIT_BRAIN_TYPE ||
        api->GetFieldOffset("AI::BrainPlayer","m_currentTarget")!=WAIT_FIREARM_TARGET ||
        api->GetFieldOffset("AI::sFirearmTarget","pHuman")!=0 ||
        api->GetFieldOffset("AI::sFirearmTarget","state")!=0x10 ||
        api->GetFieldOffset("Entity_Common","m_forward")!=0x90 ||
        api->GetFieldOffset("Human_Server","m_moveFlags")!=0x1fc ||
        api->GetFieldOffset("Human_Server","m_lookLockOwner")!=0x200 ||
        api->GetFieldOffset("Human_Server","m_lookDirection")!=0x20c ||
        api->GetFieldOffset("Human_Server","m_aimDirection")!=0x234 ||
        api->GetFieldOffset("Human_Server","m_headDirection")!=0x25c) {
        api->Log("WAIT-FACING unavailable: native contract mismatch");
        return;
    }
    wait_facing_owner=(void *(*)(void *))owner;
    wait_facing_ready=
        api->CreateSafeHook(timer,wait_facing_timer_pre,wait_facing_timer_post,NULL)==DK2ML_OK &&
        api->EnableHook(timer)==DK2ML_OK &&
        api->CreateSafeHook(aim,wait_facing_update_pre,wait_facing_update_post,NULL)==DK2ML_OK &&
        api->EnableHook(aim)==DK2ML_OK &&
        api->CreateSafeHook(orientation,wait_facing_orientation_pre,wait_facing_orientation_post,NULL)==DK2ML_OK &&
        api->EnableHook(orientation)==DK2ML_OK &&
        api->CreateSafeHook(command,wait_facing_cmd_pre,NULL,NULL)==DK2ML_OK &&
        api->EnableHook(command)==DK2ML_OK &&
        api->CreateSafeHook(trigger,wait_facing_coord_pre,wait_facing_coord_post,NULL)==DK2ML_OK &&
        api->EnableHook(trigger)==DK2ML_OK &&
        api->CreateSafeHook(disable,wait_facing_coord_pre,wait_facing_coord_post,(void *)1)==DK2ML_OK &&
        api->EnableHook(disable)==DK2ML_OK;
    api->Log("WAIT-FACING 114-B diagnostics %s",wait_facing_ready?"ready":"unavailable");
}
#else
static void wait_facing_init(void) {}
#endif
