#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
static bool test_local_session=true;
bool gameplay_hvt_local_session(void) { return test_local_session; }
static unsigned reload_checks;
uint32_t gameplay_reload_completed_run(uintptr_t human,uintptr_t waypoint_type) {
    assert(human && waypoint_type);
    ++reload_checks;
    return 0;
}
void gameplay_contact_toggle_notice(const char *message) { (void)message; }
static uint32_t test_suppression_action;
uint32_t gameplay_suppression_trace_action(uintptr_t human,uintptr_t action_type){
    assert(human && action_type);return test_suppression_action;
}
#include "moving_throws.c"
#include <stdlib.h>
#include <stdio.h>

static uintptr_t human_table[]={0,456}, server_action_table[]={0,789};

static void init_entity_types(uintptr_t human,uintptr_t action) {
    human_type=human_table[1];
    action_server_type=server_action_table[1];
    P(human,0)=(uintptr_t)human_table;
    P(action,0)=(uintptr_t)server_action_table;
}

static void test_log(const char *format,...) { (void)format; }
static void test_refresh(void *waypoint) { (void)waypoint; assert(false); }

static uintptr_t stock_model;
static unsigned fire_loads;
static uintptr_t test_load_model(const char *path) {
    assert(!strcmp(path,"data/animations/khm/rifle/fire_aim.khm"));
    ++fire_loads;return stock_model;
}
static void test_fire_pose(void) {
    uintptr_t c=(uintptr_t)calloc(1,0x1100),m=(uintptr_t)calloc(1,0x6c60);
    assert(c && m);
    uintptr_t model[24]={0},running[16]={0},other[16]={0};
    static KhmTransform source[54*31],stock[44*6];
    KhmAnimation src={source,54,31,33.333f},dst={stock,44,6,33.333f};
    uintptr_t a=(uintptr_t)running,b=(uintptr_t)other,clips[3]={b,0,a};
    stock_model=(uintptr_t)model;load_fire_model=test_load_model;suppression_client=c;
    P(c,0x178)=m;*(float *)(c+0x35c)=1;
    U(m,0)=54;P(m,0x6c48)=(uintptr_t)clips;U(m,0x6c50)=3;
    /* Real animation-only model: bone and helper arrays are absent. */
    P(stock_model,0xa8)=(uintptr_t)&dst;
    for(unsigned i=0;i<54*31;i++) {
        source[i].qRot[3]=1;source[i].vTrans[0]=(float)i;
    }
    for(unsigned i=0;i<44*6;i++) {
        stock[i].qRot[3]=1;stock[i].vTrans[0]=(float)i;
        stock[i].vScale[0]=1;
    }
    /* Test shortest-arc interpolation and exact endpoint retention. */
    stock[1].qRot[3]=-1;stock[1].vScale[0]=2;
    strcpy((char *)a,"longBarrel_aim");P(a,0x38)=(uintptr_t)&src;
    *(float *)(a+0x5c)=1000;*(float *)(a+0x60)=33.333f;U(a,0x68)=31;
    for(unsigned i=43;i<54;i++)
        strcpy((char *)(m+8+i*0xa8+0x60),ares_helpers[i-43]);
    U(m,0x4220)=45;
    DK2ML_Regs outer={.rcx=m},inner={.rcx=m};
    for(unsigned i=0;i<5;i++) {
        U(m,0)=i==0?43:54;dst.numNodeFrames=i==1?5:6;
        suppression_client=i==2?0:c;*(float *)(c+0x35c)=i==3?0:1;
        strcpy((char *)a,i==4?"rifle_character_fire":"longBarrel_aim");
        blend_pre(&outer,NULL);assert(!outer.scratch[3] && P(a,0x38)==(uintptr_t)&src);
        blend_post(&outer,NULL);
    }
    strcpy((char *)a,"longBarrel_aim");memcpy(other,running,sizeof running);
    strcpy((char *)b,"rifle_character_walk_aim_r");
    fire_loads=0;
    blend_pre(&outer,NULL);
    assert(!outer.scratch[0] && outer.scratch[3]);
    KhmAnimation *pose=(KhmAnimation *)P(a,0x38);
    assert(pose!=&src && pose->numNodes==54 && pose->numNodeFrames==31);
    assert(pose->frameDurationMs==src.frameDurationMs);
    assert(U(a,0x68)==31 && *(float *)(a+0x60)==33.333f);
    assert(pose->pNodeTransforms[3].qRot[3]>0.999f);
    assert(pose->pNodeTransforms[3].vScale[0]==1.5f);
    assert(pose->pNodeTransforms[45*31+30].vTrans[0]==stock[43*6+5].vTrans[0]);
    assert(!memcmp(pose->pNodeTransforms+43*31,source+43*31,31*sizeof(*source)));
    assert(!memcmp(pose->pNodeTransforms+44*31,source+44*31,31*sizeof(*source)));
    *(float *)(a+0x58)=42;
    /* Same layout/cache, different nested clip and independent restoration. */
    strcpy((char *)b,"longBarrel_aim");clips[0]=b;clips[1]=0;clips[2]=0;
    U(m,0x6c50)=1;
    blend_pre(&inner,NULL);
    assert(inner.scratch[3] && inner.scratch[3]!=outer.scratch[3]);
    assert(P(b,0x38)==(uintptr_t)pose && fire_loads==1);
    blend_post(&inner,NULL);assert(P(b,0x38)==(uintptr_t)&src && P(a,0x38)==(uintptr_t)pose);
    blend_post(&outer,NULL);assert(P(a,0x38)==(uintptr_t)&src && U(a,0x68)==31 &&
        *(float *)(a+0x60)==33.333f && *(float *)(a+0x58)==42);
    /* Layouts omitting shield and/or Prop_L move Prop_R to 44 or 43. */
    for(unsigned prop=43;prop<=44;prop++) {
        unsigned n=52+prop-43;
        U(m,0)=n;U(m,0x4220)=prop;
        for(unsigned i=43;i<n;i++)
            strcpy((char *)(m+8+i*0xa8+0x60),ares_helpers[i-43+54-n]);
        blend_pre(&outer,NULL);assert(outer.scratch[3]);
        KhmAnimation *p=(KhmAnimation *)P(b,0x38);
        assert(p->numNodes==(int32_t)n && p!=pose);
        assert(p->pNodeTransforms[prop*31+30].vTrans[0]==stock[43*6+5].vTrans[0]);
        assert(!memcmp(p->pNodeTransforms+(n-1)*31,source+53*31,31*sizeof(*source)));
        blend_post(&outer,NULL);assert(P(b,0x38)==(uintptr_t)&src);
    }
    /* Native base-pose fill can handle a missing trailing helper only. */
    U(m,0)=55;U(m,0x4220)=45;
    for(unsigned i=43;i<54;i++)
        strcpy((char *)(m+8+i*0xa8+0x60),ares_helpers[i-43]);
    strcpy((char *)(m+8+54*0xa8+0x60),"vest_back_m320");
    blend_pre(&outer,NULL);assert(outer.scratch[3] && P(b,0x38)==(uintptr_t)pose);
    blend_post(&outer,NULL);
    strcpy((char *)(m+8+48*0xa8+0x60),"vest_back_m320");
    blend_pre(&outer,NULL);assert(!outer.scratch[3] && P(b,0x38)==(uintptr_t)&src);
    blend_post(&outer,NULL);
    ++fire_pose_generation;
    load_fire_model=NULL;suppression_client=0;stock_model=0;
    free((void *)m);free((void *)c);
    puts("PASS: ARES 31-frame remap, helper tracks, prop indices, cache and nested pAnim restoration");
}
static void test_client_transition(void) {
    uintptr_t client=(uintptr_t)calloc(1,0x60a08), server=(uintptr_t)calloc(1,0x60a08);
    uintptr_t client_human[3]={0}, human[3]={0}, action[3]={0};
    uintptr_t ch=(uintptr_t)client_human,h=(uintptr_t)human,a=(uintptr_t)action;
    assert(client && server);
    init_entity_types(h,a);
    U(ch,0x10)=U(h,0x10)=1; U(a,0x10)=2;
    P(client,0x2f0)=ch; P(server,0x2f0)=h; P(server,0x2f8)=a;
    run_client_slot=&client;server_slot=&server;
    refresh_waypoint_visuals=test_refresh;
    DK2ML_Regs regs={.rcx=ch};
    DK2ML_API loader={.Log=test_log};
    api=&loader;

    /* After pool reuse, a different entity type can occupy the same ID
       and allocation. The buffers deliberately end before human/action fields. */
    P(h,0)=(uintptr_t)server_action_table;
    throws[0]=(Throw){.human=h,.action=a,.human_id=1,.action_id=2};
    assert(client_update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL && !reload_checks);
    verbose_trace=true;
    trace_observe(&throws[0],"reused human");
    verbose_trace=false;
    assert(throws[0].trace_liveness==LIFE_HUMAN);
    P(h,0)=(uintptr_t)human_table;
    P(a,0)=(uintptr_t)human_table;
    assert(throw_life(&throws[0])==LIFE_ACTION);
    /* Both pools can still be populated during native teardown. */
    *(uint8_t *)(server+0x60a00)=1;
    assert(client_update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL && !reload_checks);
    *(uint8_t *)(server+0x60a00)=0;
    P(client,0x2f0)=0;
    assert(client_update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL && !reload_checks);
    P(client,0x2f0)=ch;
    memset(throws,0,sizeof throws);
    test_local_session=false;
    assert(client_update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL && !reload_checks);
    test_local_session=true;
    assert(client_update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL && reload_checks==1);

    api=NULL; refresh_waypoint_visuals=NULL; run_client_slot=NULL; server_slot=NULL;
    free((void *)client); free((void *)server);
    puts("PASS: client transition rejects recycled entities, teardown and nonlocal reload reads");
}

