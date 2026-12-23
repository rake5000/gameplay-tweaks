#include "hvt_control.c"
static void restore(void){
 unsigned count;Patch *table=active_gates(&count);
 for(unsigned i=0;i<count;i++){Patch*p=table+i;if(p->applied&&matches(image+p->rva,p->replacement,p->size)){if(write_code(image+p->rva,p->original,p->size))p->applied=false;}}
 installed=false;
}

#include <assert.h>
#include <stdlib.h>
extern uint64_t exercise_stub(void*,void(*)(void));
extern uint64_t exercise_constructor_115(void*);
extern void hvt_test_resume_constructor_115(void);
extern void hvt_test_resume(void);
extern bool native_owner_allows_selection(void*,void*);
extern int native_clear_route(void*);
extern bool native_path_has_room(void*);
extern int native_apply_surrender(void*,const int*);
extern void native_rescue_set_inactive(void*);
extern void hvt_test_resume_ecx(void),hvt_test_resume_esi(void);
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
static void *fake_ui_resolve(const char *name){assert(name);return NULL;}
static bool fake_checkbox(const char *label,bool *value){assert(label&&value);return false;}
static void fake_text(const char *format,...){assert(format);}
static unsigned range_sliders;
static bool fake_slider(const char *label,int type,void *value,const void *low,const void *high,const char *format,int flags){assert(label&&type==4&&value==&control_distance&&*(const float*)low==1&&*(const float*)high==30&&format&&!flags);range_sliders++;return false;}
static void *fake_create_waypoint_button(void *context,const void *row,int variant,const void *custom){
 assert(context==(void*)1&&!custom);
 int action=integer((uintptr_t)row);
 assert(action==8||action==9||action==0x30||action==0x2d||action==0x31);
 assert(variant==0);
 return (void*)(uintptr_t)action;
}
static void count_activity(void *brain,bool forced){(void)brain;assert(forced);++made;}
static void send_waypoints(void *human){assert(human);}
static unsigned civilian_crouches;
static void fake_queue_crouch(void *human,bool crouch){
 uintptr_t h=(uintptr_t)human;
 assert(crouch&&civilian_template(h)&&byte(h+0x1520)&&integer(h+0x180)==0);
 civilian_crouches++;
}
static void check_make_controllable(void){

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
 native_stop_activity_113=NULL;
 puts("NPC 1.16 control grant: PASS (native fog/control, behavior, priority, activity cleanup, non-NPC and missing brain).");
}
static void check_subject_wheel(uintptr_t c,uintptr_t ch,uintptr_t t,uintptr_t cv){
 unsigned char rows[4*0x10c]={0},trooper[0x30]={0},trooper_template[0x104]={0};
 void *buttons[4]={0};
 int count=0;
 setptr(image+0x1117298,(uintptr_t)rows);
 setint(image+0x11172a0,4);
 setint((uintptr_t)rows,8);
 setint((uintptr_t)rows+0x10c,9);
 setint((uintptr_t)rows+2*0x10c,0x30);
 setint((uintptr_t)rows+3*0x10c,0x31);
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
  if(category==2)assert(buttons[2]==(void*)0x31);
  setint(ch+0xf18,43);
  count=0;
  assert(hvt_subject_wheel(ch,(void*)1,buttons,&count));
  assert(count==(category==2?4:3)&&buttons[2]==(void*)0x30);
  if(category==2)assert(buttons[3]==(void*)0x31);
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
 setptr(image+0x1117298,0);
 setint(image+0x11172a0,0);
 setptr(c+0x2e8+43*8,0);
 puts("Controlled subject wheel: PASS (three categories, conditional Stop Following, regular trooper fallback).");
}
/* The new bridges deliberately receive different native registers. The
   114-B caller fixture supplies the synthetic native return address. */
