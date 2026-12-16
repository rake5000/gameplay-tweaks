#include "hvt_control.c"
#include <assert.h>
#include <stdlib.h>
extern uint64_t exercise_stub(void*,void(*)(void));
extern uint64_t exercise_constructor_115(void*);
extern void hvt_test_resume_constructor_115(void);
extern uint64_t exercise_hostage_drag_113(void*,void*);
extern void hvt_test_resume_113_30(void);
extern uint64_t exercise_playable_113(void*,uintptr_t);
extern uint64_t exercise_rescue_113(void*);
extern int exercise_duplicate_113(void*,void*);
extern void hvt_test_resume_playable_113(void),hvt_test_resume_eax(void),hvt_test_resume_r14d(void);
extern uint64_t exercise_closest_target_113(void*);
extern uintptr_t exercise_vip_113(void*);
extern uintptr_t exercise_handoff_113(void*,int,int,int);
extern void hvt_test_resume_vip_113(void),hvt_test_skip_vip_113(void),hvt_test_resume_handoff_113(void);
extern void hvt_test_resume_r8d_113(void),hvt_test_resume_follow_skip_113(void),hvt_test_resume_path_entry_113(void);
extern int exercise_path_entry_113(void*,void*);
extern uintptr_t exercise_wheel_113(void*,int);
extern void hvt_test_resume_wheel_113(void),hvt_test_done_wheel_113(void);
extern void hvt_test_resume(void);
extern bool native_owner_allows_selection(void*,void*);
extern int native_clear_route(void*);
extern bool native_path_has_room(void*);
extern int native_apply_surrender(void*,const int*);
extern void native_rescue_set_inactive(void*);
extern void hvt_test_resume_ecx(void),hvt_test_resume_esi(void);
static unsigned vip_events;
static void fake_vip_trigger(void){vip_events++;}
static unsigned made,stopped,activity_stops;
static uintptr_t expected_activity_brain;
static int expected_activity_priority;
static void fake_stop_activity(void *brain,bool forced){
 assert((uintptr_t)brain==expected_activity_brain&&forced);
 assert(ptr((uintptr_t)brain+0x30)==0xcccc&&ptr((uintptr_t)brain+0x38)==0xcccc&&ptr((uintptr_t)brain+0x40)==0xcccc);
 assert(integer((uintptr_t)brain+0x50)==expected_activity_priority);
 activity_stops++;
 // Model the native activity cleanup, not just the controllable flag.
 uintptr_t zero=0;memcpy((void*)((uintptr_t)brain+0x48),&zero,8);
 int priority=-1;memcpy((void*)((uintptr_t)brain+0x50),&priority,4);
}
static bool fake_sight=true,fake_in_range=true;
static bool fake_visibility(uintptr_t h,bool require_range){(void)h;return fake_sight&&(!require_range||unlimited_distance||fake_in_range);}
static void fake_stop(void*movement,bool preserve){(void)preserve;stopped++;native_clear_route((void*)ptr((uintptr_t)movement));}
static void* fake_find(const void*key){const BehaviorKey *k=key;return (void*)(uintptr_t)(k->hash==behavior_hash("BeingControlled")?0xcccc:k->hash==behavior_hash("HVT")?0x1111:0x2222);}
static void fake_make(void*h){made++;uintptr_t p=(uintptr_t)h,b=ptr(p+0x14c0);*(unsigned char*)(p+0x1520)=1;if(b){uintptr_t controlled=0xcccc;memcpy((void*)(b+0x30),&controlled,8);memcpy((void*)(b+0x38),&controlled,8);memcpy((void*)(b+0x40),&controlled,8);}}
static void setptr(uintptr_t p,uintptr_t v){memcpy((void*)p,&v,8);}
static void setint(uintptr_t p,int v){memcpy((void*)p,&v,4);}
static void setbyte(uintptr_t p,unsigned char v){*(unsigned char*)p=v;}
static void healthy(uintptr_t p){float f=100;memcpy((void*)(p+0x28),&f,4);}
static uintptr_t query_observer,blocked_observer;
static bool geometry_blocked,cone_allowed=true;
static unsigned geometry_queries;
static void fake_eye(SightEye *eye,const void *observer){
 query_observer=(uintptr_t)observer;SightVec3 pos={0};assert(rd(query_observer+0x6c,&pos,sizeof pos));
 *eye=(SightEye){.pos={pos.x,pos.z},.dir={1,0},.radius=1,.max_distance=30,.min_dot=0.5f};
}
static bool fake_could_see(const SightEye *eye,int type,const void *target,const SightVec2 *dir,float distance){
 assert(type==0&&target&&eye->max_distance==30);
 assert(distance>=0&&fabsf(dir->x*dir->x+dir->z*dir->z-1)<0.001f);
 return cone_allowed&&distance<=eye->max_distance&&(distance<eye->radius||dir->x>=eye->min_dot);
}
static bool fake_line_of_sight(const SightVec3 *origin,const SightVec3 *facing,float degrees,const void *target,unsigned mask,bool bounds){
 assert(origin->y==1.8f&&facing->x==1&&facing->y==0&&facing->z==0&&degrees==360&&target&&mask==8&&bounds);
 geometry_queries++;return !geometry_blocked&&query_observer!=blocked_observer;
}
static void setfloat(uintptr_t p,float v){memcpy((void*)p,&v,4);}
static unsigned deselections;
static void fake_change_selection(void *input,void *human){assert(input&&!human);setint((uintptr_t)input+8,0);deselections++;}
static unsigned hook_created,hook_enabled,subscribed,options;
static DK2ML_Option saved_option;
static const wchar_t* fake_dir(void){return L"";}
static bool fake_checkbox(const char *label,bool *value){assert(label&&value);return false;}
static void fake_text(const char *format,...){assert(format);}
static unsigned range_sliders;
static bool fake_slider(const char *label,int type,void *value,const void *low,const void *high,const char *format,int flags){assert(label&&type==4&&value==&control_distance&&*(const float*)low==1&&*(const float*)high==30&&format&&!flags);range_sliders++;return false;}
static DK2ML_Status fake_enum(const char *type,const char *name,int64_t *out){assert(!strcmp(type,"ImGuiDataType_")&&!strcmp(name,"ImGuiDataType_Float"));*out=4;return DK2ML_OK;}
static DK2ML_Status fake_publish(const char *name,uint32_t version,const void *table){assert(!strcmp(name,"Rake5000.Settings.ControlHVTs")&&version==1&&table==&settings_module);return DK2ML_OK;}
static void fake_log(const char*fmt,...){(void)fmt;}
static const char* hooked_names[]={"Human_Server::Update","AI::BrainNPC::Think","Human_Server::CmdFollowToggle","Human_Server::OnPlayerRequestedWaypointCreation","Human_Server::Init","Human_Server::Net_ReceiveEvent","Human_Server::CleanupForInactive","ActionWP_Client::GetDefaultAction"};
static DK2ML_PreFn hooked_callbacks[]={update_pre,npc_pre,follow_pre,player_action_pre,human_init_pre,receive_pre,inactive_pre,default_action_pre};
static void* fake_resolve(const char*name){
 if(!strcmp(name,"g_pGameClient"))return (void*)client_slot;
 if(!strcmp(name,"g_pGameServer"))return (void*)server_slot;
 if(!strcmp(name,"g_pGameInput"))return (void*)input_slot;
 if(!strcmp(name,"Human_Client::GetType"))return (void*)client_type;
 if(!strcmp(name,"Human_Server::GetType"))return (void*)server_type;
 if(!strcmp(name,"ImGui::TextColored")||!strcmp(name,"ImGui::Spacing")||!strcmp(name,"ImGui::SeparatorEx"))return NULL;if(!strcmp(name,"ImGui::Checkbox"))return (void*)fake_checkbox;if(!strcmp(name,"ImGui::SliderScalar"))return (void*)fake_slider;if(!strcmp(name,"ImGui::Text"))return (void*)fake_text;for(unsigned i=0;i<8;i++)if(!strcmp(name,hooked_names[i]))return (void*)(uintptr_t)(1234+i);if(!strcmp(name,"Trigger_VipRescued"))return (void*)fake_vip_trigger;if(!strcmp(name,"Human_Server::typeList"))return (void*)7777;if(!strcmp(name,"AI::sGoto::StopMoving"))return (void*)fake_stop;if(!strcmp(name,"AI::BehaviorManager::FindBehavior"))return (void*)fake_find;if(!strcmp(name,"GameInput::ChangeSelection"))return (void*)fake_change_selection;if(!strcmp(name,"sEye::Fill"))return (void*)fake_eye;if(!strcmp(name,"CouldHumanSeeHuman"))return (void*)fake_could_see;if(!strcmp(name,"GameCommon::HasLineOfSight"))return (void*)fake_line_of_sight;assert(0);return NULL;}