/* Use the production start, movement, windup, release and finish callbacks
   rather than merely testing a translated vector. */
static void test_angled_throws(void) {
    throw_mode=THROW_MODE_MOVING;
    uintptr_t h=(uintptr_t)calloc(1,0x1600),a=(uintptr_t)calloc(1,0x200);
    uintptr_t server=(uintptr_t)calloc(1,0x400),item=(uintptr_t)calloc(1,0x60);
    uintptr_t actions[]={a};
    assert(h && a && server && item);
    server_slot=&server;P(server,0x2e8+8)=h;P(server,0x2e8+16)=a;
    init_entity_types(h,a);
    U(h,0x10)=1;U(a,0x10)=2;U(a,0x16c)=1;
    U(a,0x170)=2;U(a,0x168)=1;
    P(h,0x1530)=(uintptr_t)actions;U(h,0x1538)=1;
    P(h,0x12c0+8)=item;P(h,0x1398)=item;
    U(item,0x28)=1;U(item,0x2c)=5;U(item,0x3c)=2;
    const uint32_t first=30;
    for(int side=-1;side<=1;side+=2) {
        U(a,0x13c)=ACTION_THROW;U(a,0x188)=0;
        U(h,0x15c)=0;U(h,0x180)=20;
        U(h,0x1218)=U(h,0x121c)=first;
        V(h,0x6c)=(Vec3){10,0,10};V(a,0x178)=V(h,0x6c);
        V(a,0x144)=(Vec3){10,1,10+(float)side};V(a,0x150)=(Vec3){20,0,10};
        U(h,0x1fc)=SPRINT;U(h,0x204)=70;
        DK2ML_Regs collision={.rcx=h,.rdx=a},start={.rcx=a},move={.rcx=h};
        DK2ML_Regs cmd={.rcx=h,.rdx=command(h,first+2)},release={.rcx=item},finish={.rcx=a};
        collision_pre(&collision,NULL);
        U(h,0x1fc)=STAND;U(h,0x204)=0;
        grenade_action_pre(&start,NULL);collision_post(&collision,NULL);
        assert(start.scratch[0]==h && (start.scratch[3]&START_ANGLED));
        U(a,0x188)=1;
        U(command(h,first),0)=17;U(command(h,first+1),0)=0;
        U(command(h,first+2),0)=2;U(command(h,first+3),0)=0;U(command(h,first+4),0)=17;
        U(command(h,first+2),4)=0;U(command(h,first+2),0x58)=1;U(command(h,first+2),0x64)=0;
        U(h,0x1218)=first+6;action_post(&start,NULL);assert(!find_throw(h));
        U(h,0x1218)=first+5;action_post(&start,NULL);
        Throw *tracked=find_throw(h);assert(tracked && tracked->angled && tracked->resume_running);
        assert(throw_life(tracked)==LIFE_LIVE);
        U(a,0x170)=0;assert(throw_life(tracked)==LIFE_FLAGS && !find_throw(h));
        U(a,0x170)=2;assert(find_throw(h)==tracked);
        U(a,0x13c)=ACTION_SPRINT;assert(throw_life(tracked)==LIFE_TYPE && !find_throw(h));
        U(a,0x13c)=ACTION_THROW;
        P(server,0x2e8+16)=0;assert(throw_life(tracked)==LIFE_ACTION && !find_throw(h));
        P(server,0x2e8+16)=a;assert(find_throw(h)==tracked);
        enabled=false; // A started throw finishes consistently across a toggle.
        movement_pre(&move,NULL);assert(!(U(h,0x1fc)&STAND));
        movement_post(&move,NULL);assert(U(h,0x1fc)&STAND);
        assert(tracked->trace_gate==WALK_ALLOWED && tracked->trace_checks==1 && tracked->trace_allowed==1);
        U(h,0x121c)=first+2;
        V(cmd.rdx,0x10)=V(a,0x144);V(cmd.rdx,0x1c)=V(a,0x150);
        V(h,0x6c)=(Vec3){11,0.25f,10.5f};
        throw_command_pre(&cmd,NULL);
        Vec3 origin=V(cmd.rdx,0x10),target=V(cmd.rdx,0x1c);
        assert(origin.x==11 && origin.y==1.25f && origin.z==10.5f+side);
        assert(target.x==20 && target.y==0 && target.z==10);
        V(item,0x40)=origin;V(item,0x50)=target;
        V(h,0x6c)=(Vec3){12,0.5f,11};
        release_for_item(&release,item,true);
        release_for_item(&release,item,true);
        assert(tracked->released && !tracked->windup_seen);
        assert(V(item,0x40).x==12 && V(item,0x40).y==1.5f && V(item,0x40).z==11+side);
        assert(!release.scratch[0] && memcmp(&target,(void *)(item+0x50),sizeof target)==0);
        U(h,0x121c)=first+5;
        assert(finish_pre(&finish,NULL)==DK2ML_SKIP_ORIGINAL);
        assert(U(a,0x13c)==ACTION_SPRINT && (U(h,0x1fc)&SPRINT) && !(U(h,0x1fc)&STAND));
        enabled=true;
    }
    /* A no-route angled throw must still keep its native source and finish. */
    U(a,0x13c)=ACTION_THROW;U(a,0x188)=0;
    U(h,0x15c)=U(h,0x180)=0;U(h,0x1fc)=STAND;U(h,0x204)=0;
    U(h,0x1218)=U(h,0x121c)=first;
    V(h,0x6c)=V(a,0x178);
    DK2ML_Regs start={.rcx=a},move={.rcx=h},cmd={.rcx=h,.rdx=command(h,first+2)},finish={.rcx=a};
    grenade_action_pre(&start,NULL);
    assert((start.scratch[3]&(START_ANGLED|START_STATIONARY))==(START_ANGLED|START_STATIONARY));
    U(a,0x188)=1;U(h,0x1218)=first+5;action_post(&start,NULL);
    assert(find_throw(h) && find_throw(h)->stationary_start);
    movement_pre(&move,NULL);assert(U(h,0x1fc)&STAND);
    assert(find_throw(h)->trace_gate==WALK_NO_PATH && find_throw(h)->trace_checks==1 && !find_throw(h)->trace_allowed);
    U(h,0x121c)=first+2;V(cmd.rdx,0x10)=V(a,0x144);
    throw_command_pre(&cmd,NULL);
    assert(memcmp((void *)(cmd.rdx+0x10),(void *)(a+0x144),sizeof(Vec3))==0);
    assert(finish_pre(&finish,NULL)==DK2ML_CALL_ORIGINAL);
    memset(throws,0,sizeof throws);server_slot=NULL;human_type=0;
    throw_mode=THROW_MODE_MOVING;
    free((void *)h);free((void *)a);free((void *)server);free((void *)item);
    puts("PASS: angled left/right moving throws, native queue refusal, lateral launch offsets, unchanged target and spread, sprint handoff, stationary preservation");
}

