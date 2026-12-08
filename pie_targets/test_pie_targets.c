#include "pie_targets.c"
#include <assert.h>
#include <stdlib.h>
#include <math.h>
extern unsigned pie_native_predicate(void*);
extern unsigned pie_exercise_bridge(void*,void*);
extern void pie_test_accept(void),pie_test_reject(void);
extern unsigned pie_exercise_bridge_113(void*,void*);
extern void pie_test_accept_113(void),pie_test_reject_113(void);
extern float pie_test_fade_113(int action);
extern unsigned pie_exercise_bridge_114_b(void*,void*);
extern void pie_test_accept_114_b(void),pie_test_reject_114_b(void);
extern float pie_test_fade_114_b(int action);
static void put64(uintptr_t p,uint64_t v){memcpy((void*)p,&v,8);}
static void put32(uintptr_t p,uint32_t v){memcpy((void*)p,&v,4);}
static void putfloat(uintptr_t p,float v){memcpy((void*)p,&v,4);}
static float f32(uintptr_t p){float v;memcpy(&v,(void*)p,4);return v;}
static bool fake_hidden(void *h){return pie_byte((uintptr_t)h+0x190)!=0;}
static void unexpected_native_call(void){assert(0);}
static void jump(unsigned char *p,void *fn){unsigned char b[]={0xff,0x25,0,0,0,0};memcpy(p,b,6);memcpy(p+6,&fn,8);}
#include "../trooper_follow/test_target_tracking.h"
static unsigned options,published,subscribed;
static bool fake_checkbox(const char *s,bool *value){(void)s;(void)value;return false;}
static void fake_text(const char *s,...){(void)s;}
static void fake_log(const char *s,...){(void)s;}
static const wchar_t *fake_config(void){return L"";}
static uint32_t fake_game_version(void){return 112;}
static int replaying;
static int fake_replaying(void){return replaying;}
static void *fake_resolve(const char *s){
 if(!strcmp(s,"GameInput::Captured_RClickDrag"))return (void*)(pie_image+0x1349e0);
 if(!strcmp(s,"GameRenderer::RenderPaths_HoverFOVPreview"))return (void*)(pie_image+0x171160);
 if(!strcmp(s,"Human_Client::GetType"))return (void*)(pie_image+0xab830);
 if(!strcmp(s,"Entity_Client::IsHiddenInFog"))return (void*)fake_hidden;
 if(!strcmp(s,"ImGui::Checkbox"))return (void*)fake_checkbox;
 if(!strcmp(s,"ImGui::Text"))return (void*)fake_text;
 assert(0);return NULL;
}
static DK2ML_Status fake_option(const DK2ML_Option *o){
 assert(o->structSize==sizeof *o);
 if(o->type==DK2ML_OPTION_BOOL)assert((o->value==&pie_enabled&&o->onChange==pie_changed)||(o->value==&pie_full_brightness&&o->onChange==pie_brightness_changed));
 else assert(o->type==DK2ML_OPTION_HEADER);
 options++;return DK2ML_OK;
}
static DK2ML_Status fake_publish(const char *name,uint32_t version,const void *value){
 assert(!strcmp(name,"Rake5000.Settings.PieTargets")&&version==1&&value==&pie_settings);published++;return DK2ML_OK;
}
static DK2ML_Status fake_subscribe(DK2ML_EventType type,DK2ML_EventFn fn,void *u){
 assert(type==DK2ML_EVENT_FRAME&&fn==pie_frame&&!u);subscribed++;return DK2ML_OK;
}
static void test_pie_replacement(void){
 unsigned char owner[0x1558]={0},old[0x190]={0},pin[0x190]={0},future[0x190]={0},other[0x190]={0};
 uintptr_t h=(uintptr_t)owner,a=(uintptr_t)old,b=(uintptr_t)pin,c=(uintptr_t)future,d=(uintptr_t)other;
 uintptr_t list[]={a,d,b,c};
 put64(h+0x1530,(uintptr_t)list);put32(h+0x1538,4);put32(h+0x15c,8);
 for(unsigned i=0;i<4;i++){put32(list[i]+0x13c,6);put32(list[i]+0x16c,1);put32(list[i]+0x184,8);}
 put32(b+0x140,2);put32(c+0x184,9);put32(d+0x13c,13);
 assert(pie_previous_look(h,b,1)==a);
 put32(a+0x184,6);assert(!pie_previous_look(h,b,1));
 put32(a+0x170,2);assert(pie_previous_look(h,b,1)==a);
 put32(a+0x170,3);assert(!pie_previous_look(h,b,1));
 put32(a+0x170,2);put32(h+0x15c,7);assert(!pie_previous_look(h,b,1));
 put32(h+0x15c,8);put32(a+0x16c,2);assert(!pie_previous_look(h,b,1));
 put32(a+0x16c,1);put32(a+0x184,8);assert(pie_previous_look(h,b,1)==a);
 list[2]=c;assert(!pie_previous_look(h,b,1)); // Failed/unlisted/branch pin.
 list[2]=b;list[0]=d;list[1]=a;
 assert(pie_previous_look(h,b,1)==a);
 // Model native deletion and then extraction: no superseded point remains.
 list[1]=b;list[2]=c;put32(h+0x1538,3);
 assert(!pie_previous_look(h,b,1));list[1]=c;put32(h+0x1538,2);
 assert(list[0]==d&&list[1]==c); // Unrelated action and future pie survive.
 puts("Pie replacement: same anchor, active previous look, failed/branch pin, extraction and future actions.");
}
static unsigned evacuation_delete_calls;
static void fake_evacuation_delete(void *owner,void *action){
 uintptr_t h=(uintptr_t)owner;
 unsigned count=pie_u32(h+0x1538);
 uintptr_t *list=(uintptr_t*)pie_ptr(h+0x1530);
 for(unsigned i=0;i<count;i++)if(list[i]==(uintptr_t)action){
  memmove(list+i,list+i+1,(count-i-1)*sizeof(*list));
  put32(h+0x1538,count-1);evacuation_delete_calls++;return;
 }
 assert(0);
}
static void fake_evacuation_decline(void *owner,void *action){(void)owner;(void)action;evacuation_delete_calls++;}
static void test_pie_evacuation(void){
 unsigned char owner[0x1558]={0},actions[7][0x190]={{0}};
 uintptr_t h=(uintptr_t)owner,list[7];
 for(unsigned i=0;i<7;i++){
  list[i]=(uintptr_t)actions[i];
  put32(list[i]+0x13c,6);put32(list[i]+0x16c,1);put32(list[i]+0x140,2);
  put32(list[i]+0x184,i);
 }
 put64(h+0x1530,(uintptr_t)list);put32(h+0x1538,7);
 // Two pinned looks at different anchors; a separate look, unpinned look,
 // interaction action, foreign owner and excluded branch/deleted entry survive.
 put32(list[1]+0x140,3);put32(list[2]+0x140,0);
 put32(list[3]+0x13c,13);put32(list[4]+0x16c,9);put32(list[5]+0x170,1);
 pie_delete_waypoint=fake_evacuation_delete;
 assert(pie_delete_evacuated_looks(h,1,2)==2&&evacuation_delete_calls==2);
 assert(pie_u32(h+0x1538)==5);
 for(unsigned i=0;i<5;i++)assert(list[i]==(uintptr_t)actions[i+1]);
 assert(pie_delete_evacuated_looks(h,1,2)==0&&evacuation_delete_calls==2);
 pie_delete_waypoint=fake_evacuation_decline;
 assert(pie_delete_evacuated_looks(h,1,3)==0&&evacuation_delete_calls==3);
 assert(pie_u32(h+0x1538)==5);
 pie_delete_waypoint=NULL;
 puts("Pie evacuation: targeted native deletion, multiple anchors, unrelated actions retained, repeated cleanup and refusal.");
}
int main(void){
 test_pie_replacement();
 test_pie_evacuation();
 pie_image=(uintptr_t)VirtualAlloc(NULL,0x1476000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);assert(pie_image);
 uintptr_t c=(uintptr_t)calloc(1,0x108000),s=(uintptr_t)calloc(1,0x7f000),h=(uintptr_t)calloc(1,0x10c0),op=(uintptr_t)calloc(1,0x10c0),a=(uintptr_t)calloc(1,0x250),t=(uintptr_t)calloc(1,0x400),ot=(uintptr_t)calloc(1,0x400),sh=(uintptr_t)calloc(1,0x1558),vt=(uintptr_t)calloc(1,32);
 assert(c&&s&&h&&op&&a&&t&&ot&&sh&&vt);pie_hidden=fake_hidden;
 put64(pie_image+0xff0ea8,c);put64(pie_image+0xff2838,s);put32(c+0x7e208,8);put32(c+0x290,1);
 put64(h+0x20,t);put64(op+0x20,ot);put64(op,vt);put64(vt+8,pie_image+0xab830);put32(op+0x32c,1);*(unsigned char*)(op+0x333)=1;
 putfloat(h+0x28,100);putfloat(op+0x28,100);put32(op+0x10,1);put32(h+0x10,2);put32(sh+0x10,2);put32(a+0x220,1);
 put64(c+0x2e8+8,op);put64(c+0x2e8+16,h);put64(s+0x2e8+16,sh);
 pie_accept=(void*)pie_test_accept;pie_reject=(void*)pie_test_reject;
 for(unsigned type=0;type<6;type++)for(unsigned vip=0;vip<2;vip++)for(unsigned surrendered=0;surrendered<2;surrendered++){
  put32(t+0x100,type);*(unsigned char*)(t+0x37d)=(unsigned char)vip;*(unsigned char*)(h+0x332)=(unsigned char)surrendered;
  unsigned native=pie_native_predicate((void*)h);
  assert(native==((type==1&&!vip&&!surrendered)?2u:0u));
  pie_enabled=false;assert(pie_exercise_bridge((void*)h,(void*)a)==native);
  pie_enabled=true;bool allowed=type==1||type==2||type==3||(type==0&&vip);
  assert(pie_exercise_bridge((void*)h,(void*)a)==(allowed?2u:0u));
 }
 put32(t+0x100,3);*(unsigned char*)(t+0x37d)=0;*(unsigned char*)(h+0x332)=0;
 assert(pie_target_allowed(h,a));*(unsigned char*)(h+0x190)=1;assert(!pie_target_allowed(h,a));*(unsigned char*)(h+0x190)=0;
 putfloat(h+0x28,0);assert(!pie_target_allowed(h,a));putfloat(h+0x28,100);
 put32(sh+0x138,4);assert(!pie_target_allowed(h,a));put32(sh+0x138,3);
 put32(a+0x220,2);assert(!pie_target_allowed(h,a));put32(a+0x220,1);
 put64(c+0x2e8+16,op);assert(!pie_target_allowed(h,a));put64(c+0x2e8+16,h);
 put32(op+0x32c,2);assert(!pie_target_allowed(h,a));put32(op+0x32c,1);
 putfloat(op+0x28,0);assert(!pie_target_allowed(h,a));putfloat(op+0x28,100);
 put32(c+0x290,2);assert(!pie_target_allowed(h,a));put32(c+0x290,1);
 // Toggle only changes new selection. Existing native tracking is left intact.
 wchar_t temp_dir[MAX_PATH];assert(GetTempPathW(MAX_PATH,temp_dir));assert(GetTempFileNameW(temp_dir,L"pie",0,pie_config));
 pie_enabled=false;pie_changed(NULL,NULL);assert(GetPrivateProfileIntW(L"PieTargets",L"Enabled",1,pie_config)==0);
 pie_enabled=true;pie_changed(NULL,NULL);assert(GetPrivateProfileIntW(L"PieTargets",L"Enabled",0,pie_config)==1);assert(DeleteFileW(pie_config));pie_config[0]=0;
 DK2ML_API api={0};api.ResolveSymbol=fake_resolve;api.GetConfigDir=fake_config;api.AddOption=fake_option;api.PublishInterface=fake_publish;api.Subscribe=fake_subscribe;api.Log=fake_log;api.GetGameVersion=fake_game_version;
 pie_site=pie_image+0x134c25;memcpy((void*)pie_site,pie_original,sizeof pie_original);
 assert(gameplay_pie_init(&api,NULL)==0&&options==3&&published==1&&subscribed==1);
 *(unsigned char*)pie_site=0xcc;assert(!pie_install()&&pie_byte(pie_site)==0xcc);
 memcpy((void*)pie_site,pie_original,sizeof pie_original);assert(pie_install());
 assert(pie_byte(pie_site)==0xff&&pie_byte(pie_site+1)==0x25&&pie_ptr(pie_site+6)==(uintptr_t)pie_target_bridge);
 assert((uintptr_t)pie_accept==pie_site+31&&(uintptr_t)pie_reject==pie_site+41);assert(!pie_install());
 assert(pie_brightness_site==pie_image+0x171b3c);
 assert(!pie_install_brightness());
 memcpy((void*)pie_brightness_site,pie_brightness_original,sizeof pie_brightness_original);
 assert(pie_install_brightness());
 assert(pie_ptr(pie_brightness_site+6)==(uintptr_t)pie_brightness_bridge);
 assert(pie_brightness_resume==(void*)(pie_brightness_site+sizeof pie_brightness_original));
 pie_modern=true;api.IsReplaying=fake_replaying;
 put64(pie_image+0x105d3f0,c);put64(pie_image+0x105f398,s);
 put64(vt+8,pie_image+0xaa980);
 pie_site=pie_image+0x13b9f0;memcpy((void*)pie_site,pie_original_113,sizeof pie_original_113);
 assert(pie_install()&&pie_ptr(pie_site+6)==(uintptr_t)pie_target_bridge_113);
 assert((uintptr_t)pie_accept==pie_site+31&&(uintptr_t)pie_reject==pie_site+36);
 pie_accept=(void*)pie_test_accept_113;pie_reject=(void*)pie_test_reject_113;
 assert(pie_exercise_bridge_113((void*)h,(void*)a)==2);
 replaying=1;assert(pie_exercise_bridge_113((void*)h,(void*)a)==0);replaying=0;
 put64(c+0xfe300+0x18,1);assert(pie_exercise_bridge_113((void*)h,(void*)a)==0);
 put64(c+0xfe300+0x18,0);
 pie_brightness_site=pie_image+0x17bb2d;
 memcpy((void*)pie_brightness_site,pie_brightness_original_113,sizeof pie_brightness_original_113);
 assert(pie_install_brightness()&&pie_ptr(pie_brightness_site+6)==(uintptr_t)pie_brightness_bridge_113);
 pie_full_brightness=true;assert(pie_test_fade_113(4)==1.0f&&pie_test_fade_113(17)==0.5f);
 pie_full_brightness=false;assert(pie_test_fade_113(4)==0.5f);
 // 114-B exact register and branch contracts, with previous fixtures retained.
 pie_114_b=true;pie_114=true;
 put64(pie_image+0x1039c60,c);put64(pie_image+0x103bc18,s);
 put64(vt+8,pie_image+0xaa3b0);
 pie_site=pie_image+0x133243;
 memcpy((void*)pie_site,pie_original_114_b,sizeof pie_original_114_b);
 *(unsigned char*)(pie_site+5)^=1;
 assert(!pie_install());*(unsigned char*)(pie_site+5)^=1;
 assert(pie_install()&&pie_ptr(pie_site+6)==(uintptr_t)pie_target_bridge_114_b);
 assert((uintptr_t)pie_accept==pie_site+33&&(uintptr_t)pie_reject==pie_site+40);
 pie_accept=(void*)pie_test_accept_114_b;pie_reject=(void*)pie_test_reject_114_b;
 for(unsigned type=0;type<6;type++)for(unsigned vip=0;vip<2;vip++)for(unsigned surrendered=0;surrendered<2;surrendered++){
  put32(t+0x100,type);*(unsigned char*)(t+0x37d)=(unsigned char)vip;*(unsigned char*)(h+0x332)=(unsigned char)surrendered;
  pie_enabled=false;assert(pie_exercise_bridge_114_b((void*)h,(void*)a)==pie_native_predicate((void*)h));
  pie_enabled=true;assert(pie_exercise_bridge_114_b((void*)h,(void*)a)==((type==1||type==2||type==3||(type==0&&vip))?2u:0u));
 }
 put32(t+0x100,3);replaying=1;assert(pie_exercise_bridge_114_b((void*)h,(void*)a)==0);replaying=0;
 put64(c+0xfe300+0x18,1);assert(pie_exercise_bridge_114_b((void*)h,(void*)a)==0);put64(c+0xfe300+0x18,0);
 pie_brightness_site=pie_image+0x17186f;
 memcpy((void*)pie_brightness_site,pie_brightness_original_114_b,sizeof pie_brightness_original_114_b);
 putfloat(pie_image+0x76b6b8,2.0f);
 assert(pie_install_brightness()&&pie_ptr(pie_brightness_site+6)==(uintptr_t)pie_brightness_bridge_114_b);
 assert(pie_brightness_divisor_114_b==(const float*)(pie_image+0x76b6b8));
 assert(pie_brightness_resume==(void*)(pie_brightness_site+sizeof pie_brightness_original_114_b));
 pie_full_brightness=true;assert(pie_test_fade_114_b(4)==1.0f&&pie_test_fade_114_b(17)==0.5f);
 pie_full_brightness=false;assert(pie_test_fade_114_b(4)==0.5f);
 puts("Pie 114-B: native target parity, guarded continuations, RSI/EDI bridge and RIP-relative brightness divisor passed.");
 test_native_target_tracking();
 puts("PASS: extracted vanilla predicate reproduces civilian/VIP/surrender exclusions; real bridge admits eligible targets and preserves r8-r11/xmm2; disabled option matches vanilla for every type/VIP/surrender combination; hidden/dead/rescued/self/stale/nonlocal/multiplayer exclusions; settings persistence, SDK registration and guarded one-block installation; native moving-target/owner and locked-direction tracking.");
 return 0;
}
