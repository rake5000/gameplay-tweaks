#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {float x,y,z;} ContactPoint;
#include "sdk/include/dk2ml.h"

#define AT(T,p,o) (*(T *)((unsigned char *)(p)+(o)))
#define GAMEPLAY_SUITE_BUILD 1
static const DK2ML_API *api;
static bool gameplay_is_115(const DK2ML_API *loader) { (void)loader; return false; }
static int off_id=0x10,off_origin=0x6c,off_health=0x28,off_time=0;
static int w_action=0x13c,w_actions=0x1528,w_route=0x148,w_points=0x28;
static int w_list=8,w_count=0x10,w_index=0x14;
static int w_atype=0,w_code=0x38,w_wpindex=0x48,w_origin=0x3c,w_clear=0x50;
static unsigned w_action_size=0x54;
static int64_t w_wait=7,w_waitcode=5,w_codes[4]={1,2,3,4};
static uint32_t server_time;
static void *server=&server_time,**server_slot=&server;
static bool paused;
static bool is_paused(void *s) { assert(s==server); return paused; }
static int w_ownerid=0x30;
bool gameplay_diagnostics_enabled(void) { return false; }
static bool reload_active;
bool gameplay_reload_preserves_look(uintptr_t h) { return h && reload_active; }
bool gameplay_reload_allows_look(uintptr_t h) { return h && reload_active; }
static int w_type=0x18,w_controllable=0x1c;
static int64_t w_good=1;
#include "wait_pie_native.h"
static int w_head=0,w_next=8,w_owner=16,off_head=0,off_next=8,off_owner=16;
static void *human_list,*wait_server_list;
#include "clear_holds_native.h"
#include "wait_aim_handoff.h"
static int w_direction=8;
#include "wait_facing_trace.h"

static _Alignas(8) unsigned char human[0x1540],pie[0x190],hold[0x190],queued[0x190];
static void *items[3];
static uint64_t stack[8];
static int triggers;
static void trigger(void *entity) {
    assert(entity==hold);
    ++triggers;
    AT(unsigned,hold,w_action+w_flags)|=2;
}
static DK2ML_Regs args(uintptr_t caller, void *target) {
    stack[0]=wait_pie_image+caller;
    return (DK2ML_Regs){.rcx=(uintptr_t)human,.rdx=(uintptr_t)target,.stack=stack};
}
static void layout(void *first, void *second, int cursor, int count) {
    items[0]=first; items[1]=second; items[2]=queued;
    AT(void **,human,w_actions+w_list)=items;
    AT(int,human,w_actions+w_count)=3;
    AT(int,human,w_route+w_index)=cursor;
    AT(int,human,w_route+w_points+w_count)=count;
}
static void request(int code, bool automatic) {
    _Alignas(8) unsigned char action[0x54]={0};
    AT(int,action,w_atype)=7;
    AT(int,action,w_code)=code;
    AT(int,action,WAIT_REQUEST_STATE)=automatic ? wait_creation_tag() : 31;

    DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
    create.r8=(uintptr_t)action;
    assert(wait_create_pre(&create,NULL)==DK2ML_CALL_ORIGINAL);
    assert(AT(int,action,WAIT_REQUEST_STATE)==(automatic ? 0 : 31));

    assert(wait_keep_active_115(human)==(automatic&&wait_active_action(items[0])));

    AT(int,hold,w_action+w_code)=code;
    layout(hold,pie,8,8);
    create.rax=(uintptr_t)hold;
    wait_create_post(&create,NULL);
    assert(wait_creating==NULL);
    assert(wait_is_automatic(hold)==automatic);
}

static _Alignas(8) unsigned char brain[0x60],target[0x30];

static void *fixture_hold_owner(void *entity) {
    assert(entity==hold);
    return human;
}

static void fixture_pie_direction(const void *action,ContactPoint *direction,float *distance) {
    assert(action==pie+w_action);
    *direction=AT(ContactPoint,action,8);
    *distance=2.0f;
}

static unsigned aim_commands;

static void fixture_aim_in_direction(void *owner,const ContactPoint *direction) {
    assert(owner==human && direction->x==0 && direction->y==0 && direction->z==-1);
    ++aim_commands;
}