static void test_throw_mode_migration(void) {
    wchar_t dir[MAX_PATH],file[MAX_PATH],value[32];
    assert(GetTempPathW(MAX_PATH,dir) && GetTempFileNameW(dir,L"gtm",0,file));
    const wchar_t *section=L"MovingThrows";
    assert(WritePrivateProfileStringW(section,L"Enabled",L"0",file));
    assert(WritePrivateProfileStringW(section,L"WaitForDetonation",L"1",file));
    assert(WritePrivateProfileStringW(section,L"ToggleKey",L"75",file));
    assert(WritePrivateProfileStringW(section,L"ToggleModifiers",L"3",file));
    assert(WritePrivateProfileStringW(L"ThrowAccuracy",L"MaxMissAt20m",L"0.9",file));
    const wchar_t *const old[]={L"RegularEnabled",L"AngledEnabled",L"RegularSmart",L"AngledSmart"};
    for(unsigned i=0;i<4;i++)assert(WritePrivateProfileStringW(section,old[i],i%2?L"1":L"0",file));
    assert(load_throw_mode(file)==THROW_MODE_SMART);
    assert(GetPrivateProfileIntW(section,L"ThrowMode",99,file)==2);
    for(unsigned i=0;i<4;i++)assert(!GetPrivateProfileStringW(section,old[i],L"",value,32,file));
    assert(GetPrivateProfileIntW(section,L"Enabled",99,file)==0);
    assert(GetPrivateProfileIntW(section,L"WaitForDetonation",99,file)==1);
    assert(GetPrivateProfileIntW(section,L"ToggleKey",99,file)==75);
    assert(GetPrivateProfileIntW(section,L"ToggleModifiers",99,file)==3);
    assert(GetPrivateProfileStringW(L"ThrowAccuracy",L"MaxMissAt20m",L"",value,32,file)&&!wcscmp(value,L"0.9"));
    for(int mode=0;mode<3;mode++) {
        assert(WritePrivateProfileStringW(section,L"ThrowMode",mode==0?L"0":mode==1?L"1":L"2",file));
        assert(load_throw_mode(file)==mode);
    }
    assert(DeleteFileW(file));
    puts("PASS: one-time Smart migration preserves unrelated settings and subsequent mode choices");
}
static float test_item_width(void){return 426.0f;}
static int test_picked_mode;
static bool test_combo_legacy(const char *label,int *selected,bool (*getter)(void *,int,const char **),void *data,int count,int height){
    assert(!strcmp(label,"Throw mode###throw_mode")&&count==3&&height==-1);
    const char *name=NULL;
    for(int i=0;i<3;i++){assert(getter(data,i,&name));assert(!strcmp(name,throw_modes[i]));}
    assert(!getter(data,-1,&name)&&!getter(data,3,&name));
    *selected=test_picked_mode;return true;
}
static bool test_combo_array(const char *label,int *selected,const char *const *items,int count,int height){
    assert(!strcmp(label,"Throw mode###throw_mode")&&count==3&&height==-1);
    for(int i=0;i<3;i++)assert(!strcmp(items[i],throw_modes[i]));
    *selected=test_picked_mode;return true;
}
static void test_throw_dropdown(void){
    gt_calc_item_width=test_item_width;
    assert(gt_binding_control_width()==426.0f);
    gt_calc_item_width=NULL;assert(gt_binding_control_width()==250.0f);
    wchar_t dir[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,dir)&&GetTempFileNameW(dir,L"gtd",0,config));
    throw_combo_legacy=test_combo_legacy;throw_combo_array=NULL;
    enabled=true;throw_mode=THROW_MODE_SMART;
    test_picked_mode=THROW_MODE_STATIONARY;draw_throw_mode();
    assert(throw_mode==THROW_MODE_STATIONARY&&load_throw_mode(config)==THROW_MODE_STATIONARY);
    throw_combo_array=test_combo_array;test_picked_mode=THROW_MODE_MOVING;draw_throw_mode();
    assert(throw_mode==THROW_MODE_MOVING&&load_throw_mode(config)==THROW_MODE_MOVING);
    enabled=false;test_picked_mode=THROW_MODE_SMART;draw_throw_mode();
    assert(throw_mode==THROW_MODE_MOVING&&load_throw_mode(config)==THROW_MODE_MOVING);
    assert(DeleteFileW(config));config[0]=0;
    throw_combo_legacy=NULL;throw_combo_array=NULL;
    enabled=true;throw_mode=THROW_MODE_SMART;
    puts("PASS: throw dropdown choices, both native UI signatures, persistence and disabled gating");
}
static void test_throw_settings(void) {
    assert(enabled && throw_mode==THROW_MODE_SMART && !wait_for_detonation && throw_hotkey.key=='F' && throw_hotkey.modifiers==GT_ALT);
    for(int mode=0;mode<3;mode++) {
        throw_mode=mode;
        for(int master=0;master<2;master++) {
            enabled=master!=0;
            assert(moving_geometry_enabled(THROW_REGULAR)==(master&&mode!=THROW_MODE_STATIONARY));
            assert(moving_geometry_enabled(THROW_ANGLED)==(master&&mode!=THROW_MODE_STATIONARY));
            assert(smart_geometry(THROW_REGULAR)==(mode==THROW_MODE_SMART));
            assert(smart_geometry(THROW_ANGLED)==(mode==THROW_MODE_SMART));
            assert(!moving_geometry_enabled(THROW_INVALID) && !smart_geometry(THROW_INVALID));
        }
    }
    enabled=true;throw_mode=THROW_MODE_MOVING;
    GT_Hotkey h={.key='F',.modifiers=GT_ALT,.default_key='F',.default_modifiers=GT_ALT};
    for(int mods=0;mods<8;mods++){
        h.modifiers=mods;h.was_down=false;
        assert(gt_hotkey_edge(&h,true,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,true,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,false,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,true,mods^GT_CTRL,false,true,false));
        assert(!gt_hotkey_edge(&h,true,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,false,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,true,mods,false,true,true));
        assert(!gt_hotkey_edge(&h,true,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,false,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,true,mods,false,false,false));
        assert(!gt_hotkey_edge(&h,true,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,false,mods,false,true,false));
        assert(!gt_hotkey_edge(&h,true,mods,true,true,false));
    }
    h.modifiers=GT_DISABLED;h.was_down=false;
    assert(!gt_hotkey_edge(&h,true,0,false,true,false));
    h.key=VK_MENU;h.modifiers=99;gt_hotkey_validate(&h);
    assert(h.key=='F' && h.modifiers==GT_ALT);
    assert(gt_valid_key('F') && !gt_valid_key(VK_MENU) && !gt_valid_key(VK_CONTROL));
    wchar_t dir[MAX_PATH],file[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,dir) && GetTempFileNameW(dir,L"gtk",0,file));
    gt_hotkey_init(&h,file,L"Hotkeys",L"Key",L"Modifiers");
    assert(h.key=='F' && h.modifiers==GT_ALT && h.was_down);
    h.key='K';h.modifiers=GT_CTRL|GT_SHIFT;gt_hotkey_changed(NULL,&h);
    GT_Hotkey loaded={.default_key='F',.default_modifiers=GT_ALT};
    gt_hotkey_init(&loaded,file,L"Hotkeys",L"Key",L"Modifiers");
    assert(loaded.key=='K' && loaded.modifiers==(GT_CTRL|GT_SHIFT));
    gt_hotkey_reset(&loaded);
    gt_hotkey_init(&h,file,L"Hotkeys",L"Key",L"Modifiers");
    assert(h.key=='F' && h.modifiers==GT_ALT);
    h.capturing=true;
    assert(!gt_capture_key(&h,VK_CONTROL,GT_CTRL,false)&&h.capturing);
    assert(!gt_capture_key(&h,'Z',0,true)&&h.capturing);
    assert(gt_capture_key(&h,'K',GT_CTRL|GT_SHIFT,false)&&!h.capturing);
    assert(h.key=='K'&&h.modifiers==(GT_CTRL|GT_SHIFT)&&h.was_down);
    h.capturing=true;
    assert(gt_capture_key(&h,VK_ESCAPE,0,false)&&!h.capturing&&h.key=='K');
    h.capturing=true;
    assert(gt_capture_key(&h,VK_DELETE,0,false)&&h.key==VK_DELETE&&h.modifiers==0);
    h.capturing=true;assert(gt_capture_key(&h,VK_BACK,0,false)&&h.key==VK_BACK&&h.modifiers==0);
    gt_hotkey_init(&loaded,file,L"Hotkeys",L"Key",L"Modifiers");
    assert(loaded.key==VK_BACK&&loaded.modifiers==0);
    gt_hotkey_clear(&h);assert(!h.capturing&&h.modifiers==GT_DISABLED);
    gt_hotkey_init(&loaded,file,L"Hotkeys",L"Key",L"Modifiers");
    assert(loaded.key==VK_BACK&&loaded.modifiers==GT_DISABLED);
    h.capturing=true;h.frame_serial=3;h.draw_serial=1;
    gt_capture_check(&h,true,true,false);assert(!h.capturing);
    h.capturing=true;h.draw_serial=3;
    gt_capture_check(&h,true,true,true);assert(!h.capturing);
    h.capturing=true;gt_capture_check(&h,false,true,false);assert(!h.capturing);
    h.capturing=true;gt_capture_check(&h,true,false,false);assert(!h.capturing);
    h.capturing=true;gt_hotkey_reset(&h);
    assert(!h.capturing&&h.key=='F'&&h.modifiers==GT_ALT);
    assert(DeleteFileW(file));
    puts("PASS: unified Smart default and mode preferences, master switch, all modifier combinations, disabled bindings, key validation, persistence and focus/menu guards");
}
/* Exercise master gating and both subordinate policies through the real callbacks. */
static void test_detonation_wait(void) {
    uintptr_t h=(uintptr_t)calloc(1,0x1600),a=(uintptr_t)calloc(1,0x200);
    uintptr_t server=(uintptr_t)calloc(1,0x400),item=(uintptr_t)calloc(1,0x60);
    uintptr_t actions[]={a};
    assert(h && a && server && item);
    server_slot=&server;P(server,0x2e8+8)=h;P(server,0x2e8+16)=a;
    init_entity_types(h,a);
    U(h,0x10)=1;U(a,0x10)=2;U(a,0x16c)=1;
    U(a,0x13c)=ACTION_THROW;U(a,0x170)=2;
    U(h,0x180)=20;U(h,0x1538)=1;P(h,0x1530)=(uintptr_t)actions;
    P(h,0x12c0+8)=item;P(h,0x1398)=item;
    U(item,0x3c)=2;
    const uint32_t first=30;
    for(unsigned master=0;master<2;master++)for(unsigned angled=0;angled<2;angled++)
    for(unsigned move=0;move<2;move++)for(unsigned wait=0;wait<2;wait++){
        enabled=master!=0;throw_mode=move?THROW_MODE_MOVING:THROW_MODE_STATIONARY;
        wait_for_detonation=wait!=0;
        U(a,0x188)=0;U(h,0x15c)=0;U(h,0x180)=20;
        U(h,0x1218)=U(h,0x121c)=first;U(h,0x1fc)=0;
        V(h,0x6c)=V(a,0x178)=(Vec3){10,0,10};
        V(a,0x144)=angled?(Vec3){10,1,11}:(Vec3){10,1,10};
        V(a,0x150)=(Vec3){20,0,10};
        DK2ML_Regs collision={.rcx=h,.rdx=a},start={.rcx=a},walk={.rcx=h};
        DK2ML_Regs cmd={.rcx=h,.rdx=command(h,first+2)},release={.rcx=item},finish={.rcx=a};
        collision_pre(&collision,NULL);U(h,0x1fc)=STAND;
        grenade_action_pre(&start,NULL);collision_post(&collision,NULL);
        if(!master || (!move && wait)){
            assert(!start.scratch[0]); // Entirely vanilla, including fuse waiting.
            U(a,0x188)=1;U(h,0x1218)=first+5;
            action_post(&start,NULL);assert(!find_throw(h));
            U(h,0x121c)=first+5;
            assert(finish_pre(&finish,NULL)==DK2ML_CALL_ORIGINAL);
            assert(wait_for_detonation==(wait!=0)); // Remember subordinate preference.
            continue;
        }
        assert(start.scratch[0]==h);
        assert(((start.scratch[3]&START_NO_MOVEMENT)==0)==(move!=0));
        assert(((start.scratch[3]&START_WAIT)!=0)==(wait!=0));
        U(a,0x188)=1;U(h,0x1218)=first+5;
        U(command(h,first),0)=17;U(command(h,first+1),0)=0;
        U(command(h,first+2),0)=2;U(command(h,first+3),0)=0;U(command(h,first+4),0)=17;
        U(command(h,first+2),4)=0;U(command(h,first+2),0x58)=1;
        action_post(&start,NULL);
        Throw *tracked=find_throw(h);assert(tracked && tracked->movement_allowed==(move!=0));
        assert(tracked->wait_for_detonation==(wait!=0));
        // Toggling settings during an action must not change its policy.
        enabled=!enabled;wait_for_detonation=!wait_for_detonation;
        movement_pre(&walk,NULL);
        assert(((U(h,0x1fc)&STAND)==0)==(move!=0));
        movement_post(&walk,NULL);
        U(h,0x121c)=first+2;V(cmd.rdx,0x10)=V(a,0x144);
        V(h,0x6c)=(Vec3){11,0,10};
        throw_command_pre(&cmd,NULL);
        assert(V(cmd.rdx,0x10).x==(move?11:10));
        assert(finish_pre(&finish,NULL)==DK2ML_CALL_ORIGINAL); // Not released.
        V(item,0x40)=V(cmd.rdx,0x10);V(item,0x50)=V(a,0x150);
        release_for_item(&release,item,false);
        assert(tracked->released);
        assert(finish_pre(&finish,NULL)==DK2ML_SKIP_ORIGINAL && finish.rax==0);
        U(h,0x121c)=first+5;
        int result=finish_pre(&finish,NULL);
        assert(result==(wait?DK2ML_CALL_ORIGINAL:DK2ML_SKIP_ORIGINAL));
        if(!wait)assert(finish.rax==1);
        assert(!find_throw(h));
    }
    // Stationary no-wait also works with no path and must not invent movement.
    enabled=true;throw_mode=THROW_MODE_STATIONARY;wait_for_detonation=false;U(a,0x188)=0;
    U(h,0x180)=U(h,0x15c);U(h,0x1218)=U(h,0x121c)=first;
    DK2ML_Regs start={.rcx=a},finish={.rcx=a};
    grenade_action_pre(&start,NULL);assert(start.scratch[0]==h && (start.scratch[3]&START_NO_MOVEMENT));
    U(a,0x188)=1;U(h,0x1218)=first+5;action_post(&start,NULL);
    Throw *tracked=find_throw(h);assert(tracked);tracked->released=true;
    U(h,0x121c)=first+5;
    assert(finish_pre(&finish,NULL)==DK2ML_SKIP_ORIGINAL && finish.rax==1);
    memset(throws,0,sizeof throws);server_slot=NULL;
    enabled=true;throw_mode=THROW_MODE_MOVING;wait_for_detonation=false;
    free((void*)h);free((void*)a);free((void*)server);free((void*)item);
    puts("PASS: master OFF restores native throws and waiting; master ON regular/angled moving/stationary and wait combinations; latched policy, release and queue guards");
}