static DK2ML_Status fake_hook(void*target,DK2ML_PreFn pre,DK2ML_PostFn post,void*user){unsigned i=(unsigned)((uintptr_t)target-1234);assert(i<8&&pre==hooked_callbacks[i]&&post==(i==4?human_init_post:NULL)&&!user);hook_created++;return DK2ML_OK;}
static DK2ML_Status fake_enable(void*target){assert((uintptr_t)target>=1234&&(uintptr_t)target<1242);hook_enabled++;return DK2ML_OK;}
static DK2ML_Status fake_option(const DK2ML_Option*o){if(o->type==DK2ML_OPTION_HEADER){const char *heading=options%12==0?"NPC Control":options%12==4?"NPC Selection and Cycling":options%12==8?"NPC Control Distance":NULL;assert(heading&&!strcmp(o->label,heading));options++;return DK2ML_OK;}assert((o->type==DK2ML_OPTION_BOOL||o->type==DK2ML_OPTION_FLOAT)&&(o->onChange==changed||o->onChange==range_changed||o->onChange==list_changed));if(o->type==DK2ML_OPTION_FLOAT)assert(o->value==&control_distance&&o->min==1&&o->max==30&&o->onChange==range_changed||o->onChange==list_changed);if(o->value==&enabled)saved_option=*o;options++;return DK2ML_OK;}
static DK2ML_Status fake_subscribe(DK2ML_EventType type,DK2ML_EventFn fn,void*user){assert(type==DK2ML_EVENT_FRAME&&fn==frame&&!user);subscribed++;return DK2ML_OK;}
static void *fake_create_waypoint_button(void *context,const void *row,int variant,const void *custom){
 assert(context==(void*)1&&!custom);
 int action=integer((uintptr_t)row);
 assert(action==8||action==9||action==0x30||action==0x2d||action==0x31);
 assert(variant==0);
 return (void*)(uintptr_t)action;
}
enum { path_button=0x101, waypoint_button=0x102, disabled_path_button=0x103 };
static unsigned delete_lookups,delete_calls;
static void *fake_delete_find(void *wheel,const char *name){
 assert(wheel==(void*)0x1234);
 delete_lookups++;
 if(!strcmp(name,"delete_path"))return (void*)path_button;
 if(!strcmp(name,"delete_waypoint"))return (void*)waypoint_button;
 if(!strcmp(name,"delete_path_disabled"))return (void*)disabled_path_button;
 assert(0);return NULL;
}
static void fake_delete_show(void *item,int show){
 (void)item;(void)show;
 assert(0); // Visibility belongs to the native radial layout pass.
}
static void fake_delete_path(void *human,int index,float x,float z){
 assert(index==0&&x==3.0f&&z==7.0f);delete_calls++;
 setint((uintptr_t)human+0xdc8,0);
}
static void check_make_controllable_113(void){
 layout=&layout_113;
 unsigned char human[0x1558]={0},brain_data[0x178]={0};
 uintptr_t h=(uintptr_t)human,b=(uintptr_t)brain_data;
 native_find_behavior=fake_find;native_stop_activity_113=fake_stop_activity;
 controlled_key.hash=behavior_hash(controlled_key.text);
 expected_activity_brain=b;expected_activity_priority=-1;
 setptr(h+0x14c0,b);setint(b+0x10,1);
 setptr(b+0x30,0x1111);setptr(b+0x38,0x2222);setptr(b+0x40,0x3333);
 setptr(b+0x48,0x4444);setint(b+0x50,7);
 setint(h+0x13c,8);setbyte(h+0x151f,1);
 make_controllable((void*)h);
 assert(integer(h+0x110)==5&&byte(h+0x1520)==1&&integer(h+0x13c)==8&&byte(h+0x151f)==1);
 assert(activity_stops==1&&ptr(b+0x48)==0&&integer(b+0x50)==-1);
 // Same behavior still stops activity; priority is reset by the native stop,
 // not by the behavior-change branch.
 expected_activity_priority=7;
 setint(b+0x50,7);setptr(b+0x48,0x4444);
 make_controllable((void*)h);
 assert(activity_stops==2&&!ptr(b+0x48));
 // Non-NPC and missing brain receive only the native fog/control writes.
 setint(b+0x10,2);setptr(b+0x30,0x1111);setbyte(h+0x1520,0);setint(h+0x110,0);
 make_controllable((void*)h);
 assert(activity_stops==2&&ptr(b+0x30)==0x1111&&integer(h+0x110)==5&&byte(h+0x1520));
 setptr(h+0x14c0,0);setint(h+0x110,0);setbyte(h+0x1520,0);
 make_controllable((void*)h);
 assert(activity_stops==2&&integer(h+0x110)==5&&byte(h+0x1520));
 native_stop_activity_113=NULL;layout=&layout_112;
 puts("NPC 1.13 control grant: PASS (native fog/control, behavior, priority, activity cleanup, non-NPC and missing brain).");
}
static void check_session_layout_113(uintptr_t c){
 layout=&layout_113;
 assert(local_game());
 setptr(image+layout_112.replay,1);assert(local_game());
 setptr(image+layout_113.replay,1);assert(!local_game());
 setptr(image+layout_113.replay,0);setptr(image+layout_112.replay,0);
 setptr(c+layout_112.net_server+0x18,1);assert(local_game());
 setptr(c+layout_113.net_server+0x18,1);assert(local_game());
 setptr(c+layout_113.net_server+0x18,0);setptr(c+layout_112.net_server+0x18,0);
 setint(c+0x290,2);assert(local_game());setint(c+0x290,1);
 setint(c+layout_112.client_index,3);setint(c+layout_113.client_index,1);
 assert(integer(c+layout->client_index)==1);
 setint(c+layout_112.client_index,0);setint(c+layout_113.client_index,0);
 assert(local_game());layout=&layout_112;
 puts("NPC 1.13 session layout: PASS (replay, network, player count, player index).");
}
static void check_subject_wheel(uintptr_t c,uintptr_t ch,uintptr_t t,uintptr_t cv){
 unsigned char rows[4*0x10c]={0},trooper[0x30]={0},trooper_template[0x104]={0};
 void *buttons[4]={0};
 int count=0;
 setptr(image+0x1003ad0,(uintptr_t)rows);
 setint(image+0x1003ad8,4);
 setint((uintptr_t)rows,8);
 setint((uintptr_t)rows+0x10c,9);
 setint((uintptr_t)rows+2*0x10c,0x30);
 setint((uintptr_t)rows+3*0x10c,0x2d);
 setptr((uintptr_t)trooper,cv);
 setptr((uintptr_t)trooper+0x20,(uintptr_t)trooper_template);
 healthy((uintptr_t)trooper);
 setptr(c+0x2e8+43*8,(uintptr_t)trooper);
 native_create_button=fake_create_waypoint_button;
 for(int category=1;category<=3;category++){
  setint(t+0x100,category);
  count=0;
  assert(hvt_subject_wheel(ch,(void*)1,buttons,&count));
  assert(count==(category==2?3:2)&&buttons[0]==(void*)8&&buttons[1]==(void*)9);
  if(category==2)assert(buttons[2]==(void*)0x2d);
  setint(ch+0xf18,43);
  count=0;
  assert(hvt_subject_wheel(ch,(void*)1,buttons,&count));
  assert(count==(category==2?4:3)&&buttons[2]==(void*)0x30);
  if(category==2)assert(buttons[3]==(void*)0x2d);
  setint(ch+0xf18,44);
  count=0;
  assert(hvt_subject_wheel(ch,(void*)1,buttons,&count)&&count==(category==2?3:2));
  setint(ch+0xf18,0);
  DK2ML_Regs regs={0};regs.rcx=ch;regs.rdx=ch;
  assert(default_action_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL&&!regs.rdx);
 }
 setint(t+0x100,0);
 assert(!hvt_subject_wheel(ch,(void*)1,buttons,&count));
 DK2ML_Regs regs={0};regs.rcx=ch;regs.rdx=ch;
 assert(default_action_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL&&regs.rdx==ch);
 setint(t+0x100,1);
 setptr(image+0x1003ad0,0);
 setint(image+0x1003ad8,0);
 setptr(c+0x2e8+43*8,0);
 puts("Controlled subject wheel: PASS (three categories, conditional Stop Following, regular trooper fallback).");
}
static void check_modern_gates(uintptr_t c,uintptr_t ch,uintptr_t sh,uintptr_t t){
 layout=&layout_113;
 for(unsigned i=0;i<sizeof(gates_113)/sizeof(gates_113[0]);i++)*gates_113[i].resume=(void*)hvt_test_resume;
 hvt_return_113_playable=(void*)hvt_test_resume_playable_113;
 hvt_return_113_23=(void*)hvt_test_resume_ecx;
 hvt_return_113_24=(void*)hvt_test_resume_r14d;
 hvt_return_113_14=(void*)hvt_test_resume_path_entry_113;
 hvt_return_113_28=(void*)hvt_test_resume_wheel_113;
 hvt_wheel_done_113=(void*)hvt_test_done_wheel_113;
 hvt_return_113_follow=(void*)hvt_test_resume_r8d_113;
 hvt_skip_113_follow=(void*)hvt_test_resume_follow_skip_113;
 hvt_skip_113_stop_follow=(void*)hvt_test_resume_follow_skip_113;
 hvt_return_113_26=(void*)hvt_test_resume_vip_113;
 hvt_skip_113_26=(void*)hvt_test_skip_vip_113;
 hvt_return_113_29=(void*)hvt_test_resume_handoff_113;
 hvt_return_113_27=(void*)hvt_test_resume_eax;
 hvt_return_113_30=(void*)hvt_test_resume_113_30;
 // Start from a controlled, living HVT and prove that list preferences
 // do not leak into map selection, or into unrelated native call sites.
 setint(t+0x100,1);setbyte(t+0x37d,1);setint(sh+0x138,1);
 setbyte(ch+0x332,1);setbyte(ch+0x333,1);setbyte(sh+0x151e,1);
 setbyte(sh+0x1520,1);setbyte(sh+0x151f,0);
 bool old_list=show_hvts_in_list;show_hvts_in_list=false;
 const unsigned map_sites[]={0x139d87,0x139093,0x136116,0x136a9a,0x13832b,0x135c39};
 for(unsigned i=0;i<sizeof(map_sites)/sizeof(*map_sites);i++)assert(exercise_playable_113((void*)ch,image+map_sites[i])&0x40);
 assert(!(exercise_playable_113((void*)ch,image+0x13e09d)&0x40));
 assert(!(exercise_playable_113((void*)ch,image+0xf4a6e)&0x40));
 layout=&layout_114;
 const unsigned map_sites_114[]={0x139ea7,0x1391b3,0x136236,0x136bba,0x13844b,0x135d59};
 for(unsigned i=0;i<sizeof(map_sites_114)/sizeof(*map_sites_114);i++)assert(exercise_playable_113((void*)ch,image+map_sites_114[i])&0x40);
 assert(!(exercise_playable_113((void*)ch,image+0x13e1bd)&0x40));
 assert(!(exercise_playable_113((void*)ch,image+map_sites[0])&0x40));
 layout=&layout_113;
 assert(!(exercise_stub((void*)ch,hvt_stub_113_18)&0x40));
 assert(exercise_stub((void*)ch,hvt_stub_113_17)&0x40);
 assert(exercise_stub((void*)ch,hvt_stub_113_20)&0x40);
 // The constructor gate prepares capacity independent of discovery/ownership.
 setbyte(ch+0x333,0);
 assert(!(exercise_stub((void*)ch,hvt_stub_113_17)&0x40));
 assert(exercise_stub((void*)ch,hvt_stub_113_20)&0x40);
 setbyte(ch+0x333,1);
 show_hvts_in_list=true;
 assert(exercise_playable_113((void*)ch,image+0x13e09d)&0x40);
 assert(exercise_stub((void*)ch,hvt_stub_113_18)&0x40);
 assert(exercise_closest_target_113((void*)ch)&0x40);
 unsigned char wheel_rows[4*0x10c]={0};
 setint((uintptr_t)wheel_rows,8);
 setint((uintptr_t)wheel_rows+0x10c,9);
 setint((uintptr_t)wheel_rows+2*0x10c,0x30);
 setint((uintptr_t)wheel_rows+3*0x10c,0x2d);
 setptr(image+layout->waypoint_rows,(uintptr_t)wheel_rows);
 setint(image+layout->waypoint_count,4);
 native_create_button=fake_create_waypoint_button;
 assert(exercise_wheel_113((void*)ch,0)==2);
 setint(t+0x100,2);assert(exercise_wheel_113((void*)ch,0)==3);
 setint(t+0x100,1);
 assert(exercise_wheel_113((void*)ch,30)==0x1234);
 setint(c+0x290,2);
 assert(exercise_wheel_113((void*)ch,0)==2);
 setint(c+0x290,1);
 setptr(image+layout->waypoint_rows,0);
 setint(image+layout->waypoint_count,0);
 uintptr_t trigger_head=0x456789;
 hvt_trigger_list_head_113=(uintptr_t)&trigger_head;
 assert(exercise_vip_113((void*)sh)==trigger_head);
 void (*server_stubs[])(void)={hvt_stub_113_6,hvt_stub_113_7,hvt_stub_113_9,hvt_stub_113_10,hvt_stub_113_11,hvt_stub_113_12};
 for(unsigned i=0;i<sizeof(server_stubs)/sizeof(*server_stubs);i++)assert(exercise_stub((void*)sh,server_stubs[i])&0x40);
 assert(exercise_rescue_113((void*)sh)&0x40);
 assert(exercise_stub((void*)ch,hvt_stub_113_13)&0x40);
 setbyte(sh+0x151f,1);
 for(unsigned i=0;i<sizeof(server_stubs)/sizeof(*server_stubs);i++)assert(!(exercise_stub((void*)sh,server_stubs[i])&0x40));
 assert(!(exercise_rescue_113((void*)sh)&0x40));
 assert(!(exercise_stub((void*)ch,hvt_stub_113_13)&0x40));
 setbyte(sh+0x151f,0);setint(c+0x290,2);
 assert(exercise_playable_113((void*)ch,image+map_sites[0])&0x40);
 assert(exercise_stub((void*)sh,hvt_stub_113_6)&0x40);
 setint(c+0x290,1);
 // Civilians retain native category outside the explicitly patched arrest UI.
 setint(t+0x100,3);setint(sh+0x138,3);setbyte(ch+0x332,0);
 assert(exercise_stub((void*)ch,hvt_stub_113_23)==1);
 assert(exercise_stub((void*)ch,hvt_stub_113_24)==1);
 assert(!(exercise_stub((void*)ch,hvt_stub_113_25)&0x40));
 assert(exercise_vip_113((void*)sh)==UINTPTR_MAX);
 assert(!(exercise_stub((void*)ch,hvt_stub_113_22)&0x40));
 assert(!(exercise_stub((void*)sh,hvt_stub_113_21)&0x40));
 assert(byte(sh+0x151f));
 setbyte(sh+0x151f,0);setint(t+0x100,1);setint(sh+0x138,1);setbyte(ch+0x332,1);
 unsigned char waypoint[0x150]={0},request[0x40]={0};
 setint((uintptr_t)waypoint+0x13c,6);setint((uintptr_t)waypoint+0x140,42);
 setint((uintptr_t)request,41);setint((uintptr_t)request+4,42);
 assert(exercise_duplicate_113(waypoint,request)==13);
 setint((uintptr_t)request+4,43);assert(exercise_duplicate_113(waypoint,request)==6);
 // A native follow action hands back the explicit route. Its stop-follow
 // variant must do the same, preserving the original native type comparison.
 set_direct_order(sh,true);
 assert(exercise_stub((void*)sh,hvt_stub_113_follow)==1);
 assert(!has_direct_order(sh));
 set_direct_order(sh,true);
 assert(exercise_stub((void*)sh,hvt_stub_113_stop_follow)&0x40);
 assert(!has_direct_order(sh));
 setint(sh+0x138,4);
 assert((uint32_t)exercise_stub((void*)sh,hvt_stub_113_follow)==UINT32_MAX);
 assert((uint32_t)exercise_stub((void*)sh,hvt_stub_113_stop_follow)==UINT32_MAX);
 setint(sh+0x138,1);
 // With the multiplayer exclusion removed, a valid path entry must run
 // the real 1.13 control helper. The isolated MakeControllable test cleared
 // its native StopActiveActivity binding on exit; bind a fixture callback
 // here just as the real plugin binds the symbol during initialization.
 setint(c+0x290,2);
 assert(exercise_stub((void*)sh,hvt_stub_113_follow)==1);
 assert(exercise_stub((void*)sh,hvt_stub_113_stop_follow)&0x40);
 assert(!has_direct_order(sh));
 stop_activity_fn saved_stop_activity=native_stop_activity_113;
 native_stop_activity_113=fake_stop_activity;
 uintptr_t path_brain=ptr(sh+0x14c0);
 assert(path_brain&&integer(path_brain+0x10)==1&&ptr(path_brain+0x30)==0xcccc);
 expected_activity_brain=path_brain;
 expected_activity_priority=7;
 setptr(path_brain+0x48,0x4444);setint(path_brain+0x50,7);
 unsigned stops_before=activity_stops;
 unsigned owner_before=(unsigned)integer(sh+0x13c);
 // Keep the genuine replay guard covered: the bridge must preserve its
 // native registers without granting control or stopping NPC activity.
 setptr(image+layout->replay,1);
 assert(exercise_path_entry_113((void*)sh,(void*)0x1234));
 assert(!has_direct_order(sh)&&activity_stops==stops_before&&ptr(path_brain+0x48)==0x4444);
 setptr(image+layout->replay,0);
 assert(exercise_path_entry_113((void*)sh,(void*)0x1234));
 assert(has_direct_order(sh)&&activity_stops==stops_before+1);
 assert(byte(sh+0x1520)&&integer(sh+0x110)==5);
 assert(!ptr(path_brain+0x48)&&integer(path_brain+0x50)==-1);
 assert((unsigned)integer(sh+0x13c)==owner_before);
 // Further edits retain the direct order without stopping activity again.
 assert(exercise_path_entry_113((void*)sh,(void*)0x1234));
 assert(has_direct_order(sh)&&activity_stops==stops_before+1);
 assert(exercise_stub((void*)sh,hvt_stub_113_follow)==1);
 assert(!has_direct_order(sh));
 native_stop_activity_113=saved_stop_activity;
 setint(c+0x290,1);
 // Rescue type write and release must happen together in native order.
 exercise_stub((void*)sh,hvt_stub_113_release);
 assert(integer(sh+0x138)==4&&!byte(sh+0x1520));
 setint(sh+0x138,1);setbyte(sh+0x1520,1);
 // Exercise the new native completion bridge without granting an order.
 assert(exercise_handoff_113((void*)sh,0,1,0)==0x1234);
 show_hvts_in_list=old_list;
 layout=&layout_112;
 puts("NPC 1.13 command, roster, arrest, rescue and duplicate bridges: PASS.");
}
/* The new bridges deliberately receive different native registers. The
   114-B caller fixture supplies the synthetic native return address. */