static void test_wait_aim_completion(void) {
    wait_aim_ready=true;
    wait_aim_owner=fixture_hold_owner;
    wait_aim_in_direction=fixture_aim_in_direction;
    wait_pie_direction=fixture_pie_direction;
    AT(void *,human,WAIT_BRAIN)=brain;
    AT(int,brain,WAIT_BRAIN_TYPE)=WAIT_PLAYER_BRAIN;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,pie,off_id);
    AT(float,human,WAIT_AIM_DIRECTION+0x24)=0.025f;
    AT(float,human,WAIT_HEAD_DIRECTION+0x24)=0.05f;
    AT(ContactPoint,pie,w_action+8)=((ContactPoint){0.0f,0.2f,-1.0f});
    AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x0c)=((ContactPoint){1,0,0});
    AT(unsigned,hold,w_action+w_flags)=2;
    AT(int,hold,w_action+w_code)=5;
    AT(int16_t,hold,w_action+w_clear)=500;
    layout(hold,pie,8,10);

    DK2ML_Regs completion={.rcx=(uintptr_t)hold};
    wait_aim_pre(&completion,NULL);
    assert(completion.scratch[0]==0);  // An untracked hold is untouched.
    InterlockedExchangePointer(&wait_auto_actions[AT(uint32_t,hold,off_id)],hold);
    wait_aim_pre(&completion,NULL);
    assert(completion.scratch[0]==(uintptr_t)hold);
    completion.rax=1;
    wait_aim_post(&completion,NULL);
    assert(AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x0c).x==1);  // Still waiting.

    AT(void *,brain,WAIT_FIREARM_TARGET)=target;
    AT(float,target,off_health)=100;
    AT(int16_t,hold,w_action+w_clear)=492;
    wait_aim_post(&completion,NULL);
    assert(aim_commands==0);  // A live target retains priority during the countdown.

    AT(float,target,off_health)=0;
    wait_aim_pre(&completion,NULL);
    AT(int16_t,hold,w_action+w_clear)=484;
    wait_aim_post(&completion,NULL);
    assert(aim_commands==1);
    wait_aim_pre(&completion,NULL);
    AT(int16_t,hold,w_action+w_clear)=476;
    wait_aim_post(&completion,NULL);
    assert(aim_commands==1);  // Later ticks do not restart the blend.
    wait_aim_pre(&completion,NULL);
    AT(int16_t,hold,w_action+w_clear)=500;
    wait_aim_post(&completion,NULL);
    wait_aim_pre(&completion,NULL);
    AT(int16_t,hold,w_action+w_clear)=492;
    wait_aim_post(&completion,NULL);
    assert(aim_commands==2);  // A native timer reset starts another countdown.

    AT(unsigned,human,WAIT_MOVE_FLAGS)=8;
    DK2ML_Regs orient={.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orient,NULL);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==(8|WAIT_AIM_IN_DIR));
    AT(unsigned,human,WAIT_MOVE_FLAGS)|=1;  // Preserve another native flag.
    wait_aim_orientation_post(&orient,NULL);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==9);

    AT(float,target,off_health)=100;
    orient=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orient,NULL);
    assert(orient.scratch[0]==0 && AT(unsigned,human,WAIT_MOVE_FLAGS)==9);
    wait_aim_orientation_post(&orient,NULL);

    AT(int,hold,w_action+w_code)=1;  // Automatic Alpha has no clear timer.
    orient=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orient,NULL);
    assert(!orient.scratch[0] && aim_commands==2);  // Live target retains aim.
    AT(float,target,off_health)=0;
    wait_aim_orientation_pre(&orient,NULL);
    assert(!orient.scratch[0] && aim_commands==3);  // Recover once combat clears.
    AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x18)=((ContactPoint){0,0,-1});
    wait_aim_orientation_pre(&orient,NULL);
    assert(orient.scratch[0] && aim_commands==3);  // Keep the settled aim.
    wait_aim_orientation_post(&orient,NULL);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==9);

    AT(int,hold,w_action+w_code)=5;
    AT(float,target,off_health)=100;
    wait_aim_orientation_pre(&orient,NULL);
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
    wait_aim_orientation_pre(&orient,NULL);
    assert(!AT(uint32_t,human,WAIT_LOOK_OWNER) && aim_commands==3);
    AT(void *,brain,WAIT_FIREARM_TARGET)=NULL;
    wait_aim_orientation_pre(&orient,NULL);
    assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==AT(uint32_t,pie,off_id) && aim_commands==4);
    wait_aim_orientation_pre(&orient,NULL);
    assert(orient.scratch[0] && aim_commands==4);
    wait_aim_orientation_post(&orient,NULL);

    // Fati lost the same lock again with 450 ms left and D still queued.
    layout(hold,pie,44,49);
    AT(int,queued,w_action+w_atype)=7;
    AT(int,queued,w_action+w_code)=4;
    AT(int16_t,hold,w_action+w_clear)=450;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
    AT(unsigned,human,WAIT_MOVE_FLAGS)=0x0d;
    orient=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orient,NULL);
    assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==AT(uint32_t,pie,off_id));
    assert(aim_commands==5 && !orient.scratch[0]);
    AT(unsigned,human,WAIT_MOVE_FLAGS)=9;
    wait_aim_orientation_pre(&orient,NULL);
    assert(orient.scratch[0] && aim_commands==5);
    wait_aim_orientation_post(&orient,NULL);
    assert(items[0]==hold && items[1]==pie && items[2]==queued);
    assert(AT(int,queued,w_action+w_code)==4 && AT(int16_t,hold,w_action+w_clear)==450);
    layout(hold,pie,8,10);

    AT(void *,brain,WAIT_FIREARM_TARGET)=target;
    wait_aim_orientation_pre(&orient,NULL);
    AT(void *,brain,WAIT_FIREARM_TARGET)=NULL;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,pie,off_id)+1;
    wait_aim_orientation_pre(&orient,NULL);
    assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==AT(uint32_t,pie,off_id)+1 && aim_commands==5);
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
    wait_aim_orientation_pre(&orient,NULL);
    assert(!AT(uint32_t,human,WAIT_LOOK_OWNER) && aim_commands==5);

    AT(void *,brain,WAIT_FIREARM_TARGET)=target;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,pie,off_id);
    wait_aim_orientation_pre(&orient,NULL);
    wait_aim_reset();
    AT(void *,brain,WAIT_FIREARM_TARGET)=NULL;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
    wait_aim_orientation_pre(&orient,NULL);
    assert(!AT(uint32_t,human,WAIT_LOOK_OWNER) && aim_commands==5);

    AT(void *,brain,WAIT_FIREARM_TARGET)=target;
    AT(int,hold,w_action+w_code)=1;
    InterlockedExchangePointer(&wait_auto_actions[AT(uint32_t,hold,off_id)],NULL);
    orient=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orient,NULL);
    assert(!orient.scratch[0] && aim_commands==5);  // An ordinary Alpha is untouched.

    AT(int,hold,w_action+w_code)=0;
    AT(float,target,off_health)=100;
    wait_aim_post(&completion,NULL);
    assert(AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x0c).x==1);

    AT(float,target,off_health)=0;
    AT(unsigned,human,WAIT_MOVE_FLAGS)=WAIT_LOCK_AIM_DIR;
    wait_aim_post(&completion,NULL);
    assert(AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x0c).x==1);

    AT(unsigned,human,WAIT_MOVE_FLAGS)=8;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
    wait_aim_post(&completion,NULL);
    assert(AT(ContactPoint,human,WAIT_AIM_DIRECTION+0x0c).x==1);
    AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,pie,off_id);
    wait_aim_post(&completion,NULL);
    for (unsigned i=0;i<3;i++) {
        assert(AT(ContactPoint,human,WAIT_AIM_DIRECTION+12*i).z==-1);
        assert(AT(ContactPoint,human,WAIT_HEAD_DIRECTION+12*i).z==-1);
    }
    assert(AT(float,human,WAIT_AIM_DIRECTION+0x24)==0.025f);
    assert(AT(float,human,WAIT_HEAD_DIRECTION+0x24)==0.05f);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==8);
    assert(items[0]==hold && items[1]==pie && items[2]==queued);
    assert(AT(uint32_t,pie,w_action+4)==81);
    puts("automatic Wait for Clear aim handoff and combat priority passed");
}