extern void hvt_test_resume_r13d(void);
static void check_constructor_115(void){

 void *old_resume=hvt_return_115_constructor;
 bool old_hvts=startup_hvts,old_civilians=startup_civilians,old_hostages=startup_hostages;
 unsigned char human[0x10c0]={0},tmpl[0x400]={0};
 uintptr_t h=(uintptr_t)human,t=(uintptr_t)tmpl;
 setptr(h+0x20,t);

 startup_hvts=startup_civilians=startup_hostages=true;
 hvt_return_115_constructor=(void*)hvt_test_resume_constructor_115;
 unsigned count;Patch *table=active_gates(&count);unsigned found=0;
 static const unsigned char expected[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
 for(unsigned i=0;i<count;i++){
  assert(table[i].rva!=0xb60b4);
  if(table[i].stub==hvt_stub_115_constructor){
   assert(table[i].rva==0xb8684&&table[i].size==sizeof expected);
   assert(table[i].rva+table[i].size==0xb868b&&!memcmp(table[i].original,expected,sizeof expected));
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
 hvt_return_115_constructor=old_resume;
 puts("NPC 1.16 path allocation gate: PASS (correct site, nonzero R13D, live register preservation, native category fallback).");
}
static void check_current_installer(void){
 uintptr_t saved_image=image;bool saved_installed=installed;
 installed=false;
 unsigned count;Patch *table=active_gates(&count);assert(count==27);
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
 image=saved_image;installed=saved_installed;
 printf("NPC 1.%u transactional patch installer: PASS (%u guards, no partial install, relays, resumes, rollback).\n",15u,count);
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
 stop_fn old_stop=native_stop;
 unsigned char human[0x1558]={0},brain_data[0x178]={0};
 uintptr_t h=(uintptr_t)human,b=(uintptr_t)brain_data;
 setptr(h+0x14c0,b);setptr(b+0x78,h);setint(b+0x10,1);
 setbyte(h+0x1520,1);setint(h+0x180,4);setint(h+0x198,2);setint(h+0x15c,1);
 native_stop=fake_stop_transition;native_send_waypoints_113=fake_send_transition;
 clear_transition_path_113(h);
 assert(transition_stops==1&&transition_sends==1&&!integer(h+0x180)&&!integer(h+0x198)&&!integer(h+0x15c));
 // The native conditional send does nothing for an already empty server route.
 clear_transition_path_113(h);
 assert(transition_stops==2&&transition_sends==2);
 setptr(b+0x78,0);clear_transition_path_113(h);
 assert(transition_stops==2&&transition_sends==2);
 native_stop=old_stop;native_send_waypoints_113=NULL;
 puts("NPC 1.16 path transition: PASS (native clearing, empty-route sync, invalid brain rejection).");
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
static void test_eye_params(const void *observer,SightVec3 *pos,SightVec3 *dir,SightFov *fov){
 *pos=(SightVec3){1,2,3};*dir=(SightVec3){1,0,0};*fov=(SightFov){*(const float*)observer,10,1};
}
static void test_visibility_bounds(void){
 float target[64]={0},degrees=90;SightEye eye;SightVec2 front={1,0},back={-1,0};
 target[0xe8/4]=0.5f;target[0x9c/4]=2;
 native_get_eye_params=test_eye_params;fill_eye(&eye,&degrees);
 assert(eye.pos.z==3&&fabsf(eye.min_dot-0.70710678f)<0.00001f);
 assert(could_see(&eye,0,target,&back,1.99f)&&!could_see(&eye,0,target,&back,2));
 assert(could_see(&eye,0,target,&front,10)&&!could_see(&eye,0,target,&front,10.01f));
 degrees=180;fill_eye(&eye,&degrees);assert(could_see(&eye,0,target,&back,10));
}
int main(void){
 test_visibility_bounds();
 DK2ML_API settings_api={.ResolveSymbol=fake_ui_resolve};
 api=&settings_api;imgui_checkbox=fake_checkbox;imgui_text=fake_text;imgui_slider=fake_slider;imgui_float_type=4;
 draw_module_settings();assert(range_sliders==1);api=NULL;
 test_behavior_lookup_115();
 check_transition_path_113();
 check_current_installer();
 check_constructor_115();
 check_make_controllable();
 image=(uintptr_t)calloc(1,0x1586000);assert(image);visibility_probe=fake_visibility;native_stop=fake_stop;native_find_behavior=fake_find;hvt_default_key.hash=behavior_hash("HVT");hvt_combat_key.hash=behavior_hash("HVT Combat");controlled_key.hash=behavior_hash("BeingControlled");
 client_slot=image+0x110ede0;server_slot=image+0x1110df8;input_slot=image+0x10e4870;
 client_type=image+0xb32d0;server_type=image+0x2dbda0;
 uintptr_t c=(uintptr_t)calloc(1,0x108000),s=(uintptr_t)calloc(1,0x7f000),ch=(uintptr_t)calloc(1,0x10c0),sh=(uintptr_t)calloc(1,0x1558),t=(uintptr_t)calloc(1,0x400),cv=(uintptr_t)calloc(1,32),sv=(uintptr_t)calloc(1,32);
 assert(c&&s&&ch&&sh&&t&&cv&&sv);
 setptr(image+0x110ede0,c);setptr(image+0x1110df8,s);setint(c+0x7e208,8);setint(c+0x290,1);setptr(c+0x28,1);setptr(s+0x28,1);
 setptr(ch,cv);setptr(sh,sv);setptr(cv+8,image+0xb32d0);setptr(sv+8,image+0x2dbda0);setptr(ch+0x20,t);setptr(sh+0x20,t);setint(t+0x100,1);setbyte(t+0x37d,1);healthy(ch);healthy(sh);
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
 setbyte(sh+0x151f,1);assert(hvt_gate((void*)sh,1)==1);assert(hvt_gate((void*)ch,2)==1);
 setbyte(ch+0x331,0);assert(hvt_gate((void*)ch,0)==0);setbyte(ch+0x331,1);
 setbyte(ch+0x332,0);assert(hvt_gate((void*)ch,0)==1);setbyte(ch+0x332,1);
 setbyte(ch+0x333,0);assert(hvt_gate((void*)ch,0)==1);setbyte(ch+0x333,1);
 setbyte(t+0x37d,0);assert(hvt_gate((void*)ch,0)==1);assert(hvt_gate((void*)sh,1)==1);setbyte(t+0x37d,1);
 setint(t+0x100,0);assert(hvt_gate((void*)ch,0)==0);setint(t+0x100,1);
 setint(c+0x290,2);assert(hvt_gate((void*)ch,0)==0);assert(hvt_gate((void*)ch,2)==1);setint(c+0x290,1);
 setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);installed=true;native_stop_activity_113=count_activity;native_send_waypoints_113=send_waypoints;native_queue_crouch=fake_queue_crouch;
 setbyte(sh+0x151d,0);update_hvt((void*)sh);assert(!made);setbyte(sh+0x151d,1);
 setbyte(sh+0x151e,0);update_hvt((void*)sh);assert(!made);setbyte(sh+0x151e,1);
 update_hvt((void*)sh);assert(integer(sh+0x13c)==1);setint(ch+0x32c,integer(sh+0x13c));assert(native_owner_allows_selection((void*)ch,(void*)c));assert(made==1&&byte(sh+0x1520)&&!byte(sh+0x151f)&&integer(sh+0x138)==1);
 update_hvt((void*)sh);assert(made==1&&!civilian_crouches);
 // Existing native-control/cuffed saves still need ownership assigned; retain other owner bits.
 setint(sh+0x13c,8);setbyte(sh+0x151f,1);update_hvt((void*)sh);assert(made==1&&integer(sh+0x13c)==9);
 setint(c+0x10583c,2);update_hvt((void*)sh);assert(integer(sh+0x13c)==13);setint(ch+0x32c,13);assert(native_owner_allows_selection((void*)ch,(void*)c));
 setint(c+0x10583c,1);assert(!native_owner_allows_selection((void*)ch,(void*)c));
 setint(c+0x10583c,4);setint(sh+0x13c,0);update_hvt((void*)sh);assert(!integer(sh+0x13c));
 setint(c+0x10583c,0);setint(c+0x290,2);update_hvt((void*)sh);assert(integer(sh+0x13c)==1);setint(c+0x290,1);
 setbyte(sh+0x151f,0);
 assert(!hvt_gate((void*)sh,1));
 DK2ML_Regs regs={0},before;regs.rcx=sh;regs.r8=0x12345678;regs.xmm[3].lo=0x87654321;before=regs;
 assert(update_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);assert(!memcmp(&regs,&before,sizeof regs));
 setptr(brain+8,sh);setptr(sh+0x14c0,brain);
 set_direct_order(sh,false);regs.rcx=brain;before=regs;setint(sh+0x180,5);
 assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);assert(native_clear_route((void*)sh)==5&&integer(sh+0x180)==0);
 prepare_direct_order((void*)sh);setint(sh+0x180,5);assert(npc_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL&&integer(sh+0x180)==5);assert(!memcmp(&regs,&before,sizeof regs));
 unsigned made_before=made;prepare_direct_order((void*)sh);assert(made==made_before);
 regs.rcx=sh;assert(follow_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 check_subject_wheel(c,ch,t,cv);
 prepare_direct_order((void*)sh);
 setint(sh+0x15c,0);setint(sh+0x180,5);
 hvt_finish_follow_handoff(sh,3,2,1);assert(integer(sh+0x15c)==0);
 hvt_finish_follow_handoff(sh,3,0,0);assert(integer(sh+0x15c)==0);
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
 setfloat(image+0x8b4594,7);setfloat(sh+0x6c,5);setint(sh+0x1510,1);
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
 update_hvt((void*)sh);assert(byte(sh+0x1520));prepare_direct_order((void*)sh);setint(sh+0x180,5);stopped=0;
 fake_sight=false;setint(s+8,100);update_hvt((void*)sh);setint(s+8,1100);update_hvt((void*)sh);assert(byte(sh+0x1520));
 setint(s+8,1101);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&!byte(sh+0x151f)&&byte(sh+0x151e)&&stopped==1&&!has_direct_order(sh)&&integer(sh+0x180)==0);
 assert(ptr(brain+0x30)==0x3333&&ptr(brain+0x38)==0x1111&&ptr(brain+0x40)==0x2222&&integer(sh+0x138)==1&&integer(sh+0x110)==5);
 unsigned last_made=made;setint(s+8,3000);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&made==last_made);
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);assert(follow_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 regs.rcx=op1;assert(receive_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 int surrender_command[3]={0,0,0};assert(native_apply_surrender((void*)sh,surrender_command)==0);setbyte(sh+0x151e,1);
 // Restored vanilla AI can end surrender; visibility alone must not grant control over a resisting HVT.
 setbyte(sh+0x151e,0);fake_sight=true;update_hvt((void*)sh);assert(!byte(sh+0x1520));setbyte(sh+0x151e,1);update_hvt((void*)sh);assert(byte(sh+0x1520)&&los_reacquisitions==1);assert(native_apply_surrender((void*)sh,surrender_command)==1);
 setbyte(sh+0x151f,1);setbyte(sh+0x1520,0);assert(native_apply_surrender((void*)sh,surrender_command)==1);update_hvt((void*)sh);unsigned cuffed_stops=stopped;fake_sight=false;setint(s+8,10000);update_hvt((void*)sh);setint(s+8,20000);update_hvt((void*)sh);assert(byte(sh+0x1520)&&stopped==cuffed_stops);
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
 unsigned rescue_made=made,rescue_stopped=stopped;
 int rescue_owner=integer(sh+0x13c),rescue_fog=integer(sh+0x110);
 uintptr_t rescue_behavior=ptr(brain+0x38);
 regs.rcx=sh;hvt_rescue_115((void*)sh);
 assert(!byte(sh+0x1520)&&byte(sh+0x151f)&&integer(sh+0x138)==4&&!has_direct_order(sh));
 assert(integer(sh+0x13c)==rescue_owner&&integer(sh+0x110)==rescue_fog&&ptr(brain+0x38)==rescue_behavior&&made==rescue_made&&stopped==rescue_stopped);
 for(int ms=23000;ms<26000;ms+=100){setint(s+8,ms);update_hvt((void*)sh);assert(!byte(sh+0x1520));}
 assert(made==rescue_made&&hvt_gate((void*)sh,1)==1); // Cuffed/captured bookkeeping retained.
 assert(hvt_gate((void*)ch,0)==1); // Reject even a stale pre-rescue client control snapshot.
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL&&follow_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 prepare_direct_order((void*)sh);assert(!has_direct_order(sh)&&made==rescue_made);
 // Frame cleanup uses native selection clearing once; never deselect a normal operator.
 uintptr_t input=(uintptr_t)calloc(1,32);assert(input);native_change_selection=fake_change_selection;
 setptr(image+0x10e4870,input);setptr(c+0x2e8+42*8,ch);setint(input+8,42);
 deselect_rescued_hvt();assert(!integer(input+8)&&deselections==1);deselect_rescued_hvt();assert(deselections==1);
 setint(sh+0x138,1);setbyte(sh+0x1520,1);regs.rcx=sh;hvt_rescue_115((void*)sh);assert(byte(sh+0x1520));
 setint(input+8,42);deselect_rescued_hvt();assert(integer(input+8)==42&&deselections==1);
 // Loaded already-rescued HVTs are handled by the existing update callback, too.
 native_rescue_set_inactive((void*)sh);setbyte(sh+0x151f,0);update_hvt((void*)sh);assert(!byte(sh+0x1520));
 setbyte(t+0x37d,0);setbyte(sh+0x1520,1);hvt_rescue_115((void*)sh);assert(byte(sh+0x1520));setbyte(t+0x37d,1);
 setptr(image+layout->replay,1);hvt_rescue_115((void*)sh);assert(byte(sh+0x1520));setptr(image+layout->replay,0);
 // Civilian control uses the same native path/selection infrastructure without surrender or faction conversion.
 setbyte(s+0x7e218,7);setint(t+0x100,3);setbyte(t+0x37d,0);setint(sh+0x138,3);
 setbyte(sh+0x151d,1);setbyte(sh+0x151e,0);setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);
 setbyte(ch+0x332,0);setbyte(ch+0x333,0);setint(sh+0x13c,8);setint(sh+0x110,2);
 setptr(brain+0x30,0x3333);setptr(brain+0x38,0x1111);setptr(brain+0x40,0x2222);
 fake_sight=false;update_hvt((void*)sh);assert(!byte(sh+0x1520));
 fake_sight=true;setbyte(sh+0x151d,0);update_hvt((void*)sh);assert(!byte(sh+0x1520));setbyte(sh+0x151d,1);
 assert(!civilian_crouches);
 update_hvt((void*)sh);assert(byte(sh+0x1520)&&!byte(sh+0x151e)&&!byte(sh+0x151f)&&integer(sh+0x138)==3&&integer(t+0x100)==3&&integer(sh+0x13c)==9);
 assert(civilian_crouches==1);
 update_hvt((void*)sh);assert(civilian_crouches==1);
 setbyte(ch+0x333,1);assert(hvt_gate((void*)ch,0)==0&&hvt_gate((void*)ch,4)==0);
 assert(hvt_gate((void*)sh,1)==0&&hvt_gate((void*)ch,2)==0);
 prepare_direct_order((void*)sh);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 regs.rcx=sh;follow_pre(&regs,NULL);regs.rcx=brain;assert(npc_pre(&regs,NULL)==DK2ML_CALL_ORIGINAL);
 prepare_direct_order((void*)sh);fake_sight=false;setint(s+8,30000);update_hvt((void*)sh);
 setint(s+8,31000);update_hvt((void*)sh);assert(byte(sh+0x1520));
 setint(s+8,31001);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&!has_direct_order(sh)&&integer(sh+0x13c)==8&&integer(sh+0x110)==2&&ptr(brain+0x38)==0x1111&&ptr(brain+0x40)==0x2222);
 regs.rcx=sh;regs.r8=0x21;assert(receive_pre(&regs,NULL)==DK2ML_SKIP_ORIGINAL);
 assert(civilian_crouches==1); // Manual orders and lost control do not enqueue crouch.
 fake_sight=true;update_hvt((void*)sh);assert(byte(sh+0x1520)&&!byte(sh+0x151e)&&civilian_crouches==2);
 update_hvt((void*)sh);assert(civilian_crouches==2);
 puts("PASS: civilians automatically crouch once per successful acquisition; manual orders, retained and lost control and HVTs do not enqueue crouch.");
 assert(hvt_gate((void*)sh,6)!=0);
 assert(byte(sh+0x151e)&&byte(sh+0x151f)&&integer(sh+0x138)==3&&integer(t+0x100)==3);
 assert(hvt_skip_vip_trigger_113((void*)sh));
 assert(hvt_gate((void*)ch,2)==1);fake_sight=false;setint(s+8,40000);update_hvt((void*)sh);setint(s+8,50000);update_hvt((void*)sh);assert(byte(sh+0x1520));
 startup_civilians=false;setbyte(sh+0x151e,0);setbyte(sh+0x151f,0);
 hvt_gate((void*)sh,6);assert(!byte(sh+0x151f));
 assert(hvt_gate((void*)ch,0)==3&&hvt_gate((void*)ch,4)==3&&!hvt_skip_vip_trigger_113((void*)sh));
 startup_civilians=true;setint(c+0x290,2);hvt_gate((void*)sh,6);assert(byte(sh+0x151f));
 assert(hvt_gate((void*)ch,8)==1&&hvt_gate((void*)ch,7)==1);setint(c+0x290,1);
 // Dead and rescued civilians cannot regain selection or control.
 setfloat(sh+0x28,0);assert(!direct_eligible(sh));healthy(sh);
 native_rescue_set_inactive((void*)sh);update_hvt((void*)sh);assert(!byte(sh+0x1520)&&hvt_gate((void*)ch,0)==3);
 puts("PASS: civilian discovery/LOS control without surrender; ownership, direct orders/Follow, strict LOS expiry, AI/ownership restoration, reacquisition, permanent cuffed control, identity preservation; disabled exclusions and multiplayer admission; native VIP event suppression; rescued civilian cleanup.");
 // Acquisition, retention, loaded-subject reevaluation, range setting changes and
 // cuff exemptions must work identically for HVTs and civilians.
 for(unsigned kind=0;kind<2;kind++){
  setbyte(s+0x7e218,(unsigned char)(20+kind));setint(t+0x100,kind?3:1);setbyte(t+0x37d,kind?0:1);setint(sh+0x138,kind?3:1);
  setbyte(sh+0x151d,1);setbyte(sh+0x151e,kind?0:1);setbyte(sh+0x151f,0);setbyte(sh+0x1520,0);
  setptr(brain+0x30,0x3333);setptr(brain+0x38,0x1111);setptr(brain+0x40,0x2222);
  visibility_probe=fake_visibility;fake_sight=true;fake_in_range=false;limit_retention=false;setint(s+8,0);
  update_hvt((void*)sh);assert(!byte(sh+0x1520)); // Retention toggle never bypasses acquisition range.
  fake_in_range=true;update_hvt((void*)sh);assert(byte(sh+0x1520));prepare_direct_order((void*)sh);setint(sh+0x180,5);stopped=0;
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
    for(unsigned site=18;site<=19;site++)assert((hvt_gate((void*)ch,32+site)==0)==shown);
    assert(hvt_gate((void*)ch,0)==0&&hvt_gate((void*)ch,49)==0);
    assert(byte(sh+0x1520)&&integer(sh+0x138)==(kind?3:1)&&integer(t+0x100)==(kind?3:1));
   }
  }
 }
 // Showing a subject still requires ordinary control eligibility, and never admits a resisting ordinary enemy.
 show_hvts_in_list=true;show_civilians_in_list=true;setbyte(ch+0x333,0);assert(hvt_gate((void*)ch,50)!=0);setbyte(ch+0x333,1);
 setint(t+0x100,1);setbyte(t+0x37d,0);assert(hvt_gate((void*)ch,50)!=0);
 setint(t+0x100,0);show_hvts_in_list=false;show_civilians_in_list=false;assert(hvt_gate((void*)ch,50)==0); // Native operators unaffected.
 assert(GetTempFileNameW(test_dir,L"r5l",0,settings));load_list_settings();assert(show_hvts_in_list&&!show_civilians_in_list);
 show_hvts_in_list=false;show_civilians_in_list=true;show_hostages_in_list=false;list_changed(NULL,NULL);show_hvts_in_list=true;show_civilians_in_list=false;show_hostages_in_list=true;
 load_list_settings();assert(!show_hvts_in_list&&show_civilians_in_list&&!show_hostages_in_list);assert(control_distance==10&&limit_retention&&!unlimited_distance);
 assert(DeleteFileW(settings));settings[0]=0;show_hvts_in_list=true;show_civilians_in_list=false;show_hostages_in_list=true;
 puts("PASS: independent HVT/civilian list defaults and persistence; all four option combinations through portrait/cycling policy, cuffed/uncuffed; map selection/path and selection-circle gates remain available; noncontrolled subjects and ordinary enemies excluded, native operator list unchanged.");
 // Duplicate interaction exemption only applies to an eligible matching target.
 unsigned char waypoint[0x190]={0},request[0x54]={0};
 uintptr_t w=(uintptr_t)waypoint;
 setint(w+0x13c,6);setint(w+0x140,42);
 setint((uintptr_t)request,41);setint((uintptr_t)request+4,42);
 setint(t+0x100,3);setint(sh+0x138,3);setbyte(sh+0x1520,1);setbyte(sh+0x151f,0);
 assert(hvt_arrest_duplicate_type(w,(uintptr_t)request)==13);
 setint((uintptr_t)request+4,43);assert(hvt_arrest_duplicate_type(w,(uintptr_t)request)==6);
 // Native freedom gates command and roster admission. Staying out of sight
 // never revokes a freed hostage's control, and native extraction retires it.
 setbyte(s+0x7e218,100);setint(t+0x100,2);setint(sh+0x138,2);
 setbyte(sh+0x151f,0);setbyte(sh+0x151e,0);setbyte(ch+0x332,0);
 setbyte(sh+0x1520,0);setbyte(ch+0x333,0);setint(sh+0x13c,0);
 show_civilians_in_list=false;show_hvts_in_list=false;fake_sight=false;
 assert(hvt_gate((void*)ch,4)==0&&hvt_gate((void*)ch,0)==2);
 assert(hvt_gate((void*)ch,14)==2);

 // The modern session fields are initialized in the same fixture.

 unsigned hostage_made=made,hostage_stopped=stopped;
 update_hvt((void*)sh);assert(made==hostage_made&&integer(sh+0x13c)==0&&!direct_eligible(sh));
 setbyte(sh+0x1520,1);setbyte(ch+0x333,1);update_hvt((void*)sh);
 assert(integer(sh+0x13c)==1&&direct_eligible(sh)&&hvt_gate((void*)ch,0)==0);
 assert(hvt_gate((void*)ch,14)!=2);
 setint(c+0x290,2);assert(hvt_gate((void*)ch,14)!=2);
 setint(c+0x290,1);
 startup_hostages=false;assert(hvt_gate((void*)ch,14)==2);
 startup_hostages=true;
 assert(hvt_gate((void*)ch,50)==0);
 assert(hvt_gate((void*)ch,51)==0);
 show_hostages_in_list=false;
 assert(hvt_gate((void*)ch,51)!=0);
 assert(hvt_gate((void*)ch,0)==0);
 show_hostages_in_list=true;
 assert(hvt_gate((void*)sh,1)==1&&hvt_gate((void*)ch,2)==1);
 prepare_direct_order((void*)sh);assert(has_direct_order(sh));
 setint(s+8,90000);update_hvt((void*)sh);setint(s+8,100000);update_hvt((void*)sh);
 assert(byte(sh+0x1520)&&has_direct_order(sh)&&stopped==hostage_stopped);
 // Native evacuation must hand control back to native AI even when the
 // evacuation command itself was the first player waypoint request.

 DK2ML_Regs evac={0},think={0};evac.rcx=sh;think.rcx=brain;
 set_direct_order(sh,false);
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&!has_direct_order(sh));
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
 assert(evacuate_pre(&evac,NULL)==DK2ML_CALL_ORIGINAL&&!has_direct_order(sh));
 // Native rescue changes the type before CleanupForInactive. Both tally
 // gates must still see the freed bit while the command paths reject type 4.
 prepare_direct_order((void*)sh);assert(has_direct_order(sh));
 native_rescue_set_inactive((void*)sh);
 hvt_rescue_115((void*)sh);
 update_hvt((void*)sh);
 assert(integer(sh+0x138)==4&&byte(sh+0x1520)&&!has_direct_order(sh));
 assert(hvt_gate((void*)sh,1)==1);
 assert(!direct_eligible(sh)&&hvt_gate((void*)ch,0)==2);
 assert(npc_pre(&think,NULL)==DK2ML_CALL_ORIGINAL);
 setbyte(sh+0x1520,0); // Preserve native classification for a hostage that was never freed.
 hvt_rescue_115((void*)sh);
 assert(hvt_gate((void*)sh,1)==0);

 setbyte(sh+0x1520,1);
 update_hvt((void*)sh);
 assert(byte(sh+0x1520)&&!has_direct_order(sh)&&hvt_gate((void*)ch,0)==2);
 puts("1.16 hostage evacuation handoff and rescue tally: PASS.");
 assert(hvt_gate((void*)ch,14)==2);
 startup_hostages=false;assert(hvt_gate((void*)ch,4)==2);startup_hostages=true;
 puts("Freed hostage regression: PASS (native freedom, roster, permanent control, extraction, independent setting)");
 puts("PASS: current NPC control settings, authority, LOS, handoff and rescue policy.");
 return 0;
}
