#include <assert.h>
#define GAMEPLAY_SUITE_BUILD 1
#include "moving_suppression.c"

static unsigned clear_edit_pre_calls,clear_edit_post_calls;
void gameplay_clear_code_edit_pre(DK2ML_Regs *regs) {
    ++clear_edit_pre_calls;
    regs->scratch[2]=regs->rcx;
}

void gameplay_clear_code_edit_post(DK2ML_Regs *regs) {
    assert(regs->scratch[2]==regs->rcx);
    ++clear_edit_post_calls;
}

static unsigned char human[0x1600],action[0x200],next_action[0x200],weapon[0x100],sidearm[0x100],template[0x300];
static uintptr_t actions[2],human_vtable[2];
static unsigned created,removed,disabled;
static uintptr_t command_at(uintptr_t h,uint32_t i) {
    return h+0x318+((U32(h,0x121c)+i)&31)*0x78;
}
static void *fake_create(void *hp,int type,void *callback,void *interrupted) {
    uintptr_t h=(uintptr_t)hp;uint32_t n=U32(h,0x1218)-U32(h,0x121c);
    if(n>=32)return NULL;
    uintptr_t c=command_at(h,n);memset((void *)c,0,0x78);
    U32(c,0)=type;PTR(c,0x68)=(uintptr_t)callback;PTR(c,0x70)=(uintptr_t)interrupted;
    U32(h,0x1218)++;created++;return (void *)c;
}
static void *fake_priority(void *hp,int type,void *callback) {
    uintptr_t h=(uintptr_t)hp;uint32_t n=U32(h,0x1218)-U32(h,0x121c),insert=0;
    while(insert<n && *(uint8_t *)(command_at(h,insert)+0x60))insert++;
    uintptr_t new_command=(uintptr_t)fake_create(hp,type,callback,NULL);if(!new_command)return NULL;
    unsigned char saved[0x78];memcpy(saved,(void *)new_command,sizeof saved);
    for(uint32_t i=n;i>insert;--i)memcpy((void *)command_at(h,i),(void *)command_at(h,i-1),0x78);
    uintptr_t c=command_at(h,insert);memcpy((void *)c,saved,sizeof saved);*(uint8_t *)(c+0x60)=1;
    return (void *)c;
}
static void fake_remove(void *qp,int index) {
    uintptr_t h=(uintptr_t)qp-0x310;uint32_t n=U32(h,0x1218)-U32(h,0x121c);
    assert(index>=0 && (uint32_t)index<n);
    for(uint32_t i=(uint32_t)index;i+1<n;++i)memcpy((void *)command_at(h,i),(void *)command_at(h,i+1),0x78);
    U32(h,0x1218)--;removed++;
}
static void fake_disable(void *a) {
    DK2ML_Regs r={0};r.rcx=(uintptr_t)a;
    assert(end_pre(&r,NULL)==DK2ML_SKIP_ORIGINAL);U32(a,0x170)|=1;disabled++;
}
static void fake_move(void *a){(void)a;}
static float aim_direction[3];
static unsigned aim_updates;
static void record_aim(void *actor,const void *direction) {
    assert(actor==human);
    memcpy(aim_direction,direction,sizeof aim_direction);
    ++aim_updates;
}