static void test_wait_aim_sync_release(void) {
    AT(unsigned,human,WAIT_MOVE_FLAGS)=8;
    AT(uint32_t,human,off_id)=30;
    AT(int,hold,w_action+w_code)=1;
    AT(int,queued,w_action+w_atype)=WAIT_SYNC_ACTION;
    AT(uint32_t,queued,off_id)=46;
    InterlockedExchangePointer(&wait_auto_actions[AT(uint32_t,hold,off_id)],hold);
    layout(hold,queued,8,10);
    items[2]=pie;
    DK2ML_Regs release={.rcx=(uintptr_t)hold};
    wait_aim_release_pre(&release,NULL);
    AT(int,hold,w_action+w_code)=0;
    wait_aim_release_post(&release,NULL);

    DK2ML_Regs orientation={.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orientation,NULL);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==(8|WAIT_AIM_IN_DIR));
    wait_aim_orientation_post(&orientation,NULL);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==8);

    layout(queued,pie,8,10);
    orientation=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orientation,NULL);
    assert(orientation.scratch[0]);
    wait_aim_orientation_post(&orientation,NULL);

    server_time=WAIT_SYNC_AIM_MS+1;
    orientation=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orientation,NULL);
    assert(!orientation.scratch[0]);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)==8);
    wait_aim_reset();
    server_time=0;
    layout(hold,queued,8,10);
    items[2]=pie;
    AT(unsigned,hold,w_action+w_flags)=3;
    // The update sees an already released hold. Native movement pops it before orientation.
    wait_aim_record_release(human,false);
    layout(queued,pie,8,10);
    orientation=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orientation,NULL);
    assert(orientation.scratch[0]);
    wait_aim_orientation_post(&orientation,NULL);

    layout(pie,NULL,8,10);
    orientation=(DK2ML_Regs){.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orientation,NULL);
    assert(!orientation.scratch[0]);

    // The original hook may see the hold before the engine inserts sync.
    wait_aim_reset();
    layout(hold,pie,8,10);
    wait_aim_release_post(&release,NULL);
    assert(!wait_aim_releases[30].barrier);
    layout(hold,queued,8,10);
    items[2]=pie;
    wait_aim_record_release(human,false);
    assert(wait_aim_releases[30].barrier==queued);
    wait_aim_reset();

    // A manually changed hold must not arm the fallback.
    uint32_t hold_id=AT(uint32_t,hold,off_id);
    InterlockedExchange(&wait_manual_code_edits[hold_id],1);
    wait_aim_record_release(human,false);
    assert(!wait_aim_releases[30].hold);
    InterlockedExchange(&wait_manual_code_edits[hold_id],0);
    puts("automatic coordination aim survives the native sync handoff");
}

static void fixture_clear_delete(void *owner,void *waypoint) {
    void *actions=(unsigned char *)owner+w_actions;
    int *count=&AT(int,actions,w_count);
    void **waypoints=AT(void **,actions,w_list);
    for(int i=0;i<*count;i++) {
        if(waypoints[i]!=waypoint)continue;
        assert(AT(int,waypoint,w_action+w_atype)==w_wait);
        --*count;
        memmove(waypoints+i,waypoints+i+1,(size_t)(*count-i)*sizeof *waypoints);
        return;
    }
    assert(false);
}

static void fixture_clear_refuse(void *owner,void *waypoint) {
    (void)owner;
    (void)waypoint;
}

typedef struct {void *head,*next,*owner;} HumanListNode;