extern uint64_t exercise_playable_114_b(void*,uintptr_t);
extern uint64_t exercise_r15_114_b(void*,void(*)(void));
extern uint64_t exercise_r14_114_b(void*,void(*)(void));
extern uint64_t exercise_rescue_114_b(void*,void(*)(void),unsigned);
extern int exercise_duplicate_114_b(void*,void*);
extern void hvt_test_resume_r13d(void);
extern uint64_t exercise_menu_cuffed_114_b(void*);
extern unsigned exercise_wheel_114_b(void*,int);
extern uintptr_t exercise_handoff_114_b(void*,int,int);
extern void exercise_vip_114_b(void*);
static void check_staged_114_b(uintptr_t c,uintptr_t ch,uintptr_t sh,uintptr_t t){
 layout=&layout_114_b;
 for(unsigned i=0;i<sizeof gates_114_b/sizeof *gates_114_b;i++)
  *gates_114_b[i].resume=(void*)hvt_test_resume;
 hvt_return_114_b_playable=(void*)hvt_test_resume_playable_113;
 hvt_return_114_b_default_type=(void*)hvt_test_resume_ecx;
 hvt_return_114_b_duplicate=(void*)hvt_test_resume_r8d_113;
 hvt_return_114_b_path_entry=(void*)hvt_test_resume_path_entry_113;
 hvt_return_114_b_menu_type=(void*)hvt_test_resume_r13d;
 setint(t+0x100,1);setbyte(t+0x37d,1);setint(sh+0x138,1);
 setbyte(ch+0x332,1);setbyte(ch+0x333,1);setbyte(sh+0x151e,1);
 setbyte(sh+0x1520,1);setbyte(sh+0x151f,0);
 bool old_list=show_hvts_in_list;show_hvts_in_list=false;
 for(unsigned i=0;i<6;i++)assert(exercise_playable_114_b((void*)ch,image+callers_114_b[i])&0x40);
 assert(!(exercise_playable_114_b((void*)ch,image+callers_114_b[6])&0x40));
 assert(!(exercise_playable_114_b((void*)ch,image+0xeb46a)&0x40));
 assert(!(exercise_stub((void*)ch,hvt_stub_114_b_roster)&0x40));
 assert(exercise_stub((void*)ch,hvt_stub_114_b_circle)&0x40);
 show_hvts_in_list=true;
 assert(exercise_playable_114_b((void*)ch,image+callers_114_b[6])&0x40);
 assert(exercise_stub((void*)ch,hvt_stub_114_b_roster)&0x40);
 assert(exercise_r15_114_b((void*)ch,hvt_stub_114_b_closest)&0x40);
 setint(c+0x290,2);
 assert(exercise_playable_114_b((void*)ch,image+callers_114_b[0])&0x40);
 assert(exercise_r15_114_b((void*)ch,hvt_stub_114_b_closest)&0x40);
 setint(c+0x290,1);
 void(*server_stubs[])(void)={hvt_stub_114_b_count1,hvt_stub_114_b_count2,hvt_stub_114_b_arrest1,hvt_stub_114_b_arrest2};
 void(*rescue_stubs[])(void)={hvt_stub_114_b_rescue1,hvt_stub_114_b_rescue2,hvt_stub_114_b_rescue3};
 for(unsigned i=0;i<4;i++)assert(exercise_stub((void*)sh,server_stubs[i])&0x40);
 for(unsigned i=0;i<3;i++){assert(exercise_rescue_114_b((void*)sh,rescue_stubs[i],0)&0x40);assert(!(exercise_rescue_114_b((void*)sh,rescue_stubs[i],1)&0x40));}
 assert(exercise_r15_114_b((void*)ch,hvt_stub_114_b_default_cuffed)&0x40);
 assert(exercise_menu_cuffed_114_b((void*)ch)&0x40);
 setbyte(sh+0x151f,1);
 for(unsigned i=0;i<4;i++)assert(!(exercise_stub((void*)sh,server_stubs[i])&0x40));
 for(unsigned i=0;i<3;i++){assert(!(exercise_rescue_114_b((void*)sh,rescue_stubs[i],0)&0x40));assert(exercise_rescue_114_b((void*)sh,rescue_stubs[i],1)&0x40);}
 assert(!(exercise_r15_114_b((void*)ch,hvt_stub_114_b_default_cuffed)&0x40));
 assert(!(exercise_menu_cuffed_114_b((void*)ch)&0x40));
 setbyte(sh+0x151f,0);
 setint(t+0x100,3);setint(sh+0x138,3);setbyte(ch+0x332,0);
 assert(exercise_r15_114_b((void*)ch,hvt_stub_114_b_default_type)==1);
 assert(exercise_stub((void*)ch,hvt_stub_114_b_menu_type)==1);
 assert(!(exercise_stub((void*)ch,hvt_stub_114_b_menu_surrender)&0x40));
 unsigned vip_before=vip_events;hvt_native_vip_114_b=(void*)fake_vip_trigger;
 exercise_vip_114_b((void*)sh);assert(vip_events==vip_before);
 startup_civilians=false;exercise_vip_114_b((void*)sh);assert(vip_events==vip_before+1);startup_civilians=true;vip_events=vip_before;
 assert(!(exercise_r15_114_b((void*)ch,hvt_stub_114_b_default_surrender)&0x40));
 assert(!(exercise_r14_114_b((void*)sh,hvt_stub_114_b_arrest_complete)&0x40));
 assert(byte(sh+0x151f));
 setbyte(sh+0x151f,0);setint(t+0x100,1);setint(sh+0x138,1);setbyte(ch+0x332,1);
 unsigned char waypoint[0x150]={0},request[0x40]={0};
 setint((uintptr_t)waypoint+0x13c,6);setint((uintptr_t)waypoint+0x140,42);
 setint((uintptr_t)request,41);setint((uintptr_t)request+4,42);
 assert(exercise_duplicate_114_b(waypoint,request)==13);
 setint((uintptr_t)request+4,43);assert(exercise_duplicate_114_b(waypoint,request)==6);
 unsigned char menu_wp[0x230]={0},rows[5*0x10c]={0},leader[0x30]={0},leader_template[0x104]={0};void *buttons[16]={0};
 uintptr_t old_client_entry=ptr(c+0x2e8+42*8),old_leader_entry=ptr(c+0x2e8+43*8);
 int old_leader=integer(ch+0xf18);setint(ch+0xf18,0);
 setint((uintptr_t)menu_wp+0x220,42);setptr(c+0x2e8+42*8,ch);
 setint((uintptr_t)rows,8);setint((uintptr_t)rows+0x10c,9);
 setint((uintptr_t)rows+2*0x10c,0x30);setint((uintptr_t)rows+3*0x10c,0x2d);
 setint((uintptr_t)rows+4*0x10c,0x31);
 setptr(image+layout->waypoint_rows,(uintptr_t)rows);setint(image+layout->waypoint_count,5);
 native_create_button=fake_create_waypoint_button;
 setint((uintptr_t)menu_wp+0x224,0x1234);
 DK2ML_API gui_api={0};gui_api.GuiFind=fake_delete_find;gui_api.GuiShow=fake_delete_show;
 const DK2ML_API *old_api=api;uintptr_t old_gui_slot=gui_slot,gui_data[2]={0,0x1234},gui=(uintptr_t)gui_data;
 api=&gui_api;gui_slot=(uintptr_t)&gui;
 int old_path_count=integer(ch+0xdc8),old_path_cursor=integer(ch+0xda4);
 setint(ch+0xdc8,0);setint(ch+0xda4,0);
 int count=1;assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==4);
 assert(buttons[3]==(void*)disabled_path_button&&delete_lookups==1);
 assert(exercise_wheel_114_b(menu_wp,1)==4);
 // Ordinary path context selects enabled/disabled deletion by native remaining-path rule.
 setint(ch+0xdc8,20);count=1;
 assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==4&&buttons[3]==(void*)path_button);
 setint(ch+0xda4,20);count=1;
 assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==4&&buttons[3]==(void*)disabled_path_button);
 setint(ch+0xda4,0);
 // A nonempty waypoint selects individual deletion, except native path-action contexts.
 const int actions[]={8,9,0xd,0xe};
 for(unsigned i=0;i<sizeof actions/sizeof *actions;i++){
  setint((uintptr_t)menu_wp+0x1f0,actions[i]);count=1;
  assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==4&&
         buttons[3]==(void*)(uintptr_t)(i<2?waypoint_button:path_button));
 }
 setint((uintptr_t)menu_wp+0x1f0,0);
 setint(t+0x100,2);count=1;assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==5&&buttons[3]==(void*)0x31&&buttons[4]==(void*)path_button);
 assert(exercise_wheel_114_b(menu_wp,1)==5);
 // Both native rows are available; the hostage self wheel must never use 0x2d.
 setint(image+layout->waypoint_count,4);count=1;
 assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==4&&buttons[3]==(void*)path_button);
 setint(image+layout->waypoint_count,5);
 setptr((uintptr_t)leader,ptr(ch));setptr((uintptr_t)leader+0x20,(uintptr_t)leader_template);healthy((uintptr_t)leader);
 setptr(c+0x2e8+43*8,(uintptr_t)leader);setint(ch+0xf18,43);count=1;
 assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==6&&buttons[3]==(void*)0x30&&buttons[4]==(void*)0x31&&buttons[5]==(void*)path_button);
 assert(exercise_wheel_114_b(menu_wp,1)==6);
 count=11;assert(hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==16&&buttons[15]==(void*)path_button);
 setint(ch+0xf18,old_leader);setptr(c+0x2e8+43*8,old_leader_entry);
 count=12;assert(!hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==12);
 assert(exercise_wheel_114_b(menu_wp,13)==0x1234);
 delete_lookups=0;
 setint((uintptr_t)menu_wp+0x220,43);count=1;assert(!hvt_subject_wheel_114_b((uintptr_t)menu_wp,(void*)1,buttons,&count)&&count==1&&!delete_lookups);
 setint(ch+0xdc8,old_path_count);setint(ch+0xda4,old_path_cursor);
 api=old_api;gui_slot=old_gui_slot;
 // A first manual drag replaces an AI path; later edits preserve player geometry.
 setint(t+0x100,3);setint(sh+0x138,3);setbyte(sh+0x1520,1);
 setint(ch+0x32c,1);setint(c+layout->client_index,0);
 setfloat(ch+0x6c,3.0f);setfloat(ch+0x74,7.0f);setint(ch+0xd84,0);
 set_direct_order(sh,false);native_delete_path=fake_delete_path;
 for(int category=1;category<=3;category++){
  setint(t+0x100,category);setint(sh+0x138,category);setint(ch+0xdc8,20);
  set_direct_order(sh,false);
  DK2ML_Regs edit={0};edit.rcx=ch;edit.rdx=14;
  unsigned before=delete_calls;
  assert(path_edit_pre_114_b(&edit,NULL)==DK2ML_CALL_ORIGINAL&&delete_calls==before+1&&edit.rdx==0);
  assert(!integer(ch+0xdc8));
  setint(ch+0xdc8,20);set_direct_order(sh,true);edit.rdx=14;
  assert(path_edit_pre_114_b(&edit,NULL)==DK2ML_CALL_ORIGINAL&&delete_calls==before+1&&edit.rdx==14);
  set_direct_order(sh,false);setptr(c+0xfe318,1);
  assert(path_edit_pre_114_b(&edit,NULL)==DK2ML_CALL_ORIGINAL&&delete_calls==before+1);
  setptr(c+0xfe318,0);
 }
 native_delete_path=NULL;setint(ch+0xdc8,0);setint(sh+0x138,1);setint(t+0x100,1);
 puts("NPC AI path replacement and native deletion controls: PASS.");
 setptr(image+layout->waypoint_rows,0);setint(image+layout->waypoint_count,0);
 setptr(c+0x2e8+42*8,old_client_entry);setint(t+0x100,1);
 show_hvts_in_list=old_list;
 layout=&layout_112;
 puts("NPC 114-B register contracts, caller whitelist and command wheel policy: PASS.");
}
static void check_constructor_115(void){
 const HvtLayout *old_layout=layout;
 void *old_resume=hvt_return_115_constructor;
 bool old_hvts=startup_hvts,old_civilians=startup_civilians,old_hostages=startup_hostages;
 unsigned char human[0x10c0]={0},tmpl[0x400]={0};
 uintptr_t h=(uintptr_t)human,t=(uintptr_t)tmpl;
 setptr(h+0x20,t);
 layout=&layout_115;
 startup_hvts=startup_civilians=startup_hostages=true;
 hvt_return_115_constructor=(void*)hvt_test_resume_constructor_115;
 unsigned count;Patch *table=active_gates(&count);unsigned found=0;
 static const unsigned char expected[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
 for(unsigned i=0;i<count;i++){
  assert(table[i].rva!=0xb60b4);
  if(table[i].stub==hvt_stub_115_constructor){
   assert(table[i].rva==0xb6f10&&table[i].size==sizeof expected);
   assert(table[i].rva+table[i].size==0xb6f17&&!memcmp(table[i].original,expected,sizeof expected));
   found++;
  }
 }
 assert(found==1);
 // Allocation eligibility is independent of discovery, surrender and control.
 for(int type=0;type<=3;type++){
  setint(t+0x100,type);setbyte(t+0x37d,1);
  uint64_t flags=exercise_constructor_115(human);assert(flags&&(flags&0x40));
 }
 // Ordinary enemies and disabled NPC categories retain the native skip.
 setint(t+0x100,1);setbyte(t+0x37d,0);
 uint64_t flags=exercise_constructor_115(human);assert(flags&&!(flags&0x40));
 setbyte(t+0x37d,1);startup_hvts=false;
 flags=exercise_constructor_115(human);assert(flags&&!(flags&0x40));
 setint(t+0x100,2);startup_hostages=false;
 flags=exercise_constructor_115(human);assert(flags&&!(flags&0x40));
 setint(t+0x100,3);startup_civilians=false;
 flags=exercise_constructor_115(human);assert(flags&&!(flags&0x40));
 setint(t+0x100,0);
 flags=exercise_constructor_115(human);assert(flags&&(flags&0x40));
 assert(!byte(h+0x333)&&!integer(h+0x32c));
 startup_hvts=old_hvts;startup_civilians=old_civilians;startup_hostages=old_hostages;
 hvt_return_115_constructor=old_resume;layout=old_layout;
 puts("NPC 1.15 path allocation gate: PASS (correct site, nonzero R13D, live register preservation, native category fallback).");
}
static void check_modern_installer(const HvtLayout *candidate){
 uintptr_t saved_image=image;const HvtLayout *saved_layout=layout;bool saved_installed=installed;
 layout=candidate;installed=false;
 unsigned count;Patch *table=active_gates(&count);assert(count==(candidate==&layout_115?27:candidate==&layout_114_b?25:28));
 unsigned char *mem=VirtualAlloc(NULL,0x400000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
 assert(mem);image=(uintptr_t)mem;
 for(unsigned i=0;i<count;i++){assert(!table[i].applied);memcpy(mem+table[i].rva,table[i].original,table[i].size);}
 Patch *last=table+count-1;
 mem[last->rva]^=1;
 assert(!install_113_patches());
 for(unsigned i=0;i<count-1;i++)assert(matches(image+table[i].rva,table[i].original,table[i].size));
 mem[last->rva]^=1;
 assert(install_113_patches());
 uintptr_t relay_page=0;
 for(unsigned i=0;i<count;i++){
  Patch *p=table+i;assert(p->applied&&mem[p->rva]==0xe9);
  int32_t disp;memcpy(&disp,mem+p->rva+1,4);
  uintptr_t relay=(uintptr_t)((intptr_t)(image+p->rva+5)+disp);
  if(i==0)relay_page=relay;
  assert(relay==relay_page+i*16&&*(unsigned char*)relay==0xff&&*(unsigned char*)(relay+1)==0x25);
  uintptr_t destination;memcpy(&destination,(void*)(relay+6),8);
  assert(destination==(uintptr_t)p->stub&&*p->resume==(void*)(image+p->rva+p->size));
 }
 restore();
 for(unsigned i=0;i<count;i++)assert(!table[i].applied&&matches(image+table[i].rva,table[i].original,table[i].size));
 assert(VirtualFree((void*)relay_page,0,MEM_RELEASE));assert(VirtualFree(mem,0,MEM_RELEASE));
 image=saved_image;layout=saved_layout;installed=saved_installed;
 printf("NPC 1.%u transactional patch installer: PASS (%u guards, no partial install, relays, resumes, rollback).\n",candidate->version-100,count);
}
static unsigned transition_sends,transition_stops;
static void fake_send_transition(void *h){
 assert(h&&integer((uintptr_t)h+0x180)==0&&byte((uintptr_t)h+0x1520));
 ++transition_sends;
}
static void fake_stop_transition(void *movement,bool preserve){
 assert(!preserve);
 uintptr_t h=ptr((uintptr_t)movement);
 assert(h);
 bool had=integer(h+0x180)!=0;
 native_clear_route((void*)h);++transition_stops;
 if(had)fake_send_transition((void*)h);
}
static void check_transition_path_113(void){
 const HvtLayout *old_layout=layout;stop_fn old_stop=native_stop;
 unsigned char human[0x1558]={0},brain_data[0x178]={0};
 uintptr_t h=(uintptr_t)human,b=(uintptr_t)brain_data;
 setptr(h+0x14c0,b);setptr(b+0x78,h);setint(b+0x10,1);
 setbyte(h+0x1520,1);setint(h+0x180,4);setint(h+0x198,2);setint(h+0x15c,1);
 layout=&layout_113;native_stop=fake_stop_transition;native_send_waypoints_113=fake_send_transition;
 clear_transition_path_113(h);
 assert(transition_stops==1&&transition_sends==1&&!integer(h+0x180)&&!integer(h+0x198)&&!integer(h+0x15c));
 // The native conditional send does nothing for an already empty server route.
 clear_transition_path_113(h);
 assert(transition_stops==2&&transition_sends==2);
 setptr(b+0x78,0);clear_transition_path_113(h);
 assert(transition_stops==2&&transition_sends==2);
 setptr(b+0x78,h);layout=&layout_112;clear_transition_path_113(h);
 assert(transition_stops==2&&transition_sends==2);
 native_stop=old_stop;native_send_waypoints_113=NULL;layout=old_layout;
 puts("NPC 1.13 path transition: PASS (native clearing, empty-route sync, invalid brain and legacy fallback).");
}
static void test_behavior_lookup_115(void){
 unsigned char rows[3*0x168]={0};
 uintptr_t table=(uintptr_t)rows;
 setint(table+8,17);setint(table+0x168+8,42);setint(table+2*0x168+8,42);
 assert(behavior_lookup_115(table,sizeof rows,3,17)==rows);
 assert(behavior_lookup_115(table,sizeof rows,3,42)==rows+0x168);
 assert(!behavior_lookup_115(table,sizeof rows,3,99));
 assert(!behavior_lookup_115(table,sizeof rows,1,42));
 assert(!behavior_lookup_115(table,sizeof rows,4,42));
 assert(!behavior_lookup_115(table,sizeof rows,-1,42));
 assert(!behavior_lookup_115(0,sizeof rows,3,42));
}
int main(void){
 test_behavior_lookup_115();
 check_transition_path_113();
 check_modern_installer(&layout_113);
 check_modern_installer(&layout_114);
 check_modern_installer(&layout_114_b);
 check_modern_installer(&layout_115);
 check_constructor_115();
 check_make_controllable_113();
 image=(uintptr_t)calloc(1,0x1476000);assert(image);visibility_probe=fake_visibility;native_stop=fake_stop;native_find_behavior=fake_find;hvt_default_key.hash=behavior_hash("HVT");hvt_combat_key.hash=behavior_hash("HVT Combat");controlled_key.hash=behavior_hash("BeingControlled");
 client_slot=image+0xff0ea8;server_slot=image+0xff2838;input_slot=image+0xfe8a68;
 client_type=image+0xab830;server_type=image+0x292bd0;
 uintptr_t c=(uintptr_t)calloc(1,0x108000),s=(uintptr_t)calloc(1,0x7f000),ch=(uintptr_t)calloc(1,0x10c0),sh=(uintptr_t)calloc(1,0x1558),t=(uintptr_t)calloc(1,0x400),cv=(uintptr_t)calloc(1,32),sv=(uintptr_t)calloc(1,32);
 assert(c&&s&&ch&&sh&&t&&cv&&sv);
 setptr(image+0xff0ea8,c);setptr(image+0xff2838,s);setint(c+0x7e208,8);setint(c+0x290,1);setptr(c+0x28,1);setptr(s+0x28,1);check_session_layout_113(c);
 setptr(ch,cv);setptr(sh,sv);setptr(cv+8,image+0xab830);setptr(sv+8,image+0x292bd0);setptr(ch+0x20,t);setptr(sh+0x20,t);setint(t+0x100,1);setbyte(t+0x37d,1);healthy(ch);healthy(sh);
 uintptr_t brain=(uintptr_t)calloc(1,0x178);assert(brain);setptr(brain+8,sh);setint(brain+0x10,1);setptr(brain+0x78,sh);setptr(sh+0x14c0,brain);
 setptr(brain+0x30,0x3333);setptr(brain+0x38,0x1111);setptr(brain+0x40,0x2222);
 setint(ch+0x10,42);setint(sh+0x10,42);setptr(s+0x2e8+42*8,sh);setint(sh+0x138,1);
 assert(!native_owner_allows_selection((void*)ch,(void*)c));
 assert(local_game());assert(hvt_gate((void*)ch,0)==1);
 // HVT path preparation is required before surrender/control, but ordinary enemies remain excluded.
 assert(hvt_gate((void*)ch,4)==0);setbyte(t+0x37d,0);assert(hvt_gate((void*)ch,4)==1);setbyte(t+0x37d,1);
 assert(!native_path_has_room((void*)(ch+0xd90)));assert(!native_path_has_room((void*)(ch+0xe48)));
 // Values assigned by the existing native GoodGuy constructor block, not by plugin runtime writes.
 setint(ch+0xde8,0x1ce8);setint(ch+0xea0,0x73a);
 assert(native_path_has_room((void*)(ch+0xd90))&&native_path_has_room((void*)(ch+0xe48)));
 setint(ch+0xd90+0x38,0x1ce8);assert(!native_path_has_room((void*)(ch+0xd90)));setint(ch+0xd90+0x38,0);
 setbyte(ch+0x331,1);setbyte(ch+0x332,1);setbyte(ch+0x333,1);setbyte(sh+0x151d,1);setbyte(sh+0x151e,1);setbyte(sh+0x1520,1);
 assert(hvt_gate((void*)ch,0)==0);assert(hvt_gate((void*)sh,1)==0);assert(hvt_gate((void*)ch,2)==0);
 for(unsigned i=0;i<sizeof(gates)/sizeof(gates[0]);i++)*gates[i].resume=(void*)hvt_test_resume;
 for(unsigned i=0;i<14;i++){
  *gates[i].resume=(void*)hvt_test_resume;
  void*h=(i>=6&&i<=12)?(void*)sh:(void*)ch;
  uint64_t flags=exercise_stub(h,gates[i].stub);assert(flags&0x40);
 }
 for(unsigned i=15;i<21;i++)assert(exercise_stub((void*)ch,gates[i].stub)&0x40);
 setbyte(sh+0x151f,1);assert(hvt_gate((void*)sh,1)==1);assert(hvt_gate((void*)ch,2)==1);
 for(unsigned i=6;i<14;i++){void*h=i==13?(void*)ch:(void*)sh;assert(!(exercise_stub(h,gates[i].stub)&0x40));}
 assert(!(exercise_stub((void*)ch,gates[15].stub)&0x40));
 setbyte(ch+0x331,0);assert(hvt_gate((void*)ch,0)==0);setbyte(ch+0x331,1);
 setbyte(ch+0x332,0);assert(hvt_gate((void*)ch,0)==1);setbyte(ch+0x332,1);
 setbyte(ch+0x333,0);assert(hvt_gate((void*)ch,0)==1);setbyte(ch+0x333,1);
 setbyte(t+0x37d,0);assert(hvt_gate((void*)ch,0)==1);assert(hvt_gate((void*)sh,1)==1);setbyte(t+0x37d,1);
 setint(t+0x100,0);assert(hvt_gate((void*)ch,0)==0);setint(t+0x100,1);
 setint(c+0x290,2);assert(hvt_gate((void*)ch,0)==0);assert(hvt_gate((void*)ch,2)==1);setint(c+0x290,1);
 setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);installed=true;native_make=fake_make;
 setbyte(sh+0x151d,0);update_hvt((void*)sh);assert(!made);setbyte(sh+0x151d,1);
 setbyte(sh+0x151e,0);update_hvt((void*)sh);assert(!made);setbyte(sh+0x151e,1);
 update_hvt((void*)sh);assert(integer(sh+0x13c)==1);setint(ch+0x32c,integer(sh+0x13c));assert(native_owner_allows_selection((void*)ch,(void*)c));assert(made==1&&byte(sh+0x1520)&&!byte(sh+0x151f)&&integer(sh+0x138)==1);
 check_modern_gates(c,ch,sh,t);
 check_staged_114_b(c,ch,sh,t);
 update_hvt((void*)sh);assert(made==1);
 // Existing native-control/cuffed saves still need ownership assigned; retain other owner bits.
 setint(sh+0x13c,8);setbyte(sh+0x151f,1);update_hvt((void*)sh);assert(made==1&&integer(sh+0x13c)==9);
 setint(c+0x10581c,2);update_hvt((void*)sh);assert(integer(sh+0x13c)==13);setint(ch+0x32c,13);assert(native_owner_allows_selection((void*)ch,(void*)c));
 setint(c+0x10581c,1);assert(!native_owner_allows_selection((void*)ch,(void*)c));
 setint(c+0x10581c,4);setint(sh+0x13c,0);update_hvt((void*)sh);assert(!integer(sh+0x13c));
 setint(c+0x10581c,0);setint(c+0x290,2);update_hvt((void*)sh);assert(integer(sh+0x13c)==1);setint(c+0x290,1);
 setbyte(sh+0x151f,0);
 assert(!hvt_gate((void*)sh,1));
 DK2ML_Regs regs={0},before;regs.rcx=sh;regs.r8=0x12345678;regs.xmm[3].lo=0x87654321;before=regs;
 assert(update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);assert(!memcmp(&regs,&before,sizeof regs));
 exercise_stub((void*)sh,gates[14].stub);assert(made==2&&!byte(sh+0x151f)&&integer(sh+0x138)==1);
 assert(exercise_stub((void*)ch,gates[18].stub)&0x40);assert(exercise_stub((void*)ch,gates[19].stub)&0x40);
 setptr(brain+8,sh);setptr(sh+0x14c0,brain);
 set_direct_order(sh,false);regs.rcx=brain;before=regs;setint(sh+0x180,5);
 assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);assert(native_clear_route((void*)sh)==5&&integer(sh+0x180)==0);
 prepare_direct_order((void*)sh);setint(sh+0x180,5);assert(npc_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL&&integer(sh+0x180)==5);assert(!memcmp(&regs,&before,sizeof regs));
 unsigned made_before=made;prepare_direct_order((void*)sh);assert(made==made_before);
 regs.rcx=sh;assert(follow_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 check_subject_wheel(c,ch,t,cv);
 prepare_direct_order((void*)sh);
 setint(sh+0x15c,0);setint(sh+0x180,5);
 assert(exercise_handoff_114_b((void*)(sh+0x1a0),3,2)==0x1234&&integer(sh+0x15c)==0);
 assert(exercise_handoff_114_b((void*)(sh+0x148),3,0)==0x1234&&integer(sh+0x15c)==0);
 hvt_finish_follow_handoff(sh,3,2,1);assert(integer(sh+0x15c)==0);
 hvt_finish_follow_handoff(sh,3,0,0);assert(integer(sh+0x15c)==0);
 assert(exercise_handoff_114_b((void*)(sh+0x148),3,2)==0x1234&&integer(sh+0x15c)==3);
 assert(control_record(sh,false));control_record(sh,false)->follow_handoff=true;setint(sh+0x15c,0);
 hvt_finish_follow_handoff(sh,3,2,0);assert(integer(sh+0x15c)==3);
 hvt_finish_follow_handoff(sh,4,1,0);assert(integer(sh+0x15c)==3);
 setint(sh+0x15c,0);
 regs.rcx=sh;follow_pre(&regs,NULL);regs.rcx=brain;
 puts("Follow handoff: PASS (only the first nonempty main route edit skips the old prefix).");

 regs.rcx=sh;assert(player_action_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 setbyte(t+0x37d,0);assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);setbyte(t+0x37d,1);
 setbyte(s+0x7e218,1);assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 // Strict >1s, pause, intermittent LOS, wraparound and clock reset.
 HvtLosClock clock={0};assert(!hvt_los_expired(&clock,false,false,true,100));
 assert(!hvt_los_expired(&clock,false,false,true,1100));for(int j=0;j<50;j++)assert(!hvt_los_expired(&clock,false,false,true,1100));
 assert(hvt_los_expired(&clock,false,false,true,1101));assert(!hvt_los_expired(&clock,false,true,true,1200));
 assert(!hvt_los_expired(&clock,false,false,true,1300));assert(!hvt_los_expired(&clock,true,false,true,9000));
 clock=(HvtLosClock){0};assert(!hvt_los_expired(&clock,false,false,true,UINT32_MAX-499));assert(!hvt_los_expired(&clock,false,false,true,500));assert(hvt_los_expired(&clock,false,false,true,501));
 clock=(HvtLosClock){true,5000};assert(!hvt_los_expired(&clock,false,false,true,100));
 // Direct visibility must remain stable when native candidate lists omit controlled HVTs.
 uintptr_t list=(uintptr_t)calloc(1,32),nodes=(uintptr_t)calloc(2,32),op1=(uintptr_t)calloc(1,0x1558),op2=(uintptr_t)calloc(1,0x1558),ot=(uintptr_t)calloc(1,0x400);
 assert(list&&nodes&&op1&&op2&&ot);human_list=list;setptr(list,list);setptr(list+8,nodes);
 setptr(nodes+8,nodes+32);setptr(nodes+24,op1);setptr(nodes+32+8,list);setptr(nodes+32+24,op2);
 uintptr_t ops[]={op1,op2};for(unsigned j=0;j<2;j++){setptr(ops[j],sv);setptr(ops[j]+0x20,ot);healthy(ops[j]);setbyte(ops[j]+0x1520,1);setint(ops[j]+0x13c,1);}
 native_eye_fill=fake_eye;native_could_see=fake_could_see;native_line_of_sight=fake_line_of_sight;
 setfloat(image+0x7caa68,7);setfloat(sh+0x6c,5);setint(sh+0x1510,1);
 blocked_observer=op2;
 assert(!integer(op1+0x14b8)&&!integer(op2+0x14b8)); // Both visibility lists empty.
 setbyte(sh+0x1520,0);assert(seen_by_operator(sh,true));setbyte(sh+0x1520,1);assert(seen_by_operator(sh,true));
 setint(op1+0x28,0);assert(!seen_by_operator(sh,true));healthy(op1);setbyte(ot+0x37d,1);assert(!seen_by_operator(sh,true));setbyte(ot+0x37d,0);
 blocked_observer=op1;assert(seen_by_operator(sh,true));setbyte(op2+0x1520,0);assert(!seen_by_operator(sh,true));setbyte(op2+0x1520,1);
 setint(op2+0x13c,2);assert(!seen_by_operator(sh,true));setint(op2+0x13c,1);
 geometry_blocked=true;assert(!seen_by_operator(sh,true));geometry_blocked=false;
 cone_allowed=false;assert(!seen_by_operator(sh,true));cone_allowed=true;
 setfloat(sh+0x6c,35);assert(!seen_by_operator(sh,true));setfloat(sh+0x6c,-5);assert(!seen_by_operator(sh,true));
 setfloat(sh+0x6c,10);setint(sh+0x1510,0);assert(!seen_by_operator(sh,true));setbyte(op2+0x146e,1);assert(seen_by_operator(sh,true));setbyte(op2+0x146e,0);setint(sh+0x1510,1);
 setfloat(sh+0x6c,5);setint(sh+0x1510,0);assert(seen_by_operator(sh,true));
 // Real observer filtering: inclusive 10m ground-distance boundary, same-observer
 // LOS/range, operator handoff, and unlimited mode (which still requires LOS).
 setint(sh+0x1510,1);blocked_observer=op2;setfloat(sh+0x6c,10);
 assert(seen_by_operator(sh,true));setfloat(sh+0x6c,nextafterf(10.0f,INFINITY));assert(!seen_by_operator(sh,true));assert(seen_by_operator(sh,false));
 setfloat(sh+0x6c,6);setfloat(sh+0x74,8);assert(seen_by_operator(sh,true));setfloat(sh+0x74,8.01f);assert(!seen_by_operator(sh,true));setfloat(sh+0x74,0);
 setfloat(sh+0x6c,10);blocked_observer=op1;setfloat(op2+0x6c,-5);assert(!seen_by_operator(sh,true)&&seen_by_operator(sh,false));
 setfloat(op2+0x6c,0);assert(seen_by_operator(sh,true)); // Another nearby observer takes over.
 setfloat(sh+0x6c,20);assert(!seen_by_operator(sh,true));unlimited_distance=true;assert(seen_by_operator(sh,true));
 geometry_blocked=true;assert(!seen_by_operator(sh,true));geometry_blocked=false;unlimited_distance=false;
 setfloat(sh+0x6c,5);
 // Reproduce the old one-second feedback cycle: control stays set across 5s
 // of clear direct LOS even with empty native visible lists, then a real wall
 // revokes it once and cannot immediately rediscover it.
 visibility_probe=seen_by_operator;setbyte(s+0x7e218,7);setbyte(sh+0x151f,0);setbyte(sh+0x151e,1);setbyte(sh+0x1520,0);
 unsigned revocations_before=los_revocations;setint(s+8,0);update_hvt((void*)sh);
 for(int ms=8;ms<5000;ms+=8){setint(s+8,ms);update_hvt((void*)sh);assert(byte(sh+0x1520));}
 assert(los_revocations==revocations_before&&geometry_queries>600);
 geometry_blocked=true;setint(s+8,5000);update_hvt((void*)sh);setint(s+8,6000);update_hvt((void*)sh);assert(byte(sh+0x1520));
 setint(s+8,6001);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&los_revocations==revocations_before+1);
 setint(s+8,6009);update_hvt((void*)sh);assert(!byte(sh+0x1520));
 geometry_blocked=false;update_hvt((void*)sh);assert(byte(sh+0x1520));
 visibility_probe=fake_visibility;stopped=0;los_revocations=0;los_reacquisitions=0;
 // End-to-end authority transition with native route removal and original NPC behavior restoration.
 setbyte(s+0x7e218,2);setptr(brain+0x78,sh);setptr(brain+0x30,0x3333);setptr(brain+0x38,0x1111);setptr(brain+0x40,0x2222);
 setbyte(sh+0x151f,0);setbyte(sh+0x151e,1);setbyte(sh+0x1520,0);setint(sh+0x110,5);setint(sh+0x13c,15);fake_sight=true;setint(s+8,0);
 update_hvt((void*)sh);assert(byte(sh+0x1520));prepare_direct_order((void*)sh);setint(sh+0x180,5);
 fake_sight=false;setint(s+8,100);update_hvt((void*)sh);setint(s+8,1100);update_hvt((void*)sh);assert(byte(sh+0x1520));
 setint(s+8,1101);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&!byte(sh+0x151f)&&byte(sh+0x151e)&&stopped==1&&!has_direct_order(sh)&&integer(sh+0x180)==0);
 assert(ptr(brain+0x30)==0x3333&&ptr(brain+0x38)==0x1111&&ptr(brain+0x40)==0x2222&&integer(sh+0x138)==1&&integer(sh+0x110)==5);
 unsigned last_made=made;setint(s+8,3000);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&made==last_made);
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);assert(follow_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 regs.rcx=op1;assert(receive_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 int surrender_command[3]={0,0,0};assert(native_apply_surrender((void*)sh,surrender_command)==0);setbyte(sh+0x151e,1);
 // Restored vanilla AI can end surrender; visibility alone must not grant control over a resisting HVT.
 setbyte(sh+0x151e,0);fake_sight=true;update_hvt((void*)sh);assert(!byte(sh+0x1520));setbyte(sh+0x151e,1);update_hvt((void*)sh);assert(byte(sh+0x1520)&&los_reacquisitions==1);assert(native_apply_surrender((void*)sh,surrender_command)==1);
 setbyte(sh+0x151f,1);setbyte(sh+0x1520,0);assert(native_apply_surrender((void*)sh,surrender_command)==1);update_hvt((void*)sh);fake_sight=false;setint(s+8,10000);update_hvt((void*)sh);setint(s+8,20000);update_hvt((void*)sh);assert(byte(sh+0x1520)&&stopped==1);
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 // Older controlled saves must not record BeingControlled as their original HVT behavior.
 setbyte(s+0x7e218,3);setbyte(sh+0x151f,0);setbyte(sh+0x151e,1);setbyte(sh+0x1520,1);
 setptr(brain+0x30,0xcccc);setptr(brain+0x38,0xcccc);setptr(brain+0x40,0xcccc);
 DK2ML_Regs init_regs={.rcx=sh};
 assert(human_init_pre(&init_regs,NULL)==DK2ML_CALL_ORIGINAL);
 init_regs.rcx=0;human_init_post(&init_regs,NULL);assert(!control_record(sh,false)->baseline);
 fake_sight=true;update_hvt((void*)sh);assert(control_record(sh,false)->baseline&&control_record(sh,false)->normal==0x1111);
 fake_sight=false;setint(s+8,21000);update_hvt((void*)sh);setint(s+8,22001);update_hvt((void*)sh);
 assert(!byte(sh+0x1520)&&ptr(brain+0x38)==0x1111&&ptr(brain+0x40)==0x2222);
 // The native initializer owns rcx after entry and may initialize a different brain.
 setbyte(s+0x7e218,4);init_regs.rcx=sh;human_init_pre(&init_regs,NULL);init_regs.rcx=op1;
 setptr(brain+8,op1);human_init_post(&init_regs,NULL);assert(!control_record(sh,false));
 setptr(brain+8,sh);setptr(brain+0x30,0x1234);setptr(brain+0x38,0x2345);setptr(brain+0x40,0x3456);
 human_init_post(&init_regs,NULL);
 const ControlRecord *initialized=control_record(sh,false);
 assert(initialized&&initialized->baseline&&initialized->current==0x1234&&initialized->normal==0x2345&&initialized->combat==0x3456);
 // Native rescue transitions the runtime type to 4. Preserve cuff/capture,
 // owner, fog and behaviors while dropping control; never reacquire after rescue.
 setbyte(s+0x7e218,5);fake_sight=true;setint(sh+0x138,1);setbyte(sh+0x151f,1);setbyte(sh+0x1520,1);
 setint(sh+0x110,4);setint(sh+0x13c,15);prepare_direct_order((void*)sh);assert(has_direct_order(sh));
 native_rescue_set_inactive((void*)sh);assert(integer(sh+0x138)==4);
 unsigned rescue_made=made,rescue_stopped=stopped;uintptr_t rescue_behavior=ptr(brain+0x38);
 regs.rcx=sh;before=regs;assert(inactive_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL&&!memcmp(&regs,&before,sizeof regs));
 assert(!byte(sh+0x1520)&&byte(sh+0x151f)&&integer(sh+0x138)==4&&!has_direct_order(sh));
 assert(integer(sh+0x13c)==15&&integer(sh+0x110)==4&&ptr(brain+0x38)==rescue_behavior&&made==rescue_made&&stopped==rescue_stopped);
 for(int ms=23000;ms<26000;ms+=100){setint(s+8,ms);update_hvt((void*)sh);assert(!byte(sh+0x1520));}
 assert(made==rescue_made&&hvt_gate((void*)sh,1)==1); // Cuffed/captured bookkeeping retained.
 assert(hvt_gate((void*)ch,0)==1); // Reject even a stale pre-rescue client control snapshot.
 assert(!(exercise_stub((void*)ch,gates[18].stub)&0x40)&&!(exercise_stub((void*)ch,gates[19].stub)&0x40));
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL&&follow_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 prepare_direct_order((void*)sh);assert(!has_direct_order(sh)&&made==rescue_made);
 // Frame cleanup uses native selection clearing once; never deselect a normal operator.
 uintptr_t input=(uintptr_t)calloc(1,32);assert(input);native_change_selection=fake_change_selection;
 setptr(image+0xfe8a68,input);setptr(c+0x2e8+42*8,ch);setint(input+8,42);
 deselect_rescued_hvt();assert(!integer(input+8)&&deselections==1);deselect_rescued_hvt();assert(deselections==1);
 setint(sh+0x138,1);setbyte(sh+0x1520,1);regs.rcx=sh;inactive_pre(&regs,NULL);assert(byte(sh+0x1520));
 setint(input+8,42);deselect_rescued_hvt();assert(integer(input+8)==42&&deselections==1);
 // Loaded already-rescued HVTs are handled by the existing update callback, too.
 native_rescue_set_inactive((void*)sh);setbyte(sh+0x151f,0);update_hvt((void*)sh);assert(!byte(sh+0x1520));
 setbyte(t+0x37d,0);setbyte(sh+0x1520,1);inactive_pre(&regs,NULL);assert(byte(sh+0x1520));setbyte(t+0x37d,1);
 setptr(image+layout->replay,1);inactive_pre(&regs,NULL);assert(byte(sh+0x1520));setptr(image+layout->replay,0);
 // Civilian control uses the same native path/selection infrastructure without surrender or faction conversion.
 setbyte(s+0x7e218,7);setint(t+0x100,3);setbyte(t+0x37d,0);setint(sh+0x138,3);
 setbyte(sh+0x151d,1);setbyte(sh+0x151e,0);setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);
 setbyte(ch+0x332,0);setbyte(ch+0x333,0);setint(sh+0x13c,8);setint(sh+0x110,2);
 setptr(brain+0x30,0x3333);setptr(brain+0x38,0x1111);setptr(brain+0x40,0x2222);
 fake_sight=false;update_hvt((void*)sh);assert(!byte(sh+0x1520));
 fake_sight=true;setbyte(sh+0x151d,0);update_hvt((void*)sh);assert(!byte(sh+0x1520));setbyte(sh+0x151d,1);
 update_hvt((void*)sh);assert(byte(sh+0x1520)&&!byte(sh+0x151e)&&!byte(sh+0x151f)&&integer(sh+0x138)==3&&integer(t+0x100)==3&&integer(sh+0x13c)==9);
 setbyte(ch+0x333,1);assert(hvt_gate((void*)ch,0)==0&&hvt_gate((void*)ch,4)==0);
 assert(hvt_gate((void*)sh,1)==0&&hvt_gate((void*)ch,2)==0);
 prepare_direct_order((void*)sh);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 regs.rcx=sh;follow_pre(&regs,NULL);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 prepare_direct_order((void*)sh);fake_sight=false;setint(s+8,30000);update_hvt((void*)sh);
 setint(s+8,31000);update_hvt((void*)sh);assert(byte(sh+0x1520));
 setint(s+8,31001);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&!has_direct_order(sh)&&integer(sh+0x13c)==8&&integer(sh+0x110)==2&&ptr(brain+0x38)==0x1111&&ptr(brain+0x40)==0x2222);
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 fake_sight=true;update_hvt((void*)sh);assert(byte(sh+0x1520)&&!byte(sh+0x151e));
 // Execute each new assembly gate: native arrest completion, default-action/wheel eligibility,
 // effective category register outputs, and suppression of the VIP rescue trigger.
 assert(!(exercise_stub((void*)sh,gates[21].stub)&0x40));
 assert(byte(sh+0x151e)&&byte(sh+0x151f)&&integer(sh+0x138)==3&&integer(t+0x100)==3);
 assert(!(exercise_stub((void*)ch,gates[22].stub)&0x40));
 *gates[23].resume=(void*)hvt_test_resume_ecx;assert(exercise_stub((void*)ch,gates[23].stub)==1);
 *gates[24].resume=(void*)hvt_test_resume_esi;assert(exercise_stub((void*)ch,gates[24].stub)==1);
 assert(!(exercise_stub((void*)ch,gates[25].stub)&0x40));
 native_vip_trigger=fake_vip_trigger;exercise_stub((void*)sh,gates[26].stub);assert(!vip_events);
 assert(hvt_gate((void*)ch,2)==1);fake_sight=false;setint(s+8,40000);update_hvt((void*)sh);setint(s+8,50000);update_hvt((void*)sh);assert(byte(sh+0x1520));
 // Civilians disabled: no new path eligibility, arrest mutation, or category conversion.
 startup_civilians=false;setbyte(sh+0x151e,0);setbyte(sh+0x151f,0);
 exercise_stub((void*)sh,gates[21].stub);assert(!byte(sh+0x151f));
 assert(hvt_gate((void*)ch,0)==3&&hvt_gate((void*)ch,4)==3);
 assert(exercise_stub((void*)ch,gates[23].stub)==3&&exercise_stub((void*)ch,gates[24].stub)==3);
 exercise_stub((void*)sh,gates[26].stub);assert(vip_events==1);startup_civilians=true;
 // Multiple players no longer disable civilian arrest or interaction routing.
 setint(c+0x290,2);exercise_stub((void*)sh,gates[21].stub);assert(byte(sh+0x151f));
 assert(hvt_gate((void*)ch,8)==1&&hvt_gate((void*)ch,7)==1);setint(c+0x290,1);
 // Dead and rescued civilians cannot regain selection or control.
 setfloat(sh+0x28,0);assert(!direct_eligible(sh));healthy(sh);
 native_rescue_set_inactive((void*)sh);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&hvt_gate((void*)ch,0)==3);
 puts("PASS: civilian discovery/LOS control without surrender; ownership, direct orders/Follow, strict LOS expiry, AI/ownership restoration, reacquisition, permanent cuffed control, identity preservation; six new real assembly stubs; disabled exclusions and multiplayer admission; native VIP event suppression; rescued civilian cleanup.");
 // Acquisition, retention, loaded-subject reevaluation, range setting changes and
 // cuff exemptions must work identically for HVTs and civilians.
 for(unsigned kind=0;kind<2;kind++){
  setbyte(s+0x7e218,(unsigned char)(20+kind));setint(t+0x100,kind?3:1);setbyte(t+0x37d,kind?0:1);setint(sh+0x138,kind?3:1);
  setbyte(sh+0x151d,1);setbyte(sh+0x151e,kind?0:1);setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);
  setptr(brain+0x30,0x3333);setptr(brain+0x38,0x1111);setptr(brain+0x40,0x2222);
  visibility_probe=fake_visibility;fake_sight=true;fake_in_range=false;limit_retention=false;setint(s+8,0);
  update_hvt((void*)sh);assert(!byte(sh+0x1520)); // Retention toggle never bypasses acquisition range.
  fake_in_range=true;update_hvt((void*)sh);assert(byte(sh+0x1520));prepare_direct_order((void*)sh);setint(sh+0x180,5);
  fake_in_range=false;setint(s+8,5000);update_hvt((void*)sh);assert(byte(sh+0x1520));
  limit_retention=true;setint(s+8,5100);update_hvt((void*)sh);
  for(unsigned pause=0;pause<20;pause++){setint(s+8,6100);update_hvt((void*)sh);assert(byte(sh+0x1520));}
  setint(s+8,6101);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&!has_direct_order(sh)&&integer(sh+0x180)==0);
  update_hvt((void*)sh);assert(!byte(sh+0x1520));fake_in_range=true;update_hvt((void*)sh);assert(byte(sh+0x1520)&&!has_direct_order(sh));
  fake_in_range=false;setint(s+8,6200);update_hvt((void*)sh);fake_in_range=true;setint(s+8,7000);update_hvt((void*)sh);
  fake_in_range=false;setint(s+8,7100);update_hvt((void*)sh);setint(s+8,8100);update_hvt((void*)sh);assert(byte(sh+0x1520));
  unlimited_distance=true;setint(s+8,8101);update_hvt((void*)sh);assert(byte(sh+0x1520)); // Live toggle cancels pending expiry.
  fake_sight=false;setint(s+8,8200);update_hvt((void*)sh);setint(s+8,9201);update_hvt((void*)sh);assert(!byte(sh+0x1520));
  fake_sight=true;unlimited_distance=false;setbyte(sh+0x151f,1);update_hvt((void*)sh);assert(byte(sh+0x1520));
  fake_sight=false;setint(s+8,20000);update_hvt((void*)sh);assert(byte(sh+0x1520)); // Cuffs bypass range AND sight.
  setbyte(sh+0x151f,0);fake_sight=true;setbyte(s+0x7e218,(unsigned char)(30+kind));
  setint(s+8,21000);update_hvt((void*)sh);setint(s+8,22001);update_hvt((void*)sh);assert(!byte(sh+0x1520)); // Loaded control beyond range is reevaluated.
 }
 fake_in_range=true;fake_sight=true;
 // Config defaults, validation, round trip and independence from restart-latched enable settings.
 assert(parse_control_distance(L"10")==10&&parse_control_distance(L"2.5")==2.5f);
 assert(parse_control_distance(L"12.34")==12.3f&&parse_control_distance(L"12.36")==12.4f);
 assert(parse_control_distance(L"30.08")==30.0f&&parse_control_distance(L"1.04")==1.0f);
 control_distance=12.36f;range_changed(NULL,NULL);assert(control_distance==12.4f);
 control_distance=50.0f;range_changed(NULL,NULL);assert(control_distance==30.0f);
 assert(parse_control_distance(L"nan")==10&&parse_control_distance(L"inf")==10&&parse_control_distance(L"bad")==10&&parse_control_distance(L"10garbage")==10);
 assert(parse_control_distance(L"-5")==1&&parse_control_distance(L"500")==30);
 wchar_t test_dir[MAX_PATH];assert(GetCurrentDirectoryW(MAX_PATH,test_dir));assert(GetTempFileNameW(test_dir,L"r5r",0,settings));
 load_range_settings();assert(control_distance==10&&limit_retention&&!unlimited_distance);
 control_distance=17.5f;limit_retention=false;unlimited_distance=true;range_changed(NULL,NULL);
 control_distance=10;limit_retention=true;unlimited_distance=false;load_range_settings();assert(control_distance==17.5f&&!limit_retention&&unlimited_distance);
 assert(enabled&&civilian_enabled);assert(DeleteFileW(settings));settings[0]=0;control_distance=10;limit_retention=true;unlimited_distance=false;
 puts("PASS: inclusive 10m ground range; same-operator sight/range; handoff; HVT/civilian acquisition, retention toggle, pause/grace, route cancellation, reacquisition and loaded control; cuff exemption; live unlimited setting still requires sight; defaults, malformed values and config round trip.");
 // List/cycling preferences must never change direct map input or control state.
 assert(show_hvts_in_list&&!show_civilians_in_list);
 setbyte(sh+0x151d,1);setbyte(sh+0x1520,1);setbyte(ch+0x333,1);setbyte(ch+0x332,1);
 for(unsigned mask=0;mask<4;mask++){
  show_hvts_in_list=(mask&1)!=0;show_civilians_in_list=(mask&2)!=0;
  for(unsigned kind=0;kind<2;kind++){
   setint(t+0x100,kind?3:1);setbyte(t+0x37d,kind?0:1);setint(sh+0x138,kind?3:1);
   for(unsigned cuffed=0;cuffed<2;cuffed++){
    setbyte(sh+0x151f,(unsigned char)cuffed);bool shown=kind?show_civilians_in_list:show_hvts_in_list;
    for(unsigned site=18;site<=19;site++)assert(!!(exercise_stub((void*)ch,gates[site].stub)&0x40)==shown);
    for(unsigned site=0;site<6;site++)assert(exercise_stub((void*)ch,gates[site].stub)&0x40);
    assert(exercise_stub((void*)ch,gates[17].stub)&0x40); // Selection circles stay available.
    assert(byte(sh+0x1520)&&integer(sh+0x138)==(kind?3:1)&&integer(t+0x100)==(kind?3:1));
   }
  }
 }
 // Showing a subject still requires ordinary control eligibility, and never admits a resisting ordinary enemy.
 show_hvts_in_list=true;show_civilians_in_list=true;setbyte(ch+0x333,0);assert(!(exercise_stub((void*)ch,gates[18].stub)&0x40));setbyte(ch+0x333,1);
 setint(t+0x100,1);setbyte(t+0x37d,0);assert(!(exercise_stub((void*)ch,gates[18].stub)&0x40));
 setint(t+0x100,0);show_hvts_in_list=false;show_civilians_in_list=false;assert(exercise_stub((void*)ch,gates[18].stub)&0x40); // Native operators unaffected.
 assert(GetTempFileNameW(test_dir,L"r5l",0,settings));load_list_settings();assert(show_hvts_in_list&&!show_civilians_in_list);
 show_hvts_in_list=false;show_civilians_in_list=true;show_hostages_in_list=false;list_changed(NULL,NULL);show_hvts_in_list=true;show_civilians_in_list=false;show_hostages_in_list=true;
 load_list_settings();assert(!show_hvts_in_list&&show_civilians_in_list&&!show_hostages_in_list);assert(control_distance==10&&limit_retention&&!unlimited_distance);
 assert(DeleteFileW(settings));settings[0]=0;show_hvts_in_list=true;show_civilians_in_list=false;show_hostages_in_list=true;
 puts("PASS: independent HVT/civilian list defaults and persistence; all four option combinations through actual portrait/cycling assembly bridges, cuffed/uncuffed; map selection/path and selection-circle gates remain available; noncontrolled subjects and ordinary enemies excluded, native operator list unchanged.");
 // The real bridge supplies an exemption only to the native duplicate check.
 extern void hvt_test_resume_r8d(void);
 unsigned char waypoint[0x190]={0};uintptr_t w=(uintptr_t)waypoint;
 *gates[27].resume=(void*)hvt_test_resume_r8d;
 setint(w,41);setint(w+4,42);setint(w+0x140,42);
 setint(sh+0x138,1);setint(t+0x100,1);setbyte(t+0x37d,1);
 setbyte(sh+0x151e,1);setbyte(sh+0x151f,0);setbyte(sh+0x1520,1);
 setint(w+0x13c,6);assert(exercise_stub(waypoint,gates[27].stub)==13);
 setint(w+0x13c,41);assert(exercise_stub(waypoint,gates[27].stub)==41);
 setint(w+0x13c,6);setint(w,5);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setint(w,41);setbyte(sh+0x151f,1);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setbyte(sh+0x151f,0);setint(c+0x290,2);assert(exercise_stub(waypoint,gates[27].stub)==13);setint(c+0x290,1);
 puts("HVT arrest duplicate gate: PASS (look pin exempt; duplicate arrest, other orders and cuffed retain native classification; multiplayer admitted)");
 setint(t+0x100,3);setint(sh+0x138,3);setbyte(sh+0x151e,0);
 startup_civilians=true;
 assert(exercise_stub(waypoint,gates[27].stub)==13);
 setint(w+0x13c,41);assert(exercise_stub(waypoint,gates[27].stub)==41);
 setint(w+0x13c,6);setbyte(sh+0x151f,1);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setbyte(sh+0x1520,1);startup_civilians=false;assert(exercise_stub(waypoint,gates[27].stub)==6);
 startup_civilians=true;
 puts("Civilian arrest duplicate gate: PASS (controlled uncuffed civilian look pin exempt; duplicate cuff rejected)");
 setint(w,44);setint(t+0x100,2);setint(sh+0x138,2);setbyte(sh+0x1520,0);
 assert(exercise_stub(waypoint,gates[27].stub)==13);
 setint(w+0x13c,44);assert(exercise_stub(waypoint,gates[27].stub)==44);
 setint(w+0x13c,6);setint(w+0x140,43);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setint(w+0x140,42);setbyte(sh+0x1520,1);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setbyte(sh+0x1520,0);setint(sh+0x138,4);assert(exercise_stub(waypoint,gates[27].stub)==6);
 setint(sh+0x138,2);setint(w,41);assert(exercise_stub(waypoint,gates[27].stub)==6);
 puts("Free Hostage duplicate gate: PASS (look pin exempt; duplicate freeing, different target, freed/extracted hostage, and wrong interaction retain native classification)");
 *gates[30].resume=(void*)hvt_test_resume;
 // Native freedom gates command and roster admission. Staying out of sight
 // never revokes a freed hostage's control, and native extraction retires it.
 setbyte(s+0x7e218,100);setint(t+0x100,2);setint(sh+0x138,2);
 setbyte(sh+0x151f,0);setbyte(sh+0x151e,0);setbyte(ch+0x332,0);
 setbyte(sh+0x1520,0);setbyte(ch+0x333,0);setint(sh+0x13c,0);
 show_civilians_in_list=false;show_hvts_in_list=false;fake_sight=false;
 assert(hvt_gate((void*)ch,4)==0&&hvt_gate((void*)ch,0)==2);
 assert(exercise_stub((void*)ch,gates[30].stub)&0x40);
 hvt_return_113_30=(void*)hvt_test_resume_113_30;
 layout=&layout_113;
 // The modern session fields are initialized in the same fixture.
 uint64_t modern_flags=exercise_hostage_drag_113((void*)ch,(void*)t);
 assert(modern_flags&&(modern_flags&0x40)==(exercise_stub((void*)ch,gates[30].stub)&0x40));
 layout=&layout_112;
 unsigned hostage_made=made,hostage_stopped=stopped;
 update_hvt((void*)sh);assert(made==hostage_made&&integer(sh+0x13c)==0&&!direct_eligible(sh));
 setbyte(sh+0x1520,1);setbyte(ch+0x333,1);update_hvt((void*)sh);
 assert(integer(sh+0x13c)==1&&direct_eligible(sh)&&hvt_gate((void*)ch,0)==0);
 assert(!(exercise_stub((void*)ch,gates[30].stub)&0x40));
 setint(c+0x290,2);assert(!(exercise_stub((void*)ch,gates[30].stub)&0x40));
 setint(c+0x290,1);
 startup_hostages=false;assert(exercise_stub((void*)ch,gates[30].stub)&0x40);
 startup_hostages=true;
 assert(exercise_stub((void*)ch,gates[18].stub)&0x40);
 assert(exercise_stub((void*)ch,gates[19].stub)&0x40);
 show_hostages_in_list=false;
 assert(!(exercise_stub((void*)ch,gates[18].stub)&0x40));
 assert(!(exercise_stub((void*)ch,gates[19].stub)&0x40));
 assert(hvt_gate((void*)ch,0)==0);
 show_hostages_in_list=true;
 assert(hvt_gate((void*)sh,1)==1&&hvt_gate((void*)ch,2)==1);
 prepare_direct_order((void*)sh);assert(has_direct_order(sh));
 setint(s+8,90000);update_hvt((void*)sh);setint(s+8,100000);update_hvt((void*)sh);
 assert(byte(sh+0x1520)&&has_direct_order(sh)&&stopped==hostage_stopped);
 // 114-B evacuation must hand control back to native AI even when the
 // evacuation command itself was the first player waypoint request.
 layout=&layout_114_b;
 DK2ML_Regs evac={0},think={0};evac.rcx=sh;think.rcx=brain;
 set_direct_order(sh,false);
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&!has_direct_order(sh));
 native_make=fake_make;
 assert(player_action_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 assert(npc_pre(&think,NULL)==DK2ML_SKIP_ORIGINAL);
 // Do not touch the live path while its action waypoint is executing.
 stop_fn evac_old_stop=native_stop;
 native_stop=fake_stop_transition;native_send_waypoints_113=fake_send_transition;
 unsigned evac_stops=transition_stops,evac_sends=transition_sends;
 setint(sh+0x180,4);setint(sh+0x198,2);setint(sh+0x15c,1);
 int owner_before_exit=integer(sh+0x13c),path_before_exit=integer(sh+0x180);
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&!has_direct_order(sh));
 assert(integer(sh+0x180)==path_before_exit&&transition_stops==evac_stops&&transition_sends==evac_sends);
 assert(npc_pre(&think,NULL)==DK2ML_CALL_ORIGINAL&&byte(sh+0x1520));
 assert(integer(sh+0x13c)==owner_before_exit&&!integer(sh+0x180)&&!integer(sh+0x198)&&!integer(sh+0x15c));
 assert(transition_stops==evac_stops+1&&transition_sends==evac_sends+1);
 // The synchronization is one-shot; never clear the new native evacuation path.
 setint(sh+0x180,3);
 assert(npc_pre(&think,NULL)==DK2ML_CALL_ORIGINAL&&integer(sh+0x180)==3&&transition_stops==evac_stops+1);
 // Even if native cleanup emptied the server route, publish its empty state.
 assert(player_action_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 setint(sh+0x180,0);
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL);
 assert(npc_pre(&think,NULL)==DK2ML_CALL_ORIGINAL&&transition_sends==evac_sends+2);
 // A manual order superseding evacuation cancels the pending synchronization.
 assert(player_action_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL);
 assert(player_action_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 setint(sh+0x180,2);
 assert(npc_pre(&think,NULL)==DK2ML_SKIP_ORIGINAL&&integer(sh+0x180)==2&&transition_sends==evac_sends+2);
 assert(!control_record(sh,false)->evacuation_path_sync);
 native_stop=evac_old_stop;native_send_waypoints_113=NULL;
 // A later explicit manual order can still take back control. The route
 // decoder must skip the evacuation prefix, just as it skips Follow's.
 assert(player_action_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 assert(control_record(sh,false)->follow_handoff&&!control_record(sh,false)->evacuation_handoff);
 setint(sh+0x180,6);setint(sh+0x15c,0);
 hvt_finish_main_path_114_b(sh+0x1a0,3,2);assert(integer(sh+0x15c)==0);
 hvt_finish_main_path_114_b(sh+0x148,3,0);assert(integer(sh+0x15c)==0);
 hvt_finish_main_path_114_b(sh+0x148,3,2);assert(integer(sh+0x15c)==3&&!control_record(sh,false)->follow_handoff);
 hvt_finish_main_path_114_b(sh+0x148,4,1);assert(integer(sh+0x15c)==3);
 // Evacuation entered without an earlier manual order also hands off once.
 set_direct_order(sh,false);assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL);
 assert(control_record(sh,false)->evacuation_handoff);
 assert(player_action_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 setint(sh+0x15c,4);hvt_finish_main_path_114_b(sh+0x148,2,2);
 assert(integer(sh+0x15c)==4&&!control_record(sh,false)->follow_handoff);
 setptr(image+layout->replay,1);
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 setptr(image+layout->replay,0);
 setint(t+0x100,3);setint(sh+0x138,3);
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 setint(t+0x100,2);setint(sh+0x138,2);
 layout=&layout_114;
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&has_direct_order(sh));
 layout=&layout_114_b;
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&!has_direct_order(sh));
 // Native rescue changes the type before CleanupForInactive. Both tally
 // gates must still see the freed bit while the command paths reject type 4.
 prepare_direct_order((void*)sh);assert(has_direct_order(sh));
 native_rescue_set_inactive((void*)sh);
 assert(inactive_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL);
 update_hvt((void*)sh);
 assert(integer(sh+0x138)==4&&byte(sh+0x1520)&&!has_direct_order(sh));
 assert(!(exercise_stub((void*)sh,hvt_stub_114_b_count1)&0x40));
 assert(!(exercise_stub((void*)sh,hvt_stub_114_b_count2)&0x40));
 assert(!direct_eligible(sh)&&hvt_gate((void*)ch,0)==2);
 assert(npc_pre(&think,NULL)==DK2ML_CALL_ORIGINAL);
 setbyte(sh+0x1520,0); // Preserve native classification for a hostage that was never freed.
 assert(inactive_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL);
 assert(exercise_stub((void*)sh,hvt_stub_114_b_count2)&0x40);
 layout=&layout_112;
 setbyte(sh+0x1520,1);
 puts("114-B hostage evacuation handoff and rescue tally: PASS.");
 native_rescue_set_inactive((void*)sh);update_hvt((void*)sh);
 assert(!byte(sh+0x1520)&&!has_direct_order(sh)&&hvt_gate((void*)ch,0)==2);
 assert(exercise_stub((void*)ch,gates[30].stub)&0x40);
 startup_hostages=false;assert(hvt_gate((void*)ch,4)==2);startup_hostages=true;
 puts("Freed hostage regression: PASS (native freedom, roster, permanent control, extraction, independent setting)");
 DK2ML_API loader={0};loader.apiVersion=3;loader.GetEnumValue=fake_enum;loader.GetConfigDir=fake_dir;loader.Log=fake_log;loader.ResolveSymbol=fake_resolve;loader.CreateSafeHook=fake_hook;loader.EnableHook=fake_enable;loader.AddOption=fake_option;loader.Subscribe=fake_subscribe;loader.PublishInterface=fake_publish;
 assert(DK2ML_PluginInit(&loader,NULL)==0&&hook_created==8&&hook_enabled==8&&subscribed==1&&options==12);
 hostage_enabled=false;civilian_enabled=false;*(bool*)saved_option.value=false;saved_option.onChange(&saved_option,NULL);assert(startup_enabled&&!enabled);
 assert(DK2ML_PluginInit(&loader,NULL)==0&&!startup_enabled&&hook_created==8&&hook_enabled==8&&subscribed==1&&options==24);
 draw_module_settings();assert(range_sliders==1);
 assert(!strcmp(DK2ML_PluginManifest.name,"Control HVTs")&&!strcmp(DK2ML_PluginManifest.author,"Rake5000"));
 puts("PASS: rescued HVT control/portrait removal, native inactive-state fixture, selected HVT deselection, stale command rejection, no post-rescue reacquisition and captured-state preservation; control-independent direct geometry LOS, empty visibility lists, stable control over 5s, wall/cone/range/darkness/NVG checks; LOS timer, pause, clock wrap, multiple operators, death/VIP exclusion, AI restoration, path cancellation, stale-order rejection, conditional reacquisition and permanent cuffed control; all 21 real assembly stubs execute; zero-capacity Path::AddToPath rejection reproduced using native instructions; native path preparation permits points; portrait/cycle selection enabled; native captive route-clearing block reproduced and suppressed only for explicit player orders; Follow restores captive AI; extracted native player-ownership selection gate passes after granting control; HVT-only discovery/surrender/control gates, cuff-dependent capture/extraction/arrest UI, native non-HVT behavior, session exclusion one-time authoritative unlock, Modloader init/metadata/options, and restart-latched enable setting.");
 return 0;
}