static void setup(void) {
    static unsigned char *memory,*server;
    if(!memory){memory=calloc(1,globals->server+sizeof(uintptr_t));server=calloc(1,0x2e8+12000*8);assert(memory&&server);}
    image=(uintptr_t)memory;PTR(image,globals->server)=(uintptr_t)server;
    memset(server,0,0x2e8+12000*8);memset(human,0,sizeof human);memset(action,0,sizeof action);
    memset(next_action,0,sizeof next_action);memset(weapon,0,sizeof weapon);memset(sidearm,0,sizeof sidearm);memset(template,0,sizeof template);
    api=NULL;human_type=0x1234;human_vtable[1]=human_type;
    PTR(human,0)=(uintptr_t)human_vtable;U32(human,0x10)=1;F32(human,0x28)=100;
    PTR(server,0x2e8+8)=(uintptr_t)human;PTR(server,0x2e8+16)=(uintptr_t)action;
    PTR(server,0x2e8+24)=(uintptr_t)next_action;
    U32(action,0x10)=2;U32(action,0x13c)=SUPPRESSION;U32(action,0x16c)=1;U32(action,0x170)=2;U32(action,0x168)=PRIMARY_SLOT;
    F32(action,0x150)=10;F32(action,0x158)=20;
    U32(next_action,0x10)=3;U32(next_action,0x13c)=6;U32(next_action,0x16c)=1;
    actions[0]=(uintptr_t)action;actions[1]=(uintptr_t)next_action;PTR(human,0x1530)=(uintptr_t)actions;U32(human,0x1538)=1;
    PTR(human,0x1398)=PTR(human,0x12c8)=(uintptr_t)weapon;PTR(human,0x12e8)=(uintptr_t)sidearm;
    PTR(weapon,0x20)=PTR(sidearm,0x20)=(uintptr_t)template;U32(weapon,0x2c)=3;U32(sidearm,0x2c)=3;
    enabled=all_firearms=true;process_area=(void *)0x12345678;process_equip=(void *)0x23456789;
    create_command=fake_create;create_priority_command=fake_priority;remove_command=fake_remove;disable_action=fake_disable;move_origin=fake_move;
    aim_in_direction=record_aim;
    aim_updates=0;
    created=removed=disabled=0;
}
static void tick(void) {
    DK2ML_Regs r={0};r.rcx=(uintptr_t)action;
    assert(action_pre(&r,NULL)==DK2ML_SKIP_ORIGINAL);
}
static void transitions_do_not_cancel(void) {
    /* Guarded -> raise -> ready -> firing prep -> firing -> reload -> ready. */
    const uint32_t states[]={3,4,5,7,9,8,10,11,5,6,4,5};
    for(unsigned position=0;position<3;++position) {
        setup();U32(human,0x180)=position;tick();assert(created==1);
        for(unsigned i=0;i<sizeof states/sizeof *states;++i) {
            U32(weapon,0x2c)=states[i];tick();
            assert(!disabled && U32(action,0x188)==ACTIVE && find_command((uintptr_t)human,2));
        }
        assert(created==1);
    }
}
static void test_reload_tracking(void) {
    DK2ML_Regs orientation={.rcx=(uintptr_t)human};
    for(unsigned queued=0;queued<2;++queued) {
        setup();
        if(queued) {
            tick();
            assert(aim_updates==1 && aim_direction[0]==10 && aim_direction[2]==20);
        }
        U32(weapon,0x2c)=8;
        tick();
        assert(orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
        assert(aim_direction[0]==10 && aim_direction[2]==20);
        F32(human,0x6c)=3;
        U32(weapon,0x2c)=10;
        assert(orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
        assert(aim_direction[0]==7);
        F32(action,0x150)=-5;
        U32(weapon,0x2c)=11;
        assert(orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
        assert(aim_direction[0]==-8 && created==queued);
        assert(aim_updates==4);
        U32(weapon,0x2c)=5;
        assert(orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
        assert(aim_direction[0]==-8 && aim_updates==(queued ? 4u : 5u));
        tick();
        assert(created==1 && orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
        unsigned updates=aim_updates;
        fake_disable(action);
        assert(orientation_pre(&orientation,NULL)==DK2ML_CALL_ORIGINAL && aim_updates==updates);
    }
}

static void pending_reload_and_priority_work(void) {
    setup();U32(weapon,0x2c)=8;tick();assert(managed((uintptr_t)action) && !created);
    U32(weapon,0x2c)=10;tick();U32(weapon,0x2c)=11;tick();assert(!created && !disabled);
    U32(weapon,0x2c)=5;tick();assert(created==1 && find_command((uintptr_t)human,2));
    /* Interruptible idle work is preserved behind suppression, not a deadlock. */
    setup();uintptr_t idle=(uintptr_t)fake_create(human,18,(void *)0x3333,NULL);U32(idle,4)=77;
    tick();assert(U32(command_at((uintptr_t)human,0),8)==COMMAND_TAG);
    assert(U32(command_at((uintptr_t)human,1),4)==77 && created==2);
    tick();assert(created==2);fake_disable(action);
    assert(U32(command_at((uintptr_t)human,0),4)==77 && removed==1);
    /* Native protected commands retain priority and finish normally. */
    setup();uintptr_t reload=(uintptr_t)fake_create(human,19,(void *)0x4444,NULL);*(uint8_t *)(reload+0x60)=1;
    tick();assert(U32(command_at((uintptr_t)human,0),0)==19 && U32(command_at((uintptr_t)human,1),8)==COMMAND_TAG);
    fake_remove(human+0x310,0);tick();assert(created==2 && U32(command_at((uintptr_t)human,0),8)==COMMAND_TAG);
}
static void equip_progress_and_cancellation(void) {
    setup();U32(action,0x168)=SIDEARM_SLOT;tick();assert(created==1 && has_equip((uintptr_t)human,2));
    assert(U32(command_at((uintptr_t)human,0),0x58)==SIDEARM_SLOT);
    tick();assert(created==1); /* No duplicate equip while changing out/in. */
    PTR(human,0x1398)=(uintptr_t)sidearm;U32(sidearm,0x2c)=1;tick();assert(created==1 && !disabled);
    U32(sidearm,0x2c)=3;fake_remove(human+0x310,0);tick();
    uintptr_t fire=find_command((uintptr_t)human,2);assert(fire && U32(fire,0x58)==SIDEARM_SLOT);
    PTR(human,0x1398)=(uintptr_t)weapon;tick();assert(disabled==1 && !find_command((uintptr_t)human,2));
    /* Reaching the next explicit action still cancels even during equip. */
    setup();U32(action,0x168)=SIDEARM_SLOT;tick();U32(human,0x1538)=2;
    DK2ML_Regs collision={0};collision.rcx=(uintptr_t)human;collision.rdx=(uintptr_t)next_action;
    collision_pre(&collision,NULL);assert(U32(action,0x13c)==6);disable_pre(&(DK2ML_Regs){.rcx=(uintptr_t)action},NULL);
    fake_disable(action);collision_post(&collision,NULL);assert(!has_equip((uintptr_t)human,2));
    setup();tick();U32(human,0x1fc)=0x40;tick();assert(disabled==1); /* Sprint is a real cancellation. */
}
static unsigned button_calls;
static void *fake_button(void *button_template,void *def,int state,void *entry) {
    assert(button_template && U32(def,0)==SUPPRESSION && state==0);
    assert(U32(entry,8)==SIDEARM_SLOT);
    ++button_calls;return (void *)0x1234;
}
static void test_suppression_policy(void) {
    setup();tick();
    DK2ML_Regs orientation={.rcx=(uintptr_t)human};
    assert(orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
    enabled=false;assert(orientation_pre(&orientation,NULL)==DK2ML_CALL_ORIGINAL);
    enabled=true;U32(human,0x1fc)=0x40;assert(orientation_pre(&orientation,NULL)==DK2ML_CALL_ORIGINAL);

    uintptr_t saved_image=image;
    static unsigned char *mem,*client;
    static unsigned char client_h[0xe00],def[0x10c],gun[0x200];
    static uintptr_t vtable[2];
    if(!mem){mem=calloc(1,0x11172a0+8);client=calloc(1,0x2e8+12000*8);assert(mem&&client);}
    image=(uintptr_t)mem;
    client_human_type=0x4567;vtable[1]=client_human_type;PTR(client_h,0)=(uintptr_t)vtable;
    PTR(image,globals->client)=(uintptr_t)client;PTR(client,0x2e8+8)=(uintptr_t)client_h;
    U32(client_h,0x10)=1;U32(client_h,0x32c)=1;U32(client_h,0xd80)=SIDEARM_SLOT;
    PTR(client_h,0x430+SIDEARM_SLOT*0x58)=(uintptr_t)gun;
    PTR(image,0x1117298)=(uintptr_t)def;U32(image,0x11172a0)=1;
    U32(def,0)=SUPPRESSION;U32(def,0x34)=0;create_waypoint_button=fake_button;
    uintptr_t buttons[16]={0};uint32_t count=0;button_calls=0;
    assert(suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    assert(buttons[0]==0x1234 && count==1 && button_calls==1);
    count=16;assert(!suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    count=0;all_firearms=false;assert(!suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    all_firearms=true;U32(client_h,0x32c)=0;assert(!suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    U32(client_h,0x32c)=1;PTR(gun,0x198)=1;
    U32(gun,0xf0)=1u<<16;assert(!suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    U32(gun,0xf0)=(1u<<16)|30u;assert(suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    assert(count==1&&buttons[0]==0x1234&&button_calls==2);
    count=0;PTR(gun,0x198)=0;U32(def,0x34)=1;assert(!suppression_append_button((uintptr_t)client_h,1,buttons,&count));
    assert(count==0 && button_calls==2);
    U32(def,0x34)=0;
    image=saved_image;
}
static void test_mixed_firearm(void) {
    setup();PTR(template,0x198)=1;
    DK2ML_Regs regs={.rcx=(uintptr_t)action};
    assert(!firearm((uintptr_t)weapon));
    assert(action_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL&&!created&&!managed((uintptr_t)action));
    *(uint8_t *)(weapon+0x47)=1;
    assert(firearm((uintptr_t)weapon));tick();assert(created==1&&walking_primary((uintptr_t)human));
    DK2ML_Regs orientation={.rcx=(uintptr_t)human};
    assert(orientation_pre(&orientation,NULL)==DK2ML_SKIP_ORIGINAL);
    // Managed mixed firearms retain the ordinary fire-rate cap and sequence fallback.
    firing_human=(uintptr_t)human;suppression_fire_rate=5.0f;
    U32(weapon,0x2c)=9;U32(weapon,0x38)=70;
    DK2ML_Regs fire={.rcx=(uintptr_t)weapon,.rax=1};
    assert(fire_rate_pre(&fire,NULL)==DK2ML_CALL_ORIGINAL&&fire.scratch[0]==(uintptr_t)weapon);
    fire_rate_post(&fire,NULL);assert(U32(weapon,0x38)==200);
    unsigned char target[0xe0]={0};U32(target,0x28)=2;target[0x4b]=2;U32(target,0xa0)=1;
    DK2ML_Regs seq={.rcx=(uintptr_t)target};sequence_pre(&seq,NULL);sequence_post(&seq,NULL);
    assert(U32(target,0xb0)==1&&U32(target,0xb4)==1);
    U32(template,0x1f8)=1;U32(target,0xb0)=U32(target,0xb4)=3;
    sequence_post(&seq,NULL);assert(U32(target,0xb0)==3&&U32(target,0xb4)==3);
    U32(template,0x1f8)=0;*(uint8_t *)(weapon+0x47)=0;
    sequence_post(&seq,NULL);assert(U32(target,0xb0)==3&&U32(target,0xb4)==3);
    assert(fire_rate_pre(&fire,NULL)==DK2ML_CALL_ORIGINAL&&!fire.scratch[0]);
    firing_human=0;
    // Native-capable mixed primaries can still move with All Firearms disabled.
    setup();PTR(template,0x198)=1;*(uint8_t *)(weapon+0x47)=1;all_firearms=false;
    tick();assert(created==1&&walking_primary((uintptr_t)human));
    puts("PASS: mixed bullet/projectile firearms support moving suppression, menu and fire-rate; launcher-only firearms stay excluded.");
}
static void test_edit_event(void) {
    setup();tick();
    uintptr_t a=(uintptr_t)action,h=(uintptr_t)human;
    DK2ML_Regs r={.rcx=a,.r8=0x16};
    editing_action=(uintptr_t)next_action;
    assert(changed_event_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
    assert(managed(a) && find_command(h,2) && !removed);
    changed_event_post(&r,NULL);
    assert(editing_action==(uintptr_t)next_action);
    r.r8=0x15;
    assert(changed_event_pre(&r,NULL)==DK2ML_CALL_ORIGINAL);
    assert(!managed(a) && !find_command(h,2) && removed==1 && editing_action==a);
    DK2ML_Regs nested={.rcx=(uintptr_t)next_action,.r8=0x16};
    changed_event_pre(&nested,NULL);changed_event_post(&nested,NULL);
    assert(editing_action==a);
    F32(a,0x150)=42;
    changed_event_post(&r,NULL);
    assert(editing_action==(uintptr_t)next_action);
    editing_action=0;
    tick();
    uintptr_t c=find_command(h,2);
    assert(c && created==2 && F32(c,0x10)==42);
    tick();assert(created==2);
}
static void test_collision_dispatch(void) {
    setup();
    assert(suppression_collision_dispatch((uintptr_t)action,(uintptr_t)human));
    assert(managed((uintptr_t)action) && find_command((uintptr_t)human,2) && created==1);
    assert(!(U32(human,0x1fc)&1));
    tick();assert(created==1);

    setup();
    U32(action,0x168)=SIDEARM_SLOT;PTR(human,0x1398)=(uintptr_t)sidearm;
    assert(suppression_collision_dispatch((uintptr_t)action,(uintptr_t)human));
    assert(U32(find_command((uintptr_t)human,2),0x58)==SIDEARM_SLOT);

    setup();
    enabled=false;
    assert(!suppression_collision_dispatch((uintptr_t)action,(uintptr_t)human) && !created);
    enabled=true;U32(action,0x174)=5;
    assert(!suppression_collision_dispatch((uintptr_t)action,(uintptr_t)human) && !created);
    U32(action,0x174)=0;U32(action,0x13c)=6;
    assert(!suppression_collision_dispatch((uintptr_t)action,(uintptr_t)human) && !created);
}
static unsigned arc_calls;
static uintptr_t arc_expected_owner,arc_expected_target;
static void fake_arc_preview(void *ap,void *out1,void *out2) {
    uintptr_t a=(uintptr_t)ap;
    assert(out1 && out2);
    assert(F32(a,0x6c)==F32(arc_expected_owner,0x6c));
    assert(F32(a,0x74)==F32(arc_expected_owner,0x74));
    assert(PTR(a,0x248)==arc_expected_target && F32(preview_copy,4096)==0.0f);
    assert(F32(arc_expected_target,0x6c)==12.0f);
    ++arc_calls;
}
typedef struct HighlightResult {
    float outer,inner;
    uint32_t previous_geometry;
    float position;
} HighlightResult;
extern void test_highlight_bridge(uintptr_t action,HighlightResult *result);
extern void test_highlight_resume(void);

static void preview_circle(uintptr_t waypoint,uintptr_t actor) {
    float saved_radius=aim_radius;
    suppression_115_highlight_resume=(void*)test_highlight_resume;
    U32(waypoint,0x250)=UINT32_MAX;
    F32(waypoint,0x258)=7.5f;
    for(unsigned setting=1;setting<=9;setting+=8){
        aim_radius=setting/10.0f;
        HighlightResult native_inputs[]={
            {.outer=0.2f,.inner=0.2f}, /* Native default/fallback. */
            {.outer=0.65f,.inner=0.35f} /* Weapon-specific radii. */
        };
        for(unsigned i=0;i<sizeof native_inputs/sizeof *native_inputs;i++){
            HighlightResult result=native_inputs[i];
            test_highlight_bridge(waypoint,&result);
            assert(result.outer==aim_radius && result.inner==aim_radius);
            assert(result.previous_geometry==UINT32_MAX && result.position==7.5f);
        }
    }

    HighlightResult foreign={.outer=0.2f,.inner=0.35f};
    U32(actor,0x32c)=0;
    test_highlight_bridge(waypoint,&foreign);
    assert(foreign.outer==0.2f && foreign.inner==0.35f);
    U32(actor,0x32c)=1;
    enabled=false;
    test_highlight_bridge(waypoint,&foreign);
    assert(foreign.outer==0.2f && foreign.inner==0.35f);
    enabled=true;
    U32(waypoint,0x1f0)=0;
    test_highlight_bridge(waypoint,&foreign);
    assert(foreign.outer==0.2f && foreign.inner==0.35f);
    U32(waypoint,0x1f0)=SUPPRESSION;

    suppression_115_highlight_resume=NULL;
    aim_radius=saved_radius;
    puts("PASS: native preview bridge overrides default and weapon-specific radii only for local suppression previews");
}
static void active_arc_rendering(void) {
    static unsigned char actor[0xe00],wp[0x300],target[0x100],gun[0x200],copy[8192];
    static unsigned char *mem,*client;
    static uintptr_t av[2],wv[2];
    if(!mem){mem=calloc(1,globals->client+sizeof(uintptr_t));client=calloc(1,0x2e8+12000*8);assert(mem&&client);}
    uintptr_t saved_image=image;
    unsigned char *saved_copy=preview_copy;
    void (*saved_function)(void *,void *,void *)=preview_function;
    image=(uintptr_t)mem;preview_copy=copy;preview_function=fake_arc_preview;
    client_human_type=0x4567;client_action_type=0x5678;av[1]=client_human_type;wv[1]=client_action_type;
    PTR(actor,0)=(uintptr_t)av;PTR(wp,0)=(uintptr_t)wv;
    PTR(image,globals->client)=(uintptr_t)client;
    PTR(client,0x2e8+8)=(uintptr_t)actor;PTR(client,0x2e8+16)=(uintptr_t)wp;
    U32(actor,0x10)=1;U32(actor,0x32c)=1;
    U32(wp,0x10)=2;U32(wp,0x1f0)=SUPPRESSION;U32(wp,0x220)=1;U32(wp,0x224)=2;
    U32(wp,0x21c)=PRIMARY_SLOT;PTR(actor,0x430+PRIMARY_SLOT*0x58)=(uintptr_t)gun;
    PTR(wp,0x248)=(uintptr_t)target;U32(target,0x10)=3;
    F32(wp,0x6c)=2;F32(wp,0x74)=4;F32(wp,0x204)=12;F32(wp,0x20c)=20;
    F32(actor,0x6c)=3;F32(actor,0x74)=5;F32(target,0x6c)=12;F32(target,0x74)=20;
    F32(copy,4096)=1.0f;enabled=true;arc_calls=0;
    memset(active_arcs,0,sizeof active_arcs);
    arc_expected_owner=(uintptr_t)actor;arc_expected_target=(uintptr_t)target;
    DK2ML_Regs regs={.rcx=(uintptr_t)wp};
    assert(arc_update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);arc_update_post(&regs,NULL);
    assert(arc_calls==1 && F32(wp,0x6c)==2 && F32(wp,0x74)==4);
    assert(F32(wp,0x204)==12 && F32(wp,0x20c)==20 && F32(copy,4096)==1);
    arc_update_pre(&regs,NULL);arc_update_post(&regs,NULL);assert(arc_calls==1);
    F32(actor,0x6c)=4;arc_update_pre(&regs,NULL);arc_update_post(&regs,NULL);assert(arc_calls==2);
    *(uint8_t *)(wp+0x268)=1;arc_update_pre(&regs,NULL);
    *(uint8_t *)(wp+0x268)=0;arc_update_post(&regs,NULL);assert(arc_calls==3);
    F32(target,0x74)=21;arc_update_pre(&regs,NULL);arc_update_post(&regs,NULL);assert(arc_calls==4);
    U32(wp,0x224)=0;arc_update_pre(&regs,NULL);arc_update_post(&regs,NULL);
    assert(arc_calls==4 && *(uint8_t *)(wp+0x268)==1 && !active_arcs[2].action);
    U32(wp,0x224)=2;enabled=false;arc_update_pre(&regs,NULL);arc_update_post(&regs,NULL);assert(arc_calls==4);
    enabled=true;preview_circle((uintptr_t)wp,(uintptr_t)actor);
    image=saved_image;preview_copy=saved_copy;preview_function=saved_function;
}
static void stepped_settings(void) {
    minimum_distance=1.26f;aim_radius=0.15f;suppression_fire_rate=24.6f;
    normalize_settings();
    assert(minimum_distance==1.3f && minimum_distance_option==12);
    assert(aim_radius==0.2f && aim_radius_option==1);
    assert(suppression_fire_rate==25.0f && fire_rate_option==25);
    minimum_distance=10.0f;aim_radius=0.05f;suppression_fire_rate=0.1f;
    normalize_settings();
    assert(minimum_distance==2.5f && aim_radius==0.1f && fire_rate_option==1);
    suppression_fire_rate=0;normalize_settings();assert(fire_rate_option==0);
    suppression_fire_rate=99;normalize_settings();assert(fire_rate_option==25);
    minimum_distance=NAN;aim_radius=NAN;suppression_fire_rate=NAN;normalize_settings();
    assert(minimum_distance==1.0f && aim_radius==0.2f && fire_rate_option==5);
    for(int i=0;i<25;++i){
        minimum_distance=(i+1)/10.0f;normalize_settings();assert(minimum_distance_option==i);
    }
    for(int i=0;i<9;++i){
        aim_radius=(i+1)/10.0f;normalize_settings();assert(aim_radius_option==i);
    }
    for(int i=0;i<=25;++i){
        suppression_fire_rate=(float)i;normalize_settings();assert(fire_rate_option==i);
    }
    /* Reset invokes the regular settings callback, which reads game globals. */
    setup();
    reset_module_settings();assert(suppression_fire_rate==5.0f && fire_rate_option==5);
}
/* Independent hash calculation from the verified XML strings. */
static uint32_t equipment_hash(const char *text) {
    uint32_t hash=2166136261u;
    for(;*text;++text)hash=(hash^(unsigned char)*text)*16777619u;
    return hash;
}
static void check_fire_rate(uint32_t category,uint32_t name,uint16_t capacity,bool exempt) {
    U32(template,0x68)=category;U32(template,0x30)=name;
    *(uint16_t *)(weapon+0x4a)=capacity;
    *(uint16_t *)(weapon+0x4c)=999; /* Must not be read as magazine capacity. */
    U32(weapon,0x2c)=9;U32(weapon,0x38)=70;
    DK2ML_Regs regs={.rcx=(uintptr_t)weapon,.rax=1};
    assert(fire_rate_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
    assert((regs.scratch[0]==0)==exempt);
    fire_rate_post(&regs,NULL);
    assert(U32(weapon,0x38)==(exempt?70u:200u));
}
static void machine_gun_rate_exemption(void) {
    setup();
    mg_exemption_available=true;suppression_fire_rate=5.0f;
    firing_human=(uintptr_t)human;U32(action,0x188)=ACTIVE;
    const char *const categories[]={"lmg","uslmg","opforlmg","gpmg","AfrLMG"};
    const char *const ordinary[]={"rifle","pistol","hmg","LMG","afrlmg","customlmg"};
    const char *const rifle_mgs[]={
        "M240L",
        "M249SPW",
        "M249Sup",
        "M249SPW CIA BOps",
        "M249SPW Sup CIA BOps",
        "MG338",
        "MG338Sup",
        "MK48",
        "MK48Sup",
        "MK48 CIA BOps",
        "MK48 Sup CIA BOps",
        "PKP CIA BOps",
        "RP46_MG",
        "reg_LAMG",
        "reg_LAMG_Sup",
        "reg_M240",
        "reg_MK17CON556",
        "reg_MK17CON556_Sup",
        "reg_MK46_mod0",
        "reg_MK46_mod0_Sup",
        "reg_MK46_mod1",
        "reg_MK46_mod1_Sup",
        "reg_MK48_mod0",
        "reg_MK48_mod1",
        "sfg_LAMG",
        "sfg_LAMG_Sup",
        "sfg_MK46_mod0",
        "sfg_MK46_mod0_Sup",
        "sfg_MK48_mod0",
        "sfg_MK48_mod1",
        "Nowheraki_Army_HK21E_NGF",
        "Nowheraki_Army_PKM_NGF",
        "Nowheraki_Army_RP46_NGF",
        "Nowheraki_Army_RPD_NGF",
        "Nowheraki_Army_RPK_Drum_NGF",
        "Nowheraki_Army_RPK_NGF",
        "Russian_RPD_Assault_NGF",
        "Ultranationalists_PKP_NGF",
    };
    for(unsigned i=0;i<sizeof categories/sizeof *categories;i++){
        uint32_t category=equipment_hash(categories[i]);
        check_fire_rate(category,0,0,false);
        check_fire_rate(category,0,30,false);
        check_fire_rate(category,0,39,false);
        check_fire_rate(category,0,40,true);
        check_fire_rate(category,0,41,true);
        check_fire_rate(category,0,200,true);
    }
    for(unsigned i=0;i<sizeof ordinary/sizeof *ordinary;i++)
        check_fire_rate(equipment_hash(ordinary[i]),0,100,false);
    check_fire_rate(0,0,100,false);
    for(unsigned i=0;i<sizeof rifle_mgs/sizeof *rifle_mgs;i++){
        uint32_t name=equipment_hash(rifle_mgs[i]);
        check_fire_rate(equipment_hash("rifle"),name,39,false);
        check_fire_rate(equipment_hash("rifle"),name,40,true);
        check_fire_rate(equipment_hash("rifle"),name,100,true);
        check_fire_rate(equipment_hash("pistol"),name,100,false);
        check_fire_rate(equipment_hash("hmg"),name,100,false);
        check_fire_rate(0,name,100,false);
    }
    const char *const capped_rifles[]={"M4","MG338_custom","mg338","CAG_LVAW_40","STS_LVAW_40","FOG_LVAW_40","P90 SSI","MP7 CIA BOps","G36E Drum EZAPAC"};
    for(unsigned i=0;i<sizeof capped_rifles/sizeof *capped_rifles;i++){
        check_fire_rate(equipment_hash("rifle"),equipment_hash(capped_rifles[i]),40,false);
        check_fire_rate(equipment_hash("rifle"),equipment_hash(capped_rifles[i]),100,false);
    }
    const char *const mounted[]={
        "AAV7A1_M2HB_NGF",
        "BMP_PKT_NGF",
        "BTR80_KPVT_NGF",
        "DSHK_Mount",
        "humvee_m2hb_esp",
        "leo2_mg3Coaxial_esp",
        "leo2e_mg3Coaxial_esp",
        "lince_m2hb_esp",
        "M1A1_M240_NGF",
        "m60_m2hb_esp",
        "Stryker_M2HB_NGF",
        "T72_PKT_NGF",
    };
    for(unsigned i=0;i<sizeof mounted/sizeof *mounted;i++)
        check_fire_rate(equipment_hash("rifle"),equipment_hash(mounted[i]),250,false);
    check_fire_rate(equipment_hash("lmg"),equipment_hash("mg42_kneel_esp_mount"),100,false);
    check_fire_rate(equipment_hash("lmg"),equipment_hash("mg42_prone_esp_mount"),100,false);
    mg_exemption_available=false;
    check_fire_rate(equipment_hash("lmg"),0,100,false);
    check_fire_rate(equipment_hash("rifle"),equipment_hash("MG338"),100,false);
    mg_exemption_available=true;U32(template,0x68)=equipment_hash("rifle");
    U32(template,0x30)=equipment_hash("M4");
    DK2ML_Regs regs={.rcx=(uintptr_t)weapon,.rax=1};
    U32(weapon,0x38)=300;fire_rate_pre(&regs,NULL);fire_rate_post(&regs,NULL);
    assert(U32(weapon,0x38)==300); /* Do not accelerate slower guns. */
    U32(weapon,0x38)=70;regs.rax=0;
    fire_rate_pre(&regs,NULL);fire_rate_post(&regs,NULL);
    assert(U32(weapon,0x38)==70); /* Failed native shot. */
    regs.rax=1;firing_human=0;
    fire_rate_pre(&regs,NULL);fire_rate_post(&regs,NULL);
    assert(U32(weapon,0x38)==70); /* Normal fire. */
    firing_human=(uintptr_t)human;suppression_fire_rate=0;
    fire_rate_pre(&regs,NULL);fire_rate_post(&regs,NULL);
    assert(U32(weapon,0x38)==70);
    firing_human=0;mg_exemption_available=false;suppression_fire_rate=5.0f;
    puts("PASS: 40-round capacity threshold, handheld MG categories, 38 exact rifle IDs, mounted/ordinary exclusions and normal fire unchanged");
}
static void area_shot_radius(void) {
    {
        setup();
        tick();
        uintptr_t h=(uintptr_t)human;
        uintptr_t command=find_command(h,2);
        assert(command);
        U32(h,0x1fc)=0x08; /* Keep the native aim interpolation out of this fixture. */
        DK2ML_Regs area={.rcx=h,.rdx=command};
        assert(area_pre(&area,NULL)==DK2ML_CALL_ORIGINAL && firing_human==h);

        unsigned char target[0xe0]={0};
        /* ProcessCmdAreaSuppression sets +0x53 before the native shooting call.
           The legacy offset by itself must leave spread untouched. */
        const size_t flag=0x53,other_flag=0x4b;
        F32(target,0x10)=10.0f;
        F32(target,0x14)=20.0f;
        F32(target,0x38)=0.4f;
        U32(target,0x28)=2;
        DK2ML_Regs shot={.rcx=h,.rdx=(uintptr_t)target};
        for(unsigned setting=1;setting<=9;setting+=8) {
            aim_radius=setting/10.0f;
            target[other_flag]=2;
            assert(shot_pre(&shot,NULL)==DK2ML_CALL_ORIGINAL && F32(target,0x38)==0.4f);
            target[other_flag]=0;
            target[flag]=2;
            unsigned char before[sizeof target];
            memcpy(before,target,sizeof target);
            assert(shot_pre(&shot,NULL)==DK2ML_CALL_ORIGINAL);
            assert(F32(target,0x38)==aim_radius);
            assert(memcmp(before,target,0x38)==0);
            assert(memcmp(before+0x3c,target+0x3c,sizeof target-0x3c)==0);
            shot_post(&shot,NULL);
            assert(memcmp(before,target,sizeof target)==0);
            target[flag]=0;
        }
        area_post(&area,NULL);
        target[flag]=2;
        assert(shot_pre(&shot,NULL)==DK2ML_CALL_ORIGINAL && F32(target,0x38)==0.4f);
    }
    aim_radius=0.2f;
    puts("Native area-shot target: PASS (0.1m and 0.9m, other fields preserved, original radius restored).");
}

static void test_shared_waypoint_edit(void) {
    setup();
    unsigned before_pre=clear_edit_pre_calls,before_post=clear_edit_post_calls;
    uintptr_t waypoint=(uintptr_t)action;
    U32(waypoint,0x13c)=7;
    editing_action=(uintptr_t)next_action;
    DK2ML_Regs regs={.rcx=waypoint};
    assert(changed_action_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
    assert(regs.scratch[0]==(uintptr_t)next_action && regs.scratch[2]==waypoint);
    changed_action_post(&regs,NULL);
    assert(editing_action==(uintptr_t)next_action);
    assert(clear_edit_pre_calls==before_pre+1 && clear_edit_post_calls==before_post+1);
    regs=(DK2ML_Regs){.rcx=waypoint,.r8=0x16};
    changed_event_pre(&regs,NULL);
    changed_event_post(&regs,NULL);
    assert(clear_edit_pre_calls==before_pre+1 && clear_edit_post_calls==before_post+1);
    editing_action=0;
    puts("116 waypoint edits reach both suppression and automatic hold tracking through one hook");
}

static void preview_contract_115(void){
    assert(sizeof preview_original_115==1474);
    assert(sizeof preview_runtime_115/sizeof *preview_runtime_115==6);
    assert(sizeof preview_relocs_115/sizeof *preview_relocs_115==25);
    assert(preview_relocs_115[11].target_rva==UINT32_MAX);
    assert(preview_relocs_115[12].target_rva==UINT32_MAX-1);
    for(unsigned i=0;i<sizeof preview_relocs_115/sizeof *preview_relocs_115;i++){
        assert(preview_relocs_115[i].displacement+4<=PREVIEW_SIZE_115);
        assert(preview_relocs_115[i].end<=PREVIEW_SIZE_115);
    }
}
static void active_suppression_engagement(void) {
    setup();
    float target[3];
    assert(gameplay_active_suppression_target(human,target));
    assert(target[0]==10 && target[2]==20);
    U32(action,0x174)=1;
    assert(!gameplay_active_suppression_target(human,target));
    U32(action,0x174)=0;
    U32(action,0x170)=0;
    assert(!gameplay_active_suppression_target(human,target));
    U32(action,0x170)=2;
    actions[0]=(uintptr_t)next_action;
    actions[1]=(uintptr_t)action;
    U32(human,0x1538)=2;
    assert(!gameplay_active_suppression_target(human,target));
}
int main(void) {
    active_suppression_engagement();
    preview_contract_115();
    machine_gun_rate_exemption();
    area_shot_radius();
    stepped_settings();active_arc_rendering();
    
    test_reload_tracking();
    transitions_do_not_cancel();pending_reload_and_priority_work();equip_progress_and_cancellation();test_suppression_policy();test_mixed_firearm();test_edit_event();test_collision_dispatch();
    test_shared_waypoint_edit();
    puts("Suppression startup: ready/aim/reload transitions survive; queue/equip progress; foreign work preserved; explicit cancellation intact.");
    return 0;
}