static void test_clear_holds(void) {
    _Alignas(8) unsigned char units[3][0x1540]={0},client[3][0x20]={0};
    _Alignas(8) unsigned char markers[9][0x190]={0};
    HumanListNode clients[4]={0},servers[4]={0};
    void *waypoints[3][7];
    const int types[]={7,6,7,7,7,7,7,7,7};
    const int codes[]={5,1,2,5,4,3,4,5,5};
    for(unsigned i=0;i<3;i++) {
        uint32_t id=i+1;
        AT(uint32_t,units[i],off_id)=AT(uint32_t,client[i],off_id)=id;
        AT(int,units[i],w_type)=i==2?2:1;
        AT(bool,client[i],w_controllable)=i!=1;
        AT(int,units[i],w_actions+w_count)=i?1:7;
        AT(void **,units[i],w_actions+w_list)=waypoints[i];
        unsigned next=i==2?0:i+2;
        clients[i+1]=(HumanListNode){clients,&clients[next],client[i]};
        servers[i+1]=(HumanListNode){servers,&servers[next],units[i]};
    }
    clients[0]=(HumanListNode){clients,&clients[1],NULL};
    servers[0]=(HumanListNode){servers,&servers[1],NULL};
    human_list=clients;
    wait_server_list=servers;
    for(unsigned i=0;i<9;i++) {
        uint32_t id=50+i;
        AT(uint32_t,markers[i],off_id)=id;
        if(i==0 || i==2 || i==4 || i>=6)InterlockedExchangePointer(&wait_auto_actions[id],markers[i]);
        AT(int,markers[i],w_action+w_atype)=types[i];
        AT(int,markers[i],w_action+w_code)=codes[i];
        AT(uint32_t,markers[i],w_action+w_ownerid)=i<7?1:i-5;
        if(i<7)waypoints[0][i]=markers[i];
        else waypoints[i-6][0]=markers[i];
    }
    AT(unsigned,markers[0],w_action+w_flags)=2;  // Active Wait for Clear.
    AT(unsigned,markers[1],w_action+w_flags)=2;  // Active pie with Alpha.
    AT(uint32_t,markers[1],w_action+4)=81;
    AT(ContactPoint,markers[1],w_action+8)=((ContactPoint){2,3,4});
    AT(int,units[0],w_route+w_index)=12;
    AT(uint32_t,markers[6],w_action+w_ownerid)=2; // Foreign marker in list.

    assert(!clear_holds_init()); // No exact native build in fixture.
    clear_holds_ready=true;
    clear_image=wait_pie_image;
    clear_delete_waypoint=fixture_clear_delete;

    DK2ML_Regs edit={.rcx=(uintptr_t)markers[2]};
    edit.scratch[0]=123;edit.scratch[1]=456;
    gameplay_clear_code_edit_pre(&edit);
    gameplay_clear_code_edit_post(&edit); // An unchanged or rejected edit.
    assert(edit.scratch[0]==123 && edit.scratch[1]==456);
    assert(wait_is_unedited_automatic(markers[2]));
    edit=(DK2ML_Regs){.rcx=(uintptr_t)markers[4]};
    gameplay_clear_code_edit_pre(&edit);
    AT(int,markers[4],w_action+w_code)=1;
    gameplay_clear_code_edit_post(&edit);
    assert(!wait_is_unedited_automatic(markers[4]));
    edit=(DK2ML_Regs){.rcx=(uintptr_t)markers[4]};
    gameplay_clear_code_edit_pre(&edit);
    AT(int,markers[4],w_action+w_code)=4; // Changing back stays manual.
    gameplay_clear_code_edit_post(&edit);
    assert(!wait_is_unedited_automatic(markers[4]));
    assert(InterlockedCompareExchangePointer(&wait_auto_actions[54],NULL,NULL)==markers[4]);

    clear_holds_queue(server,false);
    // A different server must not consume or execute a queued request.
    clear_holds_post_poll_115(&server_time+1);
    assert(!clear_holds_confirm(server,NULL) && AT(int,units[0],w_actions+w_count)==7);
    clear_holds_queue(server,false);
    clear_holds_reset();
    clear_holds_post_poll_115(server);
    assert(!clear_holds_confirm(server,NULL));

    int stale=wait_creation_tag();
    paused=true;
    clear_holds_queue(server,false);
    _Alignas(8) unsigned char action[0x54]={0};
    AT(int,action,w_atype)=7;
    AT(int,action,w_code)=4;
    AT(int,action,WAIT_REQUEST_STATE)=stale;
    DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
    create.r8=(uintptr_t)action;
    assert(wait_create_pre(&create,NULL)==DK2ML_SKIP_ORIGINAL);
    assert(AT(int,action,WAIT_REQUEST_STATE)==0);

    clear_delete_waypoint=fixture_clear_refuse;
    clear_holds_post_poll_115(server);
    unsigned removed;
    assert(clear_holds_confirm(server,&removed)==1 && removed==0);
    assert(AT(int,units[0],w_actions+w_count)==7);

    clear_delete_waypoint=fixture_clear_delete;
    clear_holds_queue(server,false);
    clear_holds_post_poll_115(server);
    assert(clear_holds_confirm(server,&removed)==1 && removed==2);
    assert(!clear_holds_confirm(server,NULL));
    assert(AT(int,units[0],w_actions+w_count)==5);
    const unsigned remaining[]={1,3,4,5,6};
    for(unsigned i=0;i<5;i++)assert(waypoints[0][i]==markers[remaining[i]]);
    assert(AT(int,units[0],w_route+w_index)==12);
    assert(AT(int,markers[1],w_action+w_code)==1 && AT(uint32_t,markers[1],w_action+4)==81);
    assert(AT(ContactPoint,markers[1],w_action+8).z==4 && AT(unsigned,markers[1],w_action+w_flags)==2);
    assert(AT(int,markers[3],w_action+w_code)==5 && AT(int,markers[5],w_action+w_code)==3);
    assert(AT(int,markers[4],w_action+w_code)==4 && AT(int,markers[6],w_action+w_code)==4);
    assert(AT(int,units[1],w_actions+w_count)==1 && AT(int,units[2],w_actions+w_count)==1);

    paused=false;
    // Simulate another automatic hold becoming available on the same route.
    waypoints[0][5]=markers[2];
    AT(int,units[0],w_actions+w_count)=6;
    clear_holds_queue(server,false);
    clear_holds_post_poll_115(server);
    assert(clear_holds_confirm(server,NULL) && AT(int,units[0],w_actions+w_count)==5);
    // Restore automatic Wait for Clear and a go-code alongside manual ones.
    AT(int,units[0],w_actions+w_count)=7;
    waypoints[0][5]=markers[0];waypoints[0][6]=markers[2];
    InterlockedExchangePointer(&wait_auto_actions[50],markers[0]);
    InterlockedExchangePointer(&wait_auto_actions[52],markers[2]);
    int generation=wait_creation_tag();
    clear_holds_queue(server,true);
    clear_holds_post_poll_115(server);
    assert(clear_holds_confirm(server,NULL)==2 && wait_creation_tag()==generation);
    assert(AT(int,units[0],w_actions+w_count)==6 && waypoints[0][5]==markers[0]);
    assert(AT(int,markers[0],w_action+w_code)==5);
    clear_holds_queue(server,false);
    clear_holds_post_poll_115(server);
    assert(clear_holds_confirm(server,NULL)==1 && AT(int,units[0],w_actions+w_count)==5);
    clear_holds_queue(server,false);
    clear_holds_post_poll_115(server);
    assert(clear_holds_confirm(server,&removed)==1 && removed==0);
    puts("automatic-only clear preserves manual and edited holds, including changes back to the original code");
    puts("automatic-only clear checks ownership, pause independence, payload preservation and request cancellation");

}

