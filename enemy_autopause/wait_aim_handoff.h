#pragma once

#if defined(GAMEPLAY_SUITE_BUILD)
enum {
    WAIT_MOVE_FLAGS = 0x1fc,
    WAIT_LOOK_OWNER = 0x200,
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
static void (*wait_pie_direction)(const void *,ContactPoint *,float *);

static void wait_set_direction(void *interpolator,ContactPoint direction) {
    // DirectionInterpolator::SetAll is inlined on 114-B. Preserve acceleration.
    ContactPoint *directions=interpolator;
    directions[0]=direction;
    directions[1]=direction;
    directions[2]=direction;
}

static void wait_restore_pie_aim(void *human,void *hold) {
    if (!human || (AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_AIM_DIR)) return;
    void **items=wait_action_list(human,2);
    if (!items || items[0]!=hold || !wait_active_pie(items[1]) ||
        AT(uint32_t,items[1],off_id)!=AT(uint32_t,human,WAIT_LOOK_OWNER)) return;

    void *brain=AT(void *,human,WAIT_BRAIN);
    if (!brain || AT(int,brain,WAIT_BRAIN_TYPE)!=WAIT_PLAYER_BRAIN) return;
    void *target=AT(void *,brain,WAIT_FIREARM_TARGET);
    if (target && AT(float,target,off_health)>0.0f) return;

    ContactPoint aim={0};
    float distance=0;
    wait_pie_direction((unsigned char *)items[1]+w_action,&aim,&distance);
    float length=hypotf(aim.x,aim.z);
    if (!isfinite(length) || length<=0.0001f) return;
    ContactPoint planar={aim.x/length,0,aim.z/length};
    wait_set_direction((unsigned char *)human+WAIT_AIM_DIRECTION,planar);
    wait_set_direction((unsigned char *)human+WAIT_HEAD_DIRECTION,planar);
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
        InterlockedCompareExchangePointer(&wait_auto_actions[id],NULL,NULL)==hold)
        regs->scratch[0]=regs->rcx;
    return DK2ML_CALL_ORIGINAL;
}

static void wait_aim_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *hold=(void *)(uintptr_t)regs->scratch[0];
    if (hold && (uint8_t)regs->rax && AT(int,hold,w_action+w_code)==w_no_code)
        wait_restore_pie_aim(wait_aim_owner(hold),hold);
}

static void wait_aim_init(void) {
    if (!wait_pie_ready) return;
    void *timer=api->ResolveSymbol("ActionWP_Server::ActionWaitForGoCode");
    void *owner=api->ResolveSymbol("ActionWP_Server::GetOwner");
    void *direction=api->ResolveSymbol("sActionWP::GetLookAtDir");
    if ((uintptr_t)timer!=wait_pie_image+0x298b10 || (uintptr_t)owner!=wait_pie_image+0x294ad0 ||
        (uintptr_t)direction!=wait_pie_image+0x1e7ba0 ||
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
    wait_pie_direction=(void (*)(const void *,ContactPoint *,float *))direction;
    wait_aim_ready=api->CreateSafeHook(timer,wait_aim_pre,wait_aim_post,NULL)==DK2ML_OK &&
                   api->EnableHook(timer)==DK2ML_OK;
    api->Log("Wait for Clear: pie aim handoff %s",wait_aim_ready?"ready":"unavailable");
}
#else
static void wait_aim_init(void) {}
#endif
