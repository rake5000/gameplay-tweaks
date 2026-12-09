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
} WaitFacingWindow;
static WaitFacingWindow wait_facing_windows[WAIT_ENTITY_LIMIT];

static void wait_facing_snapshot(const char *phase, void *human, uint32_t hold, int timer) {
    if (wait_facing_lines>=240) return;
    if (++wait_facing_lines==240) api->Log("WAIT-FACING limit reached (240 records)");
    void **items=wait_action_list(human,1);
    void *head=items?items[0]:NULL;
    void **pair=wait_action_list(human,2);
    void *next=pair?pair[1]:NULL;
    ContactPoint body=AT(ContactPoint,human,0x90);
    ContactPoint look=AT(ContactPoint,human,0x20c);
    ContactPoint goal=AT(ContactPoint,human,0x224);
    ContactPoint aim=AT(ContactPoint,human,0x234);
    ContactPoint face=AT(ContactPoint,human,0x25c);
    ContactPoint aim_goal=AT(ContactPoint,human,0x24c);
    void *brain=AT(void *,human,WAIT_BRAIN);
    bool player=brain && AT(int,brain,WAIT_BRAIN_TYPE)==WAIT_PLAYER_BRAIN;
    void *target=player?AT(void *,brain,WAIT_FIREARM_TARGET):NULL;
    void *route=(unsigned char *)human+w_route;
    api->Log("WAIT-FACING %s t=%u owner=%u hold=%u timer=%d route=%d/%d flags=%08x lock=%u "
             "head=%u/%d/%d next=%u/%d/%d body=(%.3f,%.3f) look=(%.3f,%.3f) "
             "goal=(%.3f,%.3f) aim=(%.3f,%.3f) aim-goal=(%.3f,%.3f) face=(%.3f,%.3f) target=%u/%.1f state=%d",
        phase,AT(uint32_t,*server_slot,off_time),AT(uint32_t,human,off_id),hold,timer,
        AT(int,route,w_index),AT(int,route,w_points+w_count),AT(unsigned,human,0x1fc),
        AT(uint32_t,human,0x200),
        head?AT(uint32_t,head,off_id):0,head?AT(int,head,w_action+w_atype):0,
        head?AT(int,head,w_action+w_code):0,
        next?AT(uint32_t,next,off_id):0,next?AT(int,next,w_action+w_atype):0,
        next?AT(int,next,w_action+w_code):0,
        (double)body.x,(double)body.z,(double)look.x,(double)look.z,(double)goal.x,(double)goal.z,
        (double)aim.x,(double)aim.z,(double)aim_goal.x,(double)aim_goal.z,(double)face.x,(double)face.z,
        target?AT(uint32_t,target,off_id):0,target?(double)AT(float,target,off_health):0.0,
        player?AT(int,brain,0x80):-1);
}

static int wait_facing_timer_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=240 || !*server_slot)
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
        *window=(WaitFacingWindow){server,human,id,now+180,now-32};
        wait_facing_snapshot("complete",human,id,after);
    } else if (after>before) {
        *window=(WaitFacingWindow){0};
        wait_facing_snapshot("reset",human,id,after);
    } else if (after<before && (window->server!=server || window->human!=human || window->hold!=id)) {
        *window=(WaitFacingWindow){server,human,id,now+500,now-32};
        wait_facing_snapshot("countdown-start",human,id,after);
    }
}

static int wait_facing_update_pre(DK2ML_Regs *regs, void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=240 || !*server_slot)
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

static int wait_facing_cmd_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_facing_ready || wait_facing_lines>=240 || !*server_slot)
        return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    void **items=wait_action_list(human,1);
    void *hold=items?items[0]:NULL;
    if (!hold || AT(int,hold,w_action+w_code)!=w_waitcode ||
        AT(int16_t,hold,w_action+w_clear)>=500) return DK2ML_CALL_ORIGINAL;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (id>=WAIT_ENTITY_LIMIT ||
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)!=hold)
        return DK2ML_CALL_ORIGINAL;
    uintptr_t caller=regs->stack[0]-wait_pie_image;
    ContactPoint direction=*(const ContactPoint *)(uintptr_t)regs->rdx;
    ++wait_facing_lines;
    api->Log("WAIT-FACING aim-command t=%u owner=%u hold=%u timer=%d callerRVA=%llx dir=(%.3f,%.3f)",
        AT(uint32_t,*server_slot,off_time),AT(uint32_t,human,off_id),id,
        (int)AT(int16_t,hold,w_action+w_clear),(unsigned long long)(caller<0x14a5000?caller:0),
        (double)direction.x,(double)direction.z);
    return DK2ML_CALL_ORIGINAL;
}

static void wait_facing_init(void) {
    if (!wait_pie_ready) return;
    void *timer=api->ResolveSymbol("ActionWP_Server::ActionWaitForGoCode");
    void *aim=api->ResolveSymbol("Human_Server::UpdateAimLookDirections");
    void *owner=api->ResolveSymbol("ActionWP_Server::GetOwner");
    void *command=api->ResolveSymbol("Human_Server::CmdAimInDirection");
    if ((uintptr_t)timer!=wait_pie_image+0x298b10 || (uintptr_t)aim!=wait_pie_image+0x2a9890 ||
        (uintptr_t)owner!=wait_pie_image+0x294ad0 ||
        (uintptr_t)command!=wait_pie_image+0x2aed20 ||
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
        api->CreateSafeHook(command,wait_facing_cmd_pre,NULL,NULL)==DK2ML_OK &&
        api->EnableHook(command)==DK2ML_OK;
    api->Log("WAIT-FACING 114-B diagnostics %s",wait_facing_ready?"ready":"unavailable");
}
#else
static void wait_facing_init(void) {}
#endif