static void test_automatic_wait_look_edit(void) {
    _Alignas(8) unsigned char edit[0x54];
    unsigned char *current=hold+w_action;
    AT(int,current,w_atype)=7;
    AT(unsigned,current,w_flags)=2;
    AT(int16_t,current,w_clear)=484;
    layout(hold,pie,74,111);
    AT(int,pie,w_action+w_atype)=6;
    AT(unsigned,pie,w_action+w_flags)=2;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,pie,off_id);
    uint32_t id=AT(uint32_t,hold,off_id);
    InterlockedExchangePointer(&wait_auto_actions[id],hold);
    InterlockedExchange(&wait_manual_code_edits[id],0);

    DK2ML_Regs read=args(WAIT_ACTION_EDIT_READ_RETURN,NULL);
    read.rcx=(uintptr_t)edit;
    read.rbx=(uintptr_t)hold;
    read.rsi=(uintptr_t)pie; // Unrelated to the receiver in 1.16.

    // At the route endpoint a look edit inherited the active wait's code.
    layout(hold,pie,176,176);
    AT(int,current,w_code)=5;
    AT(int16_t,current,w_clear)=298;
    unsigned char original_pie[sizeof edit];
    memcpy(original_pie,pie+w_action,sizeof original_pie);
    memcpy(edit,current,sizeof edit);
    wait_action_edit_read_pre(&read,NULL);
    AT(int,edit,w_atype)=6;
    AT(unsigned,edit,w_flags)=0;
    AT(ContactPoint,edit,8)=((ContactPoint){0.014f,0,-1.743f});
    wait_action_edit_read_post(&read,NULL);
    assert(!memcmp(edit,current,sizeof edit));
    assert(!memcmp(original_pie,pie+w_action,sizeof original_pie));
    assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==AT(uint32_t,pie,off_id));

    layout(hold,pie,74,111);
    // The D hold at route index 74 received a look edit while the original pie was active.
    const int codes[]={4,1,2,3,5};
    for (unsigned i=0;i<sizeof codes/sizeof codes[0];i++) {
        AT(int,current,w_code)=codes[i];
        for (int type=6;type>=4;--type) {
            memcpy(edit,current,sizeof edit);
            wait_action_edit_read_pre(&read,NULL);
            AT(int,edit,w_atype)=type;
            AT(ContactPoint,edit,8)=((ContactPoint){1.511f,0,-4.527f});
            AT(unsigned,edit,w_flags)=4;
            wait_action_edit_read_post(&read,NULL);
            assert(!memcmp(edit,current,sizeof edit));
            assert(items[0]==hold && items[1]==pie && wait_active_pie(pie));
            assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==AT(uint32_t,pie,off_id));
        }
    }

    for (int original_code=4;original_code<=5;++original_code) {
        // Ordinary edits, including changing or clearing the code, must reach the game.
        AT(int,current,w_code)=original_code;
        InterlockedExchangePointer(&wait_auto_actions[id],hold);
        memcpy(edit,current,sizeof edit);
        wait_action_edit_read_pre(&read,NULL);
        AT(int,edit,w_atype)=6;
        AT(int,edit,w_code)=1;
        wait_action_edit_read_post(&read,NULL);
        assert(AT(int,edit,w_atype)==6 && AT(int,edit,w_code)==1);
        wait_action_edit_read_pre(&read,NULL);
        AT(int,edit,w_code)=0;
        wait_action_edit_read_post(&read,NULL);
        assert(AT(int,edit,w_atype)==6 && AT(int,edit,w_code)==0);
        wait_action_edit_read_pre(&read,NULL);
        AT(int,edit,w_code)=original_code;
        AT(int,edit,w_atype)=8;
        wait_action_edit_read_post(&read,NULL);
        assert(AT(int,edit,w_atype)==8);

        InterlockedExchange(&wait_manual_code_edits[id],1);
        wait_action_edit_read_pre(&read,NULL);
        AT(int,edit,w_atype)=6;
        wait_action_edit_read_post(&read,NULL);
        assert(AT(int,edit,w_atype)==6);

        InterlockedExchange(&wait_manual_code_edits[id],0);
        stack[0]++;
        wait_action_edit_read_pre(&read,NULL);
        wait_action_edit_read_post(&read,NULL);
        assert(AT(int,edit,w_atype)==6);

        stack[0]--;
        InterlockedExchangePointer(&wait_auto_actions[id],NULL);
        wait_action_edit_read_pre(&read,NULL);
        wait_action_edit_read_post(&read,NULL);
        assert(AT(int,edit,w_atype)==6);
    }
    puts("automatic A-D and Wait for Clear holds survive inherited-code look edits; manual orders and code changes preserved");
}

static void test_active_suppression_rejects_automatic_holds(void) {
    layout(queued,pie,8,10);
    AT(int,queued,w_action+w_atype)=17;
    AT(unsigned,queued,w_action+w_flags)=2;
    assert(wait_suppressing(human));

    _Alignas(8) unsigned char edit[0x54]={0};
    AT(int,edit,w_atype)=7;
    DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
    create.r8=(uintptr_t)edit;
    const int codes[]={5,3};
    for (unsigned i=0;i<sizeof codes/sizeof codes[0];i++) {
        AT(int,edit,w_code)=codes[i];
        AT(int,edit,WAIT_REQUEST_STATE)=wait_creation_tag();
        assert(wait_create_pre(&create,NULL)==DK2ML_SKIP_ORIGINAL);
        assert(!wait_creating && AT(int,edit,WAIT_REQUEST_STATE)==0);
    }

    // A manually placed hold still reaches the game's normal receiver.
    assert(wait_create_pre(&create,NULL)==DK2ML_CALL_ORIGINAL);
    assert(!wait_creating);
    assert(items[0]==queued && items[1]==pie);
    AT(unsigned,queued,w_action+w_flags)=0;
    assert(!wait_suppressing(human));
    AT(int,edit,WAIT_REQUEST_STATE)=wait_creation_tag();
    assert(wait_create_pre(&create,NULL)==DK2ML_CALL_ORIGINAL);
    wait_create_post(&create,NULL);
    assert(!wait_creating);
    puts("active suppression rejects automatic waits and coordination go-codes");
}

static unsigned pin_notifications;
static void record_pin(void *owner,void *waypoint,unsigned target_id) {
    assert(owner==human && waypoint==pie && target_id==81);
    ++pin_notifications;
}

static void test_player_pin_notification(void) {
    gameplay_contact_set_pie_created(record_pin);
    _Alignas(8) unsigned char action[0x54]={0};
    AT(int,action,w_atype)=6;
    AT(unsigned,action,4)=81;
    DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
    create.r8=(uintptr_t)action;
    assert(wait_create_pre(&create,NULL)==DK2ML_CALL_ORIGINAL);
    wait_create_post(&create,NULL);
    assert(pin_notifications==0); // Native creation failed.

    create.rax=(uintptr_t)pie;
    wait_create_post(&create,NULL);
    assert(pin_notifications==1);

    create.r9=1; // Branch creation.
    assert(wait_create_pre(&create,NULL)==DK2ML_CALL_ORIGINAL);
    wait_create_post(&create,NULL);
    assert(pin_notifications==1);

    create.r9=0;
    --stack[0]; // Different caller, such as plan load.
    assert(wait_create_pre(&create,NULL)==DK2ML_CALL_ORIGINAL);
    wait_create_post(&create,NULL);
    assert(pin_notifications==1);

    gameplay_contact_set_pie_created(NULL);
}

static ContactPoint reload_heading;
static unsigned reload_looks;

static void fixture_reload_look(void *owner,const ContactPoint *direction) {
    assert(owner==human && !(AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_VIEW_DIR));
    reload_heading=*direction;
    ++reload_looks;
}

static void fixture_reload_aim(void *owner,const ContactPoint *direction) {
    assert(!(AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_AIM_DIR));
    assert(owner==human && direction->x==reload_heading.x && direction->z==reload_heading.z);
    assert(AT(unsigned,human,WAIT_MOVE_FLAGS)&WAIT_LOCK_VIEW_DIR);
}

