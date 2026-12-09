#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
enum {
    WAIT_MOVE_FLAGS = 0x1fc,
    WAIT_LOOK_OWNER = 0x200,
    WAIT_AIM_IN_DIR = 0x04,
    WAIT_LOCK_AIM_DIR = 0x10,
    WAIT_AIM_DIRECTION = 0x234,
    WAIT_HEAD_DIRECTION = 0x25c,
    WAIT_BRAIN = 0x14c0,
    WAIT_BRAIN_TYPE = 0x10,
    WAIT_PLAYER_BRAIN = 2,
    WAIT_FIREARM_TARGET = 0x58
};

static bool wait_aim_ready;
static void *(*wait_aim_owner)(void *);
static void (*wait_aim_in_direction)(void *,const ContactPoint *);
static void (*wait_pie_direction)(const void *,ContactPoint *,float *);

static void wait_set_direction(void *interpolator,ContactPoint direction) {
    // DirectionInterpolator::SetAll is inlined on 114-B. Preserve acceleration.
    ContactPoint *directions=interpolator;
    directions[0]=direction;
    directions[1]=direction;
    directions[2]=direction;
}

static void *wait_pie_aim_action(void *human,void *hold) {
    if (!human || (AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_AIM_DIR)) return NULL;
    void **items=wait_action_list(human,2);
    if (!items || items[0]!=hold || !wait_active_pie(items[1]) ||
        AT(uint32_t,items[1],off_id)!=AT(uint32_t,human,WAIT_LOOK_OWNER)) return NULL;

    void *brain=AT(void *,human,WAIT_BRAIN);
    if (!brain || AT(int,brain,WAIT_BRAIN_TYPE)!=WAIT_PLAYER_BRAIN) return NULL;
    void *target=AT(void *,brain,WAIT_FIREARM_TARGET);
    if (target && AT(float,target,off_health)>0.0f) return NULL;

    return (unsigned char *)items[1]+w_action;
}

static bool wait_pie_aim_direction(void *human,void *hold,ContactPoint *direction) {
    const void *action=wait_pie_aim_action(human,hold);
    if (!action) return false;
    ContactPoint aim={0};
    float distance=0;
    wait_pie_direction(action,&aim,&distance);
    float length=hypotf(aim.x,aim.z);
    if (!isfinite(length) || length<=0.0001f) return false;
    *direction=(ContactPoint){aim.x/length,0,aim.z/length};
    return true;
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

static bool wait_is_coordination_code(int code) {
    for (unsigned i=0;i<4;i++) {
        if (code==w_codes[i]) return true;
    }
    return false;
}

static int wait_aim_orientation_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    if (!wait_aim_ready) return DK2ML_CALL_ORIGINAL;
    void *human=(void *)(uintptr_t)regs->rcx;
    unsigned *flags=(unsigned *)((unsigned char *)human+WAIT_MOVE_FLAGS);
    if (*flags&(WAIT_AIM_IN_DIR|WAIT_LOCK_AIM_DIR)) return DK2ML_CALL_ORIGINAL;
    void **items=wait_action_list(human,2);
    void *hold=items?items[0]:NULL;
    if (!hold || AT(int,hold,w_action+w_atype)!=w_wait || !wait_active_action(hold))
        return DK2ML_CALL_ORIGINAL;
    uint32_t id=AT(uint32_t,hold,off_id);
    if (id>=WAIT_ENTITY_LIMIT ||
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)!=hold)
        return DK2ML_CALL_ORIGINAL;
    int code=AT(int,hold,w_action+w_code);
    if (wait_is_coordination_code(code)) {
        ContactPoint direction;
        if (!wait_pie_aim_direction(human,hold,&direction)) return DK2ML_CALL_ORIGINAL;
        ContactPoint goal=AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x18);
        float dx=goal.x-direction.x,dy=goal.y-direction.y,dz=goal.z-direction.z;
        if (dx*dx+dy*dy+dz*dz>0.0004f) {
            // Combat left a different aim goal. Start the native blend once
            // the operator is free to aim at the pie again.
            wait_aim_in_direction(human,&direction);
            return DK2ML_CALL_ORIGINAL;
        }
    } else if (code!=w_waitcode || !InterlockedCompareExchange(&wait_aim_recovering[id],0,0) ||
               !wait_pie_aim_action(human,hold)) return DK2ML_CALL_ORIGINAL;

    // The native orientation update otherwise replaces settled aim and head
    // goals with travel direction, even while the pie owns the look lock.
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
    void *aim=api->ResolveSymbol("Human_Server::CmdAimInDirection");
    void *orientation=api->ResolveSymbol("Human_Server::UpdateOrientationOnWaypoints");
    static const unsigned char fallback_branch[]={0xf6,0x83,0xfc,0x01,0,0,0x14};
    if ((uintptr_t)timer!=wait_pie_image+0x298b10 || (uintptr_t)owner!=wait_pie_image+0x294ad0 ||
        (uintptr_t)direction!=wait_pie_image+0x1e7ba0 || (uintptr_t)aim!=wait_pie_image+0x2aed20 ||
        (uintptr_t)orientation!=wait_pie_image+0x2a8fe0 ||
        memcmp((const void *)(wait_pie_image+0x2a97d4),fallback_branch,sizeof fallback_branch) ||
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
    wait_aim_in_direction=(void (*)(void *,const ContactPoint *))aim;
    wait_pie_direction=(void (*)(const void *,ContactPoint *,float *))direction;
    wait_aim_ready=api->CreateSafeHook(timer,wait_aim_pre,wait_aim_post,NULL)==DK2ML_OK &&
                   api->EnableHook(timer)==DK2ML_OK &&
                   api->CreateSafeHook(orientation,wait_aim_orientation_pre,wait_aim_orientation_post,NULL)==DK2ML_OK &&
                   api->EnableHook(orientation)==DK2ML_OK;
    api->Log("Wait for Clear: pie aim handoff %s",wait_aim_ready?"ready":"unavailable");
}
#else
static void wait_aim_init(void) {}
#endif