static bool test_smart_sample(void *ctx,float after,float *budget,SmartVec *p) {
    (void)ctx;(void)after;*p=(SmartVec){*budget,0,0};return true;
}
static bool test_smart_trial(void *ctx,SmartVec p) {
    float *limits=ctx;
    return p.x<limits[0] || p.x>=limits[1];
}
static void test_smart_policy(void) {
    float limits[]={.12f,.18f};
    SmartCap c=smart_cap((SmartVec){0},.25f,test_smart_sample,NULL,test_smart_trial,limits);
    assert(c.reason==SMART_CAP_OBSTRUCTION && c.distance<.12f && c.distance>.11f);
    limits[0]=0;limits[1]=1;
    c=smart_cap((SmartVec){0},.1f,test_smart_sample,NULL,test_smart_trial,limits);
    assert(c.reason==SMART_CAP_BASELINE && c.distance==0);
    limits[0]=1;limits[1]=2;
    c=smart_cap((SmartVec){0},.1f,test_smart_sample,NULL,test_smart_trial,limits);
    assert(c.reason==SMART_CAP_CLEAR && c.distance==.1f);
    c=smart_cap((SmartVec){0},2,test_smart_sample,NULL,test_smart_trial,limits);
    assert(c.reason==SMART_CAP_LIMIT && c.distance<=.81f);
    Throw t={.smart=true,.initial_position={10,0,10}};
    Vec3 o=smart_windup_origin(&t,(Vec3){10.2f,1,10.3f},(Vec3){11,0,11});
    assert(fabsf(o.x-11.2f)<.00001f&&fabsf(o.z-11.3f)<.00001f);
}
int main(void) {
    test_client_transition();
    test_fire_pose();
    test_smart_policy();
    test_throw_mode_migration();
    test_throw_dropdown();
    test_throw_settings();
    test_angled_throws();
    test_detonation_wait();
    uintptr_t h=(uintptr_t)calloc(1,0x1600),a=(uintptr_t)calloc(1,0x200);
    uintptr_t server=(uintptr_t)calloc(1,0x400), item=(uintptr_t)calloc(1,0x60);
    assert(h && a && server && item);
    uintptr_t actions[3]={a,0,0};
    server_slot=&server;P(server,0x2e8+8)=h;P(server,0x2e8+16)=a;
    init_entity_types(h,a);
    U(h,0x10)=1;U(a,0x10)=2;U(a,0x16c)=1;
    U(a,0x13c)=ACTION_THROW;U(a,0x170)=2;
    U(h,0x180)=20;U(h,0x1538)=1;P(h,0x1530)=(uintptr_t)actions;
    V(a,0x144)=(Vec3){1,1,0};V(a,0x150)=(Vec3){5,0,0};
    const uint32_t first=30;
    U(h,0x1218)=U(h,0x121c)=first;
    P(h,0x12c0+8)=item;P(h,0x1398)=item;
    U(item,0x3c)=2;
    DK2ML_Regs action_regs={0},move_regs={0},cmd_regs={0},release_regs={0},finish_regs={0};
    action_regs.rcx=a;move_regs.rcx=h;cmd_regs.rcx=h;release_regs.rcx=item;finish_regs.rcx=a;
    uintptr_t target=(uintptr_t)calloc(1,0x100), vtable=(uintptr_t)calloc(1,0x20);
    assert(target && vtable);
    P(server,0x2e8+24)=target;P(target,0)=vtable;grenade_target_type=123;
    U(a,0x140)=3;P(vtable,8)=456;assert(throw_exclusion(h,a));
    P(vtable,8)=123;assert(!throw_exclusion(h,a));U(a,0x140)=0;
    U(a,0x174)=1;assert(throw_exclusion(h,a));
    V(h,0x6c)=(Vec3){1.5f,0,0};
    U(a,0x174)=0;
    assert(!throw_exclusion(h,a));
    V(h,0x6c)=(Vec3){0};
    V(a,0x144)=(Vec3){0,1,1};
    throw_mode=THROW_MODE_STATIONARY;
    action_pre(&action_regs,NULL);assert(action_regs.scratch[0]==h && (action_regs.scratch[3]&START_NO_MOVEMENT)); // No walking; skip wait.
    throw_mode=THROW_MODE_MOVING;
    action_pre(&action_regs,NULL);assert(action_regs.scratch[0]==h && !(action_regs.scratch[3]&START_NO_MOVEMENT) && (action_regs.scratch[3]&START_ANGLED));
    assert(throw_geometry(V(a,0x178),V(a,0x144),V(a,0x150))==THROW_ANGLED);
    assert(!throw_exclusion(h,a));
    assert(geometry_exclusion(V(a,0x178),V(a,0x144),V(a,0x150)));
    V(a,0x144)=(Vec3){0,1,0};assert(!throw_exclusion(h,a));
    V(a,0x144)=(Vec3){1,1,0};assert(!throw_exclusion(h,a));
    U(h,0x1fc)=STAND;action_pre(&action_regs,NULL);assert(action_regs.scratch[0]==h && (action_regs.scratch[3]&START_STATIONARY) && !(action_regs.scratch[3]&START_NO_MOVEMENT));
    // Modern collision dispatches ActionGrenade after setting the stop bit.
    DK2ML_Regs collision={.rcx=h,.rdx=a};
    grenade_action_pre(&action_regs,NULL);assert(action_regs.scratch[0]==h && (action_regs.scratch[3]&START_STATIONARY) && !(action_regs.scratch[3]&START_NO_MOVEMENT));
    U(h,0x1fc)=0;collision_pre(&collision,NULL);
    U(h,0x1fc)=STAND;grenade_action_pre(&action_regs,NULL);
    assert(action_regs.scratch[0]==h && action_regs.scratch[2]==first);
    collision_post(&collision,NULL);
    grenade_action_pre(&action_regs,NULL);assert(action_regs.scratch[0]==h && (action_regs.scratch[3]&START_STATIONARY) && !(action_regs.scratch[3]&START_NO_MOVEMENT));
    U(h,0x1fc)=SPRINT;U(h,0x204)=70;
    collision_pre(&collision,NULL);
    U(h,0x1fc)=STAND;U(h,0x204)=0;
    grenade_action_pre(&action_regs,NULL);
    collision_post(&collision,NULL);
    U(h,0x1218)=first+5;U(a,0x188)=1;U(h,0x1fc)=STAND;
    U(command(h,first),0)=17;U(command(h,first+2),0)=2;
    U(command(h,first+2),0x58)=1;U(command(h,first+4),0)=17;
    action_post(&action_regs,NULL);assert(find_throw(h));
    movement_pre(&move_regs,NULL);assert(!(U(h,0x1fc)&STAND));
    movement_post(&move_regs,NULL);assert(U(h,0x1fc)&STAND);
    snapshot_pre(&move_regs,NULL);assert(!(U(h,0x1fc)&STAND));
    movement_post(&move_regs,NULL);assert(U(h,0x1fc)&STAND);
    U(a,0x174)=1;
    snapshot_pre(&move_regs,NULL);assert(U(h,0x1fc)&STAND);
    U(a,0x174)=0;
    ++U(h,0x1218);movement_pre(&move_regs,NULL);assert(U(h,0x1fc)&STAND);--U(h,0x1218);
    U(h,0x121c)=first+2;cmd_regs.rdx=command(h,first+2);
    uintptr_t client=(uintptr_t)calloc(1,0x1100),manager=(uintptr_t)calloc(1,0x6c58);
    uintptr_t walk=(uintptr_t)calloc(1,0x80),throw_clip=(uintptr_t)calloc(1,0x80);
    assert(client && manager && walk && throw_clip);
    uintptr_t clips[]={walk,throw_clip};
    U(client,0x10)=1;P(client,0x178)=manager;
    P(manager,0x6c48)=(uintptr_t)clips;U(manager,0x6c50)=2;
    P(walk,0)=(uintptr_t)"walk_weaponless";P(walk,0x18)=1;
    P(throw_clip,0)=(uintptr_t)"grenade_throw_top_right";
    DK2ML_Regs client_regs={0},blend_regs={0};
    client_regs.rcx=client;blend_regs.rcx=manager;
    strcpy((char *)(client+0x100c),"walk_b");
    client_update_pre(&client_regs,NULL);
    blend_pre(&blend_regs,NULL);assert(clips[0]==walk);
    strcpy((char *)(client+0x100c),"walk_low");
    blend_pre(&blend_regs,NULL);assert(clips[0]==throw_clip && clips[1]==walk);
    blend_post(&blend_regs,NULL);assert(clips[0]==walk && clips[1]==throw_clip);
    inline_clip_names=true;clip_mask_offset=0x40;clip_additive_offset=0x78;
    memset((void *)walk,0,0x80);memset((void *)throw_clip,0,0x80);
    strcpy((char *)walk,"walk_weaponless");P(walk,0x40)=1;
    strcpy((char *)throw_clip,"grenade_throw_top_right");
    blend_pre(&blend_regs,NULL);assert(clips[0]==throw_clip && clips[1]==walk);
    blend_post(&blend_regs,NULL);assert(clips[0]==walk && clips[1]==throw_clip);
    /* Exact native 114-B crouch gait and masked locomotion clip,
       observed together with the unmasked grenade clip. */
    strcpy((char *)(client+0x100c),"walk_crouch");
    blend_pre(&blend_regs,NULL);assert(clips[0]==walk); // Mismatched standing clip.
    strcpy((char *)walk,"crouch_walk_weaponless");
    blend_pre(&blend_regs,NULL);assert(clips[0]==throw_clip && clips[1]==walk);
    blend_post(&blend_regs,NULL);assert(clips[0]==walk && clips[1]==throw_clip);
    P(walk,0x40)=0;
    blend_pre(&blend_regs,NULL);assert(clips[0]==walk); // No lower-body mask.
    P(walk,0x40)=1;
    *(uint8_t *)(throw_clip+0x78)=1;
    blend_pre(&blend_regs,NULL);assert(clips[0]==walk);
    *(uint8_t *)(throw_clip+0x78)=0;
    client_update_post(&client_regs,NULL);
    blend_pre(&blend_regs,NULL);assert(clips[0]==walk);
    free((void *)client);free((void *)manager);free((void *)walk);free((void *)throw_clip);
    V(cmd_regs.rdx,0x10)=V(a,0x144);V(cmd_regs.rdx,0x1c)=V(a,0x150);
    V(h,0x6c)=(Vec3){2,0.5f,0.25f};
    throw_command_pre(&cmd_regs,NULL);
    Vec3 origin=V(cmd_regs.rdx,0x10);
    assert(origin.x==2 && origin.y==1.5f && origin.z==0.25f && V(cmd_regs.rdx,0x1c).x==5);
    V(h,0x6c)=(Vec3){3,0.75f,0.5f};V(item,0x40)=origin;V(item,0x50)=V(cmd_regs.rdx,0x1c);
    release_pre(&release_regs,NULL);release_pre(&release_regs,NULL);
    assert(V(item,0x40).x==3 && V(item,0x40).y==1.75f &&
           V(item,0x40).z==0.5f && V(item,0x50).x==5);
    assert(grenade_action_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==0);
    ++U(h,0x1218);
    assert(grenade_action_pre(&finish_regs,NULL)==DK2ML_CALL_ORIGINAL);
    --U(h,0x1218);
    Throw tracked=*find_throw(h);
    U(h,0x121c)=U(h,0x1218);
    assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL);
    assert(U(a,0x13c)==ACTION_SPRINT && (U(h,0x1fc)&SPRINT) &&
           !(U(h,0x1fc)&STAND) && U(h,0x204)==70 && finish_regs.rax==0);
    U(a,0x13c)=ACTION_THROW;U(a,0x188)=1;
    tracked.released=false;tracked.resume_running=false;
    throws[0]=tracked;
    assert(finish_pre(&finish_regs,NULL)==DK2ML_CALL_ORIGINAL);
    throws[0]=tracked;
    --U(item,0x3c);
    assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL &&
           finish_regs.rax==1 && U(a,0x13c)==ACTION_THROW);
    /* Queue movement after a stationary throw has already started. */
    U(a,0x188)=0; U(h,0x1fc)=0; U(h,0x204)=0;
    U(h,0x180)=U(h,0x15c); U(h,0x121c)=U(h,0x1218)=first;
    /* The collision sees no STAND bit even though there is no route. */
    collision_pre(&collision,NULL);
    assert(entering_from_movement==a);
    U(h,0x1fc)=STAND;
    grenade_action_pre(&action_regs,NULL);
    assert(action_regs.scratch[0]==h && (action_regs.scratch[3]&START_STATIONARY));
    collision_post(&collision,NULL);
    U(a,0x188)=1; U(h,0x1218)=first+5;
    action_post(&action_regs,NULL);
    Throw *stationary=find_throw(h);
    assert(stationary && stationary->stationary_start);
    /* Observed in game: G can arrive while command 1 is still active. */
    U(h,0x121c)=first+1;
    movement_pre(&move_regs,NULL);
    assert((U(h,0x1fc)&STAND) && !stationary->late_walk_started);
    U(h,0x180)=20;
    uintptr_t run=(uintptr_t)calloc(1,0x200), second=(uintptr_t)calloc(1,0x200);
    assert(run && second);
    P(run,0)=P(second,0)=(uintptr_t)server_action_table;
    actions[1]=run; U(h,0x1538)=2;
    U(run,0x16c)=1;
    U(run,0x184)=U(h,0x15c);
    assert(!can_walk_during_throw(stationary));
    U(run,0x13c)=ACTION_SPRINT; U(run,0x174)=1;
    assert(!can_walk_during_throw(stationary));
    U(run,0x174)=0; U(run,0x170)=2;
    assert(!can_walk_during_throw(stationary));
    U(run,0x170)=0;
    actions[2]=second; U(h,0x1538)=3;
    U(second,0x184)=U(h,0x15c)+1;
    assert(!can_walk_during_throw(stationary));
    U(h,0x1538)=2;
    snapshot_pre(&move_regs,NULL);
    assert(!(U(h,0x1fc)&STAND) && !stationary->late_walk_started);
    movement_post(&move_regs,NULL);
    assert(U(h,0x1fc)&STAND);
    V(h,0x6c)=(Vec3){4,0.5f,1};
    movement_pre(&move_regs,NULL);
    assert(!(U(h,0x1fc)&STAND) && stationary->late_walk_started);
    /* The GUI path retypes an existing waypoint before server creation. */
    uintptr_t game_client=(uintptr_t)calloc(1,0x400), wheel=(uintptr_t)calloc(1,0x400);
    uintptr_t active_client=(uintptr_t)calloc(1,0x280), path_client=(uintptr_t)calloc(1,0x280);
    uintptr_t gui[2]={0,wheel}, waypoint_table[2]={0,456};
    struct {uintptr_t owner; float cursor[2]; uint32_t action, item;} params={wheel,{0},ACTION_SPRINT,0};
    assert(game_client && wheel && active_client && path_client);
    run_client_slot=&game_client; run_potential_slot=&path_client; run_waypoint_type=456;
    P(game_client,0x2e8+16)=active_client; P(game_client,0x2e8+24)=path_client;
    P(active_client,0)=(uintptr_t)waypoint_table; P(path_client,0)=(uintptr_t)waypoint_table;
    U(active_client,0x220)=U(path_client,0x220)=1;
    U(active_client,0x1f0)=ACTION_THROW;
    DK2ML_Regs click={.rcx=(uintptr_t)gui,.rdx=81,.r8=(uintptr_t)&params};
    U(wheel,856)=3; U(path_client,0x238)=1;
    assert(defer_body_run_pre(&click,NULL)==DK2ML_CALL_ORIGINAL && !stationary->deferred_run);
    U(wheel,856)=2; test_local_session=false;
    assert(defer_body_run_pre(&click,NULL)==DK2ML_CALL_ORIGINAL);
    test_local_session=true; params.action=1;
    assert(defer_body_run_pre(&click,NULL)==DK2ML_CALL_ORIGINAL);
    params.action=ACTION_SPRINT;
    U(active_client,0x228)=4;
    actions[2]=second; U(h,0x1538)=3;
    assert(!can_walk_during_throw(stationary));
    ++U(h,0x1218);
    assert(defer_body_run_pre(&click,NULL)==DK2ML_SKIP_ORIGINAL && click.rax==1 && stationary->deferred_run);
    --U(h,0x1218); actions[2]=0; U(h,0x1538)=2;
    assert(U(active_client,0x1f0)==ACTION_THROW && find_throw(h)==stationary && U(h,0x121c)==first+1);
    free((void *)game_client); free((void *)wheel); free((void *)active_client); free((void *)path_client);
    movement_post(&move_regs,NULL);
    assert(finish_pre(&finish_regs,NULL)==DK2ML_CALL_ORIGINAL);
    U(h,0x121c)=first+2;
    V(cmd_regs.rdx,0x10)=(Vec3){4,1.5f,1};
    V(h,0x6c)=(Vec3){4.5f,0.625f,0.75f};
    throw_command_pre(&cmd_regs,NULL);
    Vec3 stationary_origin=V(cmd_regs.rdx,0x10), release_target=V(item,0x50);
    assert(stationary_origin.x==4.5f && stationary_origin.y==1.625f && stationary_origin.z==0.75f);
    V(item,0x40)=stationary_origin;
    V(h,0x6c)=(Vec3){5,0.75f,0.5f};
    release_for_item(&release_regs,item,false);
    release_for_item(&release_regs,item,false);
    assert(stationary->released && !stationary->windup_seen);
    Vec3 late_origin=V(item,0x40);
    assert(late_origin.x==stationary_origin.x+0.5f && late_origin.y==stationary_origin.y+0.125f &&
           late_origin.z==stationary_origin.z-0.25f);
    assert(memcmp(&release_target,(const void *)(item+0x50),sizeof(Vec3))==0);
    U(h,0x180)=U(h,0x15c);
    assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==0);
    assert(!stationary->deferred_run);
    U(h,0x180)=20;
    stationary->deferred_run=true;
    assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==0);
    U(h,0x121c)=first+5;
    /* This Run was consumed by the GUI, so there is no duplicate to insert. */
    actions[1]=0; U(h,0x1538)=1;
    assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==0);
    assert(U(a,0x13c)==ACTION_SPRINT && (U(h,0x1fc)&SPRINT) && U(h,0x204)==70);
    U(a,0x13c)=ACTION_THROW; U(h,0x1fc)=STAND; U(h,0x204)=0;
    actions[1]=actions[2]=0; U(h,0x1538)=1;
    free((void *)run); free((void *)second);

    /* Plan a Run on the path before a stationary throw starts. The path
       action remains native, and the active throw owns the walk until done. */
    uintptr_t planned_run=(uintptr_t)calloc(1,0x200);
    assert(planned_run);
    P(planned_run,0)=(uintptr_t)server_action_table;
    actions[1]=planned_run; U(h,0x1538)=2;
    U(planned_run,0x13c)=ACTION_SPRINT; U(planned_run,0x16c)=1;
    U(planned_run,0x184)=U(h,0x15c)+1;
    U(h,0x180)=20; U(h,0x1fc)=STAND;
    U(a,0x188)=0; U(h,0x121c)=U(h,0x1218)=first;
    U(planned_run,0x174)=1;
    grenade_action_pre(&action_regs,NULL);
    assert(action_regs.scratch[0]==h && (action_regs.scratch[3]&START_STATIONARY) &&
           !(action_regs.scratch[3]&START_NO_MOVEMENT));
    U(a,0x188)=1; U(h,0x1218)=first+5;
    action_post(&action_regs,NULL);
    Throw *planned=find_throw(h);
    assert(planned && planned->stationary_start && planned->movement_allowed);
    movement_pre(&move_regs,NULL);
    assert((U(h,0x1fc)&STAND) && !planned->late_walk_started);
    U(planned_run,0x174)=0;
    movement_pre(&move_regs,NULL);
    assert(!(U(h,0x1fc)&STAND) && planned->late_walk_started);
    movement_post(&move_regs,NULL);
    planned->released=true; U(h,0x121c)=first+5;
    assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==1);
    assert(!(U(h,0x1fc)&SPRINT) && actions[1]==planned_run &&
           U(planned_run,0x13c)==ACTION_SPRINT && U(planned_run,0x170)==0);
    actions[1]=0; U(h,0x1538)=1;
    free((void *)planned_run);

    /* The first plain Crouch Toggle receives the same deferred native
       handoff as Run. Exercise both crouch and uncrouch and preserve
       the current stance until the queued native action can run. */
    uintptr_t toggle=(uintptr_t)calloc(1,0x200), other=(uintptr_t)calloc(1,0x200);
    P(toggle,0)=P(other,0)=(uintptr_t)server_action_table;
    assert(toggle && other);
    const uint32_t fixture_crouch_action=42; // Symbolic fixture, not a game RVA/enum assumption.
    for(unsigned crouched=0;crouched<2;crouched++) {
        crouch_toggle_action=fixture_crouch_action;
        actions[1]=toggle; actions[2]=0; U(h,0x1538)=2;
        U(toggle,0x13c)=crouch_toggle_action; U(toggle,0x16c)=1;
        U(toggle,0x174)=U(toggle,0x170)=0;
        U(h,0x15c)=2; U(h,0x180)=20; U(toggle,0x184)=3;
        U(h,0x1fc)=STAND|(crouched?CROUCH:0);
        U(a,0x188)=0; U(h,0x121c)=U(h,0x1218)=first;
        grenade_action_pre(&action_regs,NULL);
        U(a,0x188)=1; U(h,0x1218)=first+5;
        action_post(&action_regs,NULL);
        Throw *stance=find_throw(h);
        assert(stance && stance->movement_allowed && stance->stationary_start);
        assert(can_walk_during_throw(stance));
        crouch_toggle_action=0; // Unresolved native enum fails closed.
        assert(!can_walk_during_throw(stance));
        crouch_toggle_action=fixture_crouch_action;
        U(toggle,0x174)=1; assert(!can_walk_during_throw(stance));
        U(toggle,0x174)=0; U(toggle,0x170)=2;
        assert(!can_walk_during_throw(stance));
        U(toggle,0x170)=0; U(toggle,0x16c)=9;
        assert(!can_walk_during_throw(stance));
        U(toggle,0x16c)=1;
        actions[2]=other; U(h,0x1538)=3; U(other,0x184)=3;
        assert(!can_walk_during_throw(stance)); // Second action still protected.
        U(other,0x13c)=fixture_crouch_action; U(other,0x16c)=1;
        assert(!can_walk_during_throw(stance)); // No second gait exception.
        U(other,0x184)=10; assert(can_walk_during_throw(stance));
        actions[2]=0; U(h,0x1538)=2;
        movement_pre(&move_regs,NULL);
        assert(U(h,0x1fc)==(crouched?CROUCH:0));
        movement_post(&move_regs,NULL);
        assert(U(h,0x1fc)==(STAND|(crouched?CROUCH:0)));
        U(h,0x15c)=5; // Passed the stance waypoint while throwing.
        stance->released=true; stance->deferred_run=true;
        U(h,0x121c)=first+5;
        assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==1);
        assert(U(a,0x13c)==ACTION_THROW && actions[1]==toggle &&
               U(toggle,0x13c)==fixture_crouch_action && U(toggle,0x170)==0 &&
               U(toggle,0x184)==3 && U(h,0x1fc)==(STAND|(crouched?CROUCH:0)));
        assert(!find_throw(h));
    }
    crouch_toggle_action=0;
    actions[1]=actions[2]=0; U(h,0x1538)=1;
    free((void *)toggle); free((void *)other);
    puts("PASS: native deferred crouch/uncrouch, unresolved enum fallback, gated/foreign/second-action guards, stance preserved and no conflicting sprint");

    /* Backlog #20: throw from rest with a preplanned ordinary walking
       route (no Run waypoint). Also cover an exhausted route, a later
       route, unified geometry settings and native detonation waiting. */
    for(unsigned angled=0;angled<2;angled++)
    for(unsigned allow=0;allow<2;allow++)
    for(unsigned wait=0;wait<2;wait++)
    for(unsigned route=0;route<2;route++) {
        throw_mode=allow?THROW_MODE_MOVING:THROW_MODE_STATIONARY;
        wait_for_detonation=wait!=0;
        U(a,0x188)=0; U(h,0x1fc)=STAND;
        U(h,0x15c)=0; U(h,0x180)=route?20:0;
        U(h,0x1218)=U(h,0x121c)=first;
        V(h,0x6c)=V(a,0x178)=(Vec3){10,0,10};
        V(a,0x144)=angled?(Vec3){10,1,11}:(Vec3){10,1,10};
        V(a,0x150)=(Vec3){20,0,10};
        collision_pre(&collision,NULL);
        grenade_action_pre(&action_regs,NULL);
        collision_post(&collision,NULL);
        U(a,0x188)=1; U(h,0x1218)=first+5;
        action_post(&action_regs,NULL);
        Throw *ordinary=find_throw(h);
        if(!allow && wait) {
            assert(!ordinary);
            continue;
        }
        assert(ordinary && ordinary->stationary_start &&
               ordinary->movement_allowed==(allow!=0));
        movement_pre(&move_regs,NULL);
        assert(((U(h,0x1fc)&STAND)==0)==(allow && route));
        movement_post(&move_regs,NULL);
        U(h,0x180)=20;
        U(h,0x121c)=first+1;
        movement_pre(&move_regs,NULL);
        assert(((U(h,0x1fc)&STAND)==0)==(allow!=0));
        movement_post(&move_regs,NULL);
        U(h,0x121c)=first+2;
        U(cmd_regs.rdx,4)=0;
        V(cmd_regs.rdx,0x10)=V(a,0x144);
        V(h,0x6c)=(Vec3){11,0,10};
        throw_command_pre(&cmd_regs,NULL);
        assert(V(cmd_regs.rdx,0x10).x==(allow?11:10));
        assert(V(cmd_regs.rdx,0x10).z==(angled?11:10));
        V(item,0x40)=V(cmd_regs.rdx,0x10);
        V(item,0x50)=V(a,0x150);
        V(h,0x6c)=(Vec3){12,0,10};
        release_for_item(&release_regs,item,false);
        assert(ordinary->released && V(item,0x40).x==(allow?12:10));
        assert(V(item,0x40).z==(angled?11:10));
        assert(V(item,0x50).x==20);
        U(h,0x121c)=first+5;
        assert(finish_pre(&finish_regs,NULL)==(wait?DK2ML_CALL_ORIGINAL:DK2ML_SKIP_ORIGINAL));
        assert(!find_throw(h));
    }
    throw_mode=THROW_MODE_MOVING;wait_for_detonation=false;

    /* Crouch is a stance, not an eligibility restriction. Verify stationary
       and already-moving crouch starts retain native gait flags through
       both movement and snapshot hooks, with and without a route. */
    for(unsigned stopped=0;stopped<2;stopped++)
    for(unsigned route=0;route<2;route++) {
        U(a,0x188)=0; U(h,0x1fc)=CROUCH|(stopped?STAND:0);
        U(h,0x15c)=0; U(h,0x180)=route?20:0;
        U(h,0x1218)=U(h,0x121c)=first;
        V(h,0x6c)=V(a,0x178)=(Vec3){10,0,10};
        V(a,0x144)=(Vec3){10,1,10}; V(a,0x150)=(Vec3){20,0,10};
        collision_pre(&collision,NULL);
        U(h,0x1fc)|=STAND;
        grenade_action_pre(&action_regs,NULL);
        collision_post(&collision,NULL);
        assert(action_regs.scratch[0]==h && !(action_regs.scratch[3]&START_NO_MOVEMENT));
        U(a,0x188)=1; U(h,0x1218)=first+5;
        action_post(&action_regs,NULL);
        Throw *crouched=find_throw(h);
        assert(crouched && crouched->movement_allowed);
        assert(crouched->stationary_start==(stopped || !route));
        snapshot_pre(&move_regs,NULL);
        assert(U(h,0x1fc)==(CROUCH|(route?0:STAND)));
        movement_post(&move_regs,NULL);
        assert(U(h,0x1fc)==(CROUCH|STAND));
        movement_pre(&move_regs,NULL);
        assert(U(h,0x1fc)==(CROUCH|(route?0:STAND)));
        movement_post(&move_regs,NULL);
        assert(U(h,0x1fc)==(CROUCH|STAND));
        crouched->released=true; U(h,0x121c)=first+5;
        assert(finish_pre(&finish_regs,NULL)==DK2ML_SKIP_ORIGINAL && finish_regs.rax==1);
        assert((U(h,0x1fc)&CROUCH) && !(U(h,0x1fc)&SPRINT));
    }
    U(h,0x1fc)=STAND;
    puts("PASS: stationary and moving crouch eligibility, no-route guard, preserved movement and snapshot stance");
    V(a,0x178)=(Vec3){0}; V(a,0x144)=(Vec3){1,1,0}; V(a,0x150)=(Vec3){5,0,0};
    puts("PASS: stationary starts with ordinary preplanned and late routes, regular/angled policy, gated Run, source translation and native wait");

    assert(miss_radius(3.0f)==0.0f && fabsf(miss_radius(10.0f)-1.2f*7.0f/17.0f)<1e-6f);
    assert(fabsf(miss_radius(20.0f)-1.2f)<1e-6f && miss_radius(25.0f)==miss_radius(20.0f));
    precise_distance=20.0f;assert(miss_radius(25.0f)==0.0f);precise_distance=3.0f;
    P(h,0)=(uintptr_t)human_table;
    U(item,0x28)=1;U(item,0x2c)=5;U(h,0x121c)=first+2;
    V(h,0x6c)=(Vec3){0};V(item,0x40)=(Vec3){0,1,0};
    V(item,0x50)=(Vec3){20,0,0};
    enabled=false;
    release_pre(&release_regs,NULL);
    Vec3 landing=V(item,0x50);
    float miss=hypotf(landing.x-20.0f,landing.z);
    assert(miss>0.0f && miss<=1.2f && landing.y==0.0f);
    release_post(&release_regs,NULL);
    assert(V(item,0x50).x==20.0f && V(item,0x50).z==0.0f);
    uint64_t stack[8]={0};
    grenade_launch_return=0x1234;
    stack[5]=item+0x40;stack[7]=item+0x50;
    DK2ML_Regs projectile={.rdx=1,.stack=stack};
    U(item,0x2c)=6;
    projectile_pre(&projectile,NULL);assert(!projectile.scratch[0]);
    stack[0]=grenade_launch_return;
    projectile_pre(&projectile,NULL);assert(projectile.scratch[0]==item);
    assert(memcmp(&landing,&V(item,0x50),sizeof landing)==0);
    release_post(&projectile,NULL);
    assert(V(item,0x50).x==20.0f && V(item,0x50).z==0.0f);
    U(item,0x2c)=5;
    U(cmd_regs.rdx,0x64)=3;
    release_pre(&release_regs,NULL);assert(!release_regs.scratch[0]);
    U(cmd_regs.rdx,0x64)=0;V(item,0x40)=(Vec3){0,1,1};
    release_pre(&release_regs,NULL);assert(!release_regs.scratch[0]);
    V(item,0x40)=(Vec3){0,1,0};max_miss=0.0f;
    release_pre(&release_regs,NULL);assert(!release_regs.scratch[0]);
    puts("PASS: removed go code, planned throw geometry, walking snapshot scope, animation blend, release, on-body and preplanned Run with native sprint handoff");
    puts("PASS: linear spread, independent standing spread, target restoration, door and corner exclusions");
}