static void test_reload_look(void) {
    memset(human,0,sizeof human);
    memset(hold,0,sizeof hold);
    memset(pie,0,sizeof pie);
    memset(brain,0,sizeof brain);
    reload_active=true;
    wait_aim_ready=true;
    wait_pie_ready=true;
    wait_pie_direction=fixture_pie_direction;
    reload_look_in_direction=fixture_reload_look;
    wait_aim_in_direction=fixture_reload_aim;
    AT(void *,human,WAIT_BRAIN)=brain;
    AT(int,brain,WAIT_BRAIN_TYPE)=WAIT_PLAYER_BRAIN;
    AT(uint32_t,human,off_id)=AT(uint32_t,pie,w_action+w_ownerid)=3;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,pie,off_id)=44;
    AT(unsigned,human,WAIT_MOVE_FLAGS)=WAIT_LOCK_VIEW_DIR;
    AT(int,pie,w_action+w_atype)=4;
    AT(unsigned,pie,w_action+w_flags)=2;
    AT(ContactPoint,pie,w_action+8)=((ContactPoint){1,0,0});
    AT(int,hold,w_action+w_atype)=1;
    AT(uint32_t,hold,off_id)=45;
    layout(pie,hold,2,8);

    DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
    create.r8=(uintptr_t)(hold+w_action);
    wait_create_pre(&create,NULL);
    assert(wait_keep_active_115(human));
    create.rax=(uintptr_t)hold;
    wait_create_post(&create,NULL);
    assert(!wait_creating && !wait_auto_actions[45]);

    DK2ML_Regs collision=args(0,hold);
    AT(int,hold,w_action+w_code)=3;
    wait_collision_pre(&collision,NULL);
    assert(items[0]==pie);
    AT(int,hold,w_action+w_code)=0;
    wait_collision_pre(&collision,NULL);
    assert(items[0]==hold);
    wait_collision_post(&collision,NULL);
    assert(items[0]==pie && items[1]==hold);
    wait_collision_pre(&collision,NULL);
    AT(unsigned,hold,w_action+w_flags)=2;
    wait_collision_post(&collision,NULL);
    assert(items[0]==hold && items[1]==pie);

    DK2ML_Regs orientation={.rcx=(uintptr_t)human};
    wait_aim_orientation_pre(&orientation,NULL);
    assert(reload_looks==1 && reload_heading.x==1);
    // Vanilla temporary crouch, stopped, with both reload locks held.
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
    AT(unsigned,human,WAIT_MOVE_FLAGS)=0x39;
    AT(uint32_t,hold,w_action+w_ownerid)=3;
    AT(int,hold,w_action+WAIT_REQUEST_STATE)=2;
    assert(follow_reload_look(human) && AT(unsigned,human,WAIT_MOVE_FLAGS)==0x39);
    AT(int,hold,w_action+WAIT_REQUEST_STATE)=0;
    assert(!follow_reload_look(human));
    AT(uint32_t,human,WAIT_LOOK_OWNER)=44;
    AT(unsigned,human,WAIT_MOVE_FLAGS)=WAIT_LOCK_VIEW_DIR;
    layout(pie,NULL,3,8);
    AT(int,pie,w_action+w_atype)=6;
    AT(ContactPoint,pie,w_action+8)=((ContactPoint){0,0,-2});
    wait_aim_orientation_pre(&orientation,NULL);
    assert(reload_looks==3 && reload_heading.z==-1);
    AT(unsigned,pie,w_action+w_flags)=3;
    assert(!follow_reload_look(human));
    AT(unsigned,pie,w_action+w_flags)=2;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=48;
    assert(!follow_reload_look(human));
    AT(uint32_t,human,WAIT_LOOK_OWNER)=44;
    layout(NULL,NULL,4,8);
    assert(!follow_reload_look(human));
    reload_active=false;
    layout(pie,NULL,4,8);
    assert(!follow_reload_look(human) && reload_looks==3);
}

static void test_throw_keeps_look(void) {
    memset(human,0,sizeof human);
    memset(hold,0,sizeof hold);
    memset(pie,0,sizeof pie);
    layout(pie,hold,2,8);
    AT(int,human,w_type)=(int)w_good;
    AT(int,hold,w_action+w_atype)=WAIT_GRENADE_ACTION;
    AT(int,pie,w_action+w_atype)=6;
    AT(unsigned,pie,w_action+w_flags)=2;
    AT(uint32_t,pie,off_id)=44;
    AT(uint32_t,hold,off_id)=45;
    DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
    create.r8=(uintptr_t)(hold+w_action);
    wait_create_pre(&create,NULL);
    assert(wait_keep_active_115(human));
    create.rax=(uintptr_t)hold;
    wait_create_post(&create,NULL);

    DK2ML_Regs collision=args(0,hold);
    wait_collision_pre(&collision,NULL);
    assert(items[0]==hold && items[1]==pie);
    AT(unsigned,hold,w_action+w_flags)=2;
    wait_collision_post(&collision,NULL);
    assert(items[0]==hold && items[1]==pie);

    uint32_t command[2]={0};
    DK2ML_Regs turn={.rcx=(uintptr_t)human,.rdx=(uintptr_t)command};
    AT(uint32_t,human,0x200)=44;
    AT(unsigned,human,0x1fc)=8;
    wait_throw_turn_pre(&turn,NULL);
    assert(!(AT(unsigned,human,0x1fc)&8));
    wait_throw_turn_post(&turn,NULL);
    assert(AT(unsigned,human,0x1fc)&8); // Native windup deferred.
    wait_throw_turn_pre(&turn,NULL);
    AT(uint32_t,human,0x200)=0; // Native windup took control.
    AT(unsigned,human,0x1fc)=0x18;
    wait_throw_turn_post(&turn,NULL);
    assert(AT(unsigned,human,0x1fc)==0x18);

    AT(unsigned,pie,w_action+w_flags)=3; // Player cancelled.
    wait_throw_turn_pre(&turn,NULL);
    assert(!turn.scratch[0]);
}

static int look_creations;
static void *fake_create_look(void *owner,int type,void *action,bool branch,bool preview) {
    assert(owner==human && type==w_good && !branch && !preview);
    ++look_creations;
    assert(wait_creating==human && look_creations==1);
    memcpy(pie+w_action,action,w_action_size);
    AT(unsigned,pie,w_action+w_flags)&=~2u;
    if (AT(int,hold,w_action+w_atype)==1) layout(pie,hold,8,8);
    else {
        layout(hold,queued,2,8);
        items[2]=pie;
    }
    return pie;
}

