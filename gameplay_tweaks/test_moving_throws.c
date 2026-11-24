#undef NDEBUG
#include <assert.h>
#include "moving_throws.c"
#include <stdlib.h>
#include <stdio.h>

int main(void) {
    image=(uintptr_t)calloc(1,0x1000000);
    uintptr_t h=(uintptr_t)calloc(1,0x1600),a=(uintptr_t)calloc(1,0x200);
    uintptr_t server=(uintptr_t)calloc(1,0x400), item=(uintptr_t)calloc(1,0x60);
    assert(image && h && a && server && item);
    uintptr_t actions[2]={a,0};
    P(image,0xff2838)=server;P(server,0x2e8+8)=h;P(server,0x2e8+16)=a;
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
    V(a,0x144)=(Vec3){0,1,1};assert(throw_exclusion(h,a));
    V(a,0x144)=(Vec3){0,1,0};assert(!throw_exclusion(h,a));
    V(a,0x144)=(Vec3){1,1,0};assert(!throw_exclusion(h,a));
    U(h,0x1fc)=STAND;action_pre(&action_regs,NULL);assert(!action_regs.scratch[0]);
    U(h,0x1fc)=0;entering_from_run=a;action_pre(&action_regs,NULL);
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
    uintptr_t walk=(uintptr_t)calloc(1,0x58),throw_clip=(uintptr_t)calloc(1,0x58);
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
    assert(finish_pre(&finish_regs,NULL)==DK2ML_CALL_ORIGINAL);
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
    assert(miss_radius(3.0f)==0.0f && fabsf(miss_radius(10.0f)-1.2f*7.0f/17.0f)<1e-6f);
    assert(fabsf(miss_radius(20.0f)-1.2f)<1e-6f && miss_radius(25.0f)==miss_radius(20.0f));
    precise_distance=20.0f;assert(miss_radius(25.0f)==0.0f);precise_distance=3.0f;
    P(h,0)=vtable;P(vtable,8)=human_type=456;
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
    U(cmd_regs.rdx,0x64)=3;
    release_pre(&release_regs,NULL);assert(!release_regs.scratch[0]);
    U(cmd_regs.rdx,0x64)=0;V(item,0x40)=(Vec3){0,1,1};
    release_pre(&release_regs,NULL);assert(!release_regs.scratch[0]);
    V(item,0x40)=(Vec3){0,1,0};max_miss=0.0f;
    release_pre(&release_regs,NULL);assert(!release_regs.scratch[0]);
    puts("PASS: removed go code, planned throw geometry, walking snapshot scope, animation blend, release and sprint handoff");
    puts("PASS: linear spread, independent standing spread, target restoration, door and corner exclusions");
}