static void test_direct_look_conversion(void) {
    wait_create_waypoint=fake_create_look;
    wait_aim_owner=fixture_hold_owner;
    for (int kind=4;kind<=6;++kind) for (int grenade=0;grenade<=1;++grenade) {
        memset(human,0,sizeof human);
        memset(hold,0,sizeof hold);
        layout(hold,queued,2,8);
        AT(int,human,w_actions+w_count)=2;
        AT(int,human,w_type)=(int)w_good;
        AT(uint32_t,human,off_id)=AT(uint32_t,hold,w_action+w_ownerid)=30;
        AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,hold,off_id)=45;
        AT(uint32_t,pie,off_id)=44;
        AT(int,hold,w_action+w_atype)=kind;
        AT(int,hold,w_action+w_wpindex)=2;
        AT(unsigned,hold,w_action+w_flags)=grenade?2:4;
        AT(ContactPoint,hold,w_action+8)=((ContactPoint){1,0,3});
        look_creations=0;
        for (int i=0;i<100;++i) {
            DK2ML_Regs edit={0};
            edit.scratch[0]=(uintptr_t)hold;
            gameplay_look_edit(&edit,true);
            AT(int,hold,w_action+w_atype)=grenade?WAIT_GRENADE_ACTION:1;
            AT(ContactPoint,hold,w_action+8)=((ContactPoint){0,0,(float)i});
            gameplay_look_edit(&edit,false);
            assert(look_creations==1 && !wait_creating && items[0]==hold);
            assert(AT(ContactPoint,hold,w_action+8).z==(float)i);
            if (i<50) {
                assert(items[1]==pie && items[2]==queued && wait_active_pie(pie));
                assert(AT(int,pie,w_action+w_atype)==kind);
                assert(AT(ContactPoint,pie,w_action+8).z==(i?7:3));
                assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==44);
                AT(ContactPoint,pie,w_action+8).z=7;
                if (i==49) {
                    items[1]=queued;
                    AT(int,human,w_actions+w_count)=2;
                }
            } else assert(items[1]==queued && AT(int,human,w_actions+w_count)==2);
        }
    }
    wait_create_waypoint=NULL;
}

static void *fixture_look_owner(void *entity) {
    assert(entity==hold || entity==pie);
    return human;
}

static void fixture_delete_copy(void *owner,void *waypoint) {
    assert(owner==human && waypoint==pie && items[1]==pie);
    assert(AT(int,human,w_actions+w_count)==3);
    items[1]=items[2];
    AT(int,human,w_actions+w_count)=2;
    AT(uint32_t,human,WAIT_LOOK_OWNER)=0;
}

static void edit_look_fixture(void *waypoint,int type,float x) {
    DK2ML_Regs edit={0};
    edit.scratch[0]=(uintptr_t)waypoint;
    gameplay_look_edit(&edit,true);
    AT(int,waypoint,w_action+w_atype)=type;
    AT(ContactPoint,waypoint,w_action+8)=((ContactPoint){x,0,3});
    gameplay_look_edit(&edit,false);
}

static void test_superseded_look(void) {
    wait_create_waypoint=fake_create_look;
    wait_aim_owner=fixture_look_owner;
    enum { SYNC_EDIT, RELOAD_EDIT, DIRECT_EDIT, LATER_LOOK, NEW_LOOK, RETRY_DELETE, CASE_COUNT };
    for (int scenario=0;scenario<CASE_COUNT;scenario++) {
        wait_aim_reset();
        memset(hold,0,sizeof hold);
        memset(queued,0,sizeof queued);
        layout(hold,queued,2,8);
        AT(int,human,w_actions+w_count)=2;
        AT(int,human,w_type)=(int)w_good;
        AT(uint32_t,human,off_id)=AT(uint32_t,hold,w_action+w_ownerid)=509;
        AT(uint32_t,human,WAIT_LOOK_OWNER)=AT(uint32_t,hold,off_id)=1009;
        AT(uint32_t,pie,off_id)=1015;
        AT(int,hold,w_action+w_atype)=6;
        AT(int,hold,w_action+w_wpindex)=2;
        AT(unsigned,hold,w_action+w_flags)=2;
        look_creations=0;
        clear_delete_waypoint=fixture_delete_copy;
        edit_look_fixture(hold,scenario==RELOAD_EDIT?1:WAIT_GRENADE_ACTION,1);
        assert(preserved_looks[1015].source==1009 && items[1]==pie);
        assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==1015);
        if (scenario==DIRECT_EDIT) {
            edit_look_fixture(pie,6,7);
            assert(!preserved_looks[1015].copy);
            edit_look_fixture(hold,6,8);
            assert(items[1]==pie && AT(ContactPoint,pie,w_action+8).x==7);
            continue;
        }
        if (scenario==LATER_LOOK || scenario==NEW_LOOK) {
            AT(uint32_t,queued,off_id)=1016;
            AT(uint32_t,queued,w_action+w_ownerid)=509;
            AT(int,queued,w_action+w_atype)=4;
            AT(int,queued,w_action+w_wpindex)=scenario==LATER_LOOK?8:2;
            DK2ML_Regs create=args(WAIT_CREATE_EVENT_RETURN,NULL);
            create.r8=(uintptr_t)(queued+w_action);
            wait_create_pre(&create,NULL);
            create.rax=(uintptr_t)queued;
            wait_create_post(&create,NULL);
            if (scenario==LATER_LOOK) assert(items[1]==pie && preserved_looks[1015].copy==pie);
            else assert(items[1]==queued && !AT(uint32_t,human,WAIT_LOOK_OWNER));
            continue;
        }
        if (scenario==RETRY_DELETE) {
            clear_delete_waypoint=fixture_clear_refuse;
            edit_look_fixture(hold,6,4);
            assert(preserved_looks[1015].copy==pie && AT(uint32_t,human,WAIT_LOOK_OWNER)==1015);
            clear_delete_waypoint=fixture_delete_copy;
        }
        // Jabba's grenade became a sync marker before the manual look edit.
        if (scenario==SYNC_EDIT) AT(int,hold,w_action+w_atype)=WAIT_SYNC_ACTION;
        edit_look_fixture(hold,scenario==RELOAD_EDIT?5:6,8);
        assert(items[0]==hold && items[1]==queued && !preserved_looks[1015].copy);
        assert(AT(uint32_t,human,WAIT_LOOK_OWNER)==1009 && look_creations==1);
    }
    wait_create_waypoint=NULL;
    clear_delete_waypoint=NULL;
    puts("manual look supersedes only the matching preserved grenade or reload copy");
}

static unsigned divergence_logs,visual_logs,lock_logs,recovery_logs;
static void trace_log(const char *format,...) {
    if (strstr(format,"PIE-DIVERGENCE")) ++divergence_logs;
    if (strstr(format,"PIE-VISUAL")) ++visual_logs;
    if (strstr(format,"PIE-LOCK")) ++lock_logs;
    if (strstr(format,"PIE-RECOVERY")) ++recovery_logs;
}

static void test_pie_trace(void) {
    static const DK2ML_API logger={.Log=trace_log};
    api=&logger;
    wait_diagnostics_active=true;
    wait_facing_ready=true;
    wait_facing_reset();
    AT(uint32_t,human,off_id)=568;
    memcpy(human+0x220,"Fati",5);
    wait_cache_name(human);
    assert(!strcmp(wait_name(568).text,"Fati"));
    layout(hold,pie,44,49);
    AT(int,hold,w_action+w_atype)=7;
    AT(uint32_t,pie,off_id)=581;
    AT(uint32_t,pie,w_action+w_ownerid)=568;
    AT(int,pie,w_action+w_atype)=6;
    AT(unsigned,pie,w_action+w_flags)=2;
    AT(ContactPoint,pie,w_action+8)=((ContactPoint){0,0,-1});
    wait_pie_direction=fixture_pie_direction;
    WaitFacingState *state=&wait_facing_states[568];
    state->server=server;
    state->human=human;
    WaitFacingSample sample={.aim={1,0,0},.lock=581};
    wait_trace_lock(state,568,581,&sample,"test");
    wait_trace_lock(state,568,581,&sample,"test");
    wait_trace_lock(state,568,582,&sample,"test");
    wait_trace_lock(state,568,0,&sample,"test");
    assert(lock_logs==3);
    wait_trace_recovery(human,hold,pie,"combat-target");
    wait_trace_recovery(human,hold,pie,"combat-target");
    assert(recovery_logs==1);
    wait_trace_divergence(state,568,100,&sample);
    wait_trace_divergence(state,568,300,&sample);
    assert(!divergence_logs);
    sample.target_alive=true;
    wait_trace_divergence(state,568,301,&sample);
    sample.target_alive=false;
    wait_trace_divergence(state,568,400,&sample);
    assert(!divergence_logs);
    wait_trace_divergence(state,568,601,&sample);
    wait_trace_divergence(state,568,700,&sample);
    assert(divergence_logs==1);
    sample.aim=(ContactPoint){0.4f,0,-0.92f};
    wait_trace_divergence(state,568,701,&sample);
    assert(!state->diverging_pie);

    _Alignas(8) unsigned char client[0x280]={0};
    AT(uint32_t,client,off_id)=581;
    AT(int,client,WAIT_CLIENT_TYPE)=6;
    AT(uint32_t,client,WAIT_CLIENT_OWNER)=568;
    DK2ML_Regs regs={.rcx=(uintptr_t)client};
    wait_client_pie_pre(&regs,NULL);
    for (int i=0;i<605;i++) {
        AT(int,client,WAIT_CLIENT_CODE)=i%2;
        wait_client_pie_post(&regs,NULL);
        wait_client_pie_post(&regs,NULL);
    }
    assert(visual_logs==605);
    wait_client_lifecycle_pre(&regs,"client-delete");
    assert(visual_logs==606 && !wait_client_pies[581].waypoint);
    wait_facing_reset();
    assert(!strcmp(wait_name(568).text,"?"));
    puts("pie trace lock changes, names, recovery, divergence and visual lifetime passed");
}

int main(void) {
    wait_facing_init(false);
    wait_pie_init();
    wait_aim_init();
    wait_pie_ready=true;
    wait_pie_image=0x140000000;
    wait_trigger=trigger;
    w_flags=0x34;
    AT(uint32_t,hold,off_id)=45;
    AT(uint32_t,pie,off_id)=44;
    AT(int,pie,w_action+w_atype)=6;
    AT(unsigned,pie,w_action+w_flags)=2;
    AT(uint32_t,pie,w_action+4)=81;
    AT(ContactPoint,pie,w_action+8)=((ContactPoint){0.25f,0,0.75f});
    AT(int,hold,w_action+w_atype)=7;

    layout(pie,queued,8,8);
    request(4,false);
    layout(pie,queued,8,8);
    InterlockedExchange(&wait_manual_code_edits[45],1);
    request(5,true);
    assert(wait_is_unedited_automatic(hold));
    assert(items[0]==hold && items[1]==pie && items[2]==queued);

    AT(int,pie,w_action+w_code)=3;
    layout(pie,queued,8,8);
    request(4,true);
    assert(items[0]==pie && items[1]==hold && items[2]==queued);
    AT(int,hold,w_action+w_wpindex)=8;
    DK2ML_Regs collision=args(WAIT_STANDING_COLLISION_RETURN,pie);
    wait_collision_pre(&collision,NULL);
    assert(triggers==0 && items[0]==pie);
    AT(int,pie,w_action+w_code)=0;
    paused=true;
    wait_collision_pre(&collision,NULL);
    wait_collision_post(&collision,NULL);
    assert(triggers==0 && items[0]==pie && items[1]==hold);
    paused=false;
    collision=args(WAIT_STANDING_COLLISION_RETURN,pie);
    wait_collision_pre(&collision,NULL);
    wait_collision_post(&collision,NULL);
    assert(triggers==1 && items[0]==hold && items[1]==pie);

    AT(unsigned,hold,w_action+w_flags)=0;
    layout(pie,hold,2,8);
    collision=args(0x2a8aff,hold);
    wait_collision_pre(&collision,NULL);
    assert(items[0]==hold && items[1]==pie && triggers==1);
    wait_collision_post(&collision,NULL);
    assert(items[0]==pie && items[1]==hold);
    collision=args(0x2a8aff,hold);
    wait_collision_pre(&collision,NULL);
    trigger(hold);  // Native collision accepts and activates the hold.
    wait_collision_post(&collision,NULL);
    assert(items[0]==hold && items[1]==pie && items[2]==queued);
    assert(AT(uint32_t,pie,w_action+4)==81);
    assert(AT(ContactPoint,pie,w_action+8).z==0.75f);

    AT(unsigned,hold,w_action+w_flags)=0;
    wait_pie_reset();
    assert(!wait_is_automatic(hold));
    puts("automatic hold creation, pie preservation and collision ordering passed");
    test_wait_aim_completion();
    test_wait_aim_sync_release();
    test_clear_holds();
    test_automatic_wait_look_edit();
    test_active_suppression_rejects_automatic_holds();
    test_player_pin_notification();
    test_reload_look();
    test_throw_keeps_look();
    test_direct_look_conversion();
    test_superseded_look();
    test_pie_trace();
    return 0;
}
