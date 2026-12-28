#include "phasing.h"
#include <assert.h>
#include <stdio.h>
static Position p(float x,float z){return (Position){x,0,z};}
static PhaseAim aim(double x,double z){return (PhaseAim){true,x,z};}
static const PhaseAim idle={0};
static PhaseResult check(Position a,Position b,Position o,bool friendly,PhaseAim own,PhaseAim other,double core) {
    return phase_evaluate(a,b,o,friendly,true,own,other,0,true,.5,core);
}
static double relative_scale(Position a,Position b,Position o,Position peer_end) {
    double fraction=phase_relative_fraction(a,b,o,peer_end,.5);
    return phase_step_scale(a,b,o,false,true,idle,idle,0,true,.5,.2,.5,true,fraction,false);
}
static void test_relative(void) {
    // Identical movement in close formation, both update orders.
    assert(fabs(relative_scale(p(0,0),p(.2f,0),p(.3f,0),p(.5f,0))-1)<1e-6);
    assert(fabs(relative_scale(p(.3f,0),p(.5f,0),p(0,0),p(.2f,0))-1)<1e-6);
    assert(relative_scale(p(0,0),p(.2f,0),p(0,.3f),p(.2f,.3f))==1);
    // Faster actor retains shared velocity; slower actor is not penalized.
    assert(fabs(relative_scale(p(0,0),p(.2f,0),p(.3f,0),p(.4f,0))-.75)<1e-6);
    assert(fabs(relative_scale(p(0,0),p(.2f,0),p(.3f,0),p(.48f,0))-.95)<1e-6);
    assert(relative_scale(p(.3f,0),p(.4f,0),p(0,0),p(.2f,0))==1);
    // Stationary, opposing, separating, no contact, and a peer entering from
    // beyond the original stationary sweep.
    assert(relative_scale(p(0,0),p(.2f,0),p(.3f,0),p(.3f,0))==.5);
    assert(relative_scale(p(0,0),p(.2f,0),p(.3f,0),p(.1f,0))==.5);
    assert(relative_scale(p(0,0),p(-.2f,0),p(.3f,0),p(.3f,0))==1);
    assert(relative_scale(p(0,0),p(.2f,0),p(0,1),p(.2f,1))==1);
    assert(relative_scale(p(0,0),p(.2f,0),p(.9f,0),p(.3f,0))==.5);
    assert(relative_scale(p(.9f,0),p(.3f,0),p(0,0),p(.2f,0))==.5);
    assert(relative_scale(p(0,0),p(.2f,0),(Position){.3f,2,0},(Position){.1f,2,0})==1);
    assert(phase_relative_fraction(p(0,0),p(0,0),p(.3f,0),p(.1f,0),.5)==0);
    // The existing predictor handles a live route whose waypoint timer still
    // prevents motion, and a route whose final segment ends this tick.
    Position route[]={p(.4f,0)},end;
    unsigned char params[12]={0};
    assert(phase_predict(p(.3f,0),route,params,1,0,100,16,.2f,&end));
    assert(relative_scale(p(0,0),p(.2f,0),p(.3f,0),end)==.5);
    assert(phase_predict(p(.3f,0),route,params,1,0,0,16,.2f,&end));
    assert(fabs(relative_scale(p(0,0),p(.2f,0),p(.3f,0),end)-.75)<1e-6);
    // Invalid/unavailable peer prediction retains the original soft speed,
    // while no relative movement must never bypass the original hard rules.
    assert(phase_step_scale(p(0,0),p(.2f,0),p(.3f,0),false,true,idle,idle,0,true,.5,.2,.5,false,0,false)==.5);
    assert(phase_step_scale(p(0,0),p(.2f,0),p(.3f,0),true,true,idle,idle,0,true,.5,.2,.5,true,0,false)==0);
    assert(phase_step_scale(p(0,0),p(.1f,0),p(.4f,0),true,true,aim(1,0),idle,0,true,.5,.2,.5,true,0,false)==0);
    assert(phase_step_scale(p(.4f,0),p(.45f,0),p(0,0),true,true,idle,idle,1,true,.5,.2,.5,true,1,false)==1);
    assert(phase_step_scale(p(.4f,0),p(.2f,0),p(0,0),true,true,idle,idle,1,true,.5,.3,.5,true,0,false)==0);
    assert(phase_step_scale(p(.55f,0),p(.4f,0),p(0,0),true,true,aim(1,0),idle,0,true,.5,.2,.5,true,1,false)==.5);
    // Two moving troopers can enter the core at half squeeze speed.
    // With separation disabled the legacy core pass still applies.
    assert(phase_step_scale(p(.3f,0),p(.1f,0),p(0,0),true,true,idle,idle,-1,false,.5,.2,.4,true,1,true)==.2);
    assert(phase_step_scale(p(-.3f,0),p(-.1f,0),p(0,0),true,true,idle,idle,1,false,.5,.2,.4,true,1,true)==.2);
    assert(phase_step_scale(p(.1f,0),p(.3f,0),p(0,0),true,true,idle,idle,1,false,.5,.2,.6,true,0,true)==.3);
    assert(phase_step_scale(p(.4f,0),p(.3f,0),p(0,0),true,true,idle,idle,0,true,.5,.2,.4,true,1,true)==.4);
    assert(phase_step_scale(p(.3f,0),p(.1f,0),p(0,0),true,true,idle,idle,-1,true,.5,.2,.4,true,1,false)==0);
    assert(phase_step_scale(p(.3f,0),p(.1f,0),p(0,0),false,true,idle,idle,0,true,.5,.2,.4,true,1,true)==.4);
    assert(!phase_core_pass(p(.3f,0),p(.1f,0),p(0,0),true,true,aim(-1,0),idle,.2,true));
    assert(phase_core_pass(p(.3f,0),p(.1f,0),p(0,0),true,true,aim(1,0),idle,.2,true));
    assert(!phase_core_pass(p(.3f,0),p(.1f,0),p(0,0),true,false,idle,idle,0,true));
    // Actual outward motion takes priority over the moving-core penalty,
    // a stale follower role, or a peer's predicted approach.
    assert(phase_step_scale(p(.1f,0),p(.15f,0),p(0,0),true,true,idle,idle,-1,true,.5,.2,.5,true,1,true)==1);
    // Escape also works with a standing, engaging friendly and no peer prediction.
    assert(phase_step_scale(p(.1f,0),p(.15f,0),p(0,0),true,true,aim(1,0),idle,0,true,.5,.2,.5,false,0,false)==1);
    assert(phase_step_scale(p(.4f,0),p(.45f,0),p(0,0),true,true,idle,idle,-1,true,.5,.2,.5,false,0,false)==1);
    assert(phase_friendly_separating(p(.1f,0),p(.1f,.1f),p(0,0),true,true,.5));
    assert(!phase_friendly_separating(p(.1f,0),p(.1f,0),p(0,0),true,true,.5));
    assert(!phase_friendly_separating(p(.1f,0),p(-.2f,0),p(0,0),true,true,.5));
    assert(!phase_friendly_separating(p(.1f,0),p(.2f,0),(Position){0,2,0},true,true,.5));
    assert(!phase_friendly_separating(p(.6f,0),p(.7f,0),p(0,0),true,true,.5));
    assert(!phase_friendly_separating(p(.1f,0),p(.2f,0),p(0,0),false,true,.5));
    assert(!phase_friendly_separating(p(.1f,0),p(.2f,0),p(0,0),true,false,.5));
    puts("Solid Characters: relative phasing, hard contacts and friendly separation passed.");
}
int main(void) {
    test_relative();
    assert(fabsf(phase_radius(.273f)-.25f)<.001f);
    assert(fabsf(phase_core(.37f,.25f)-.25f)<.001f);
    assert(phase_core(-1,.25f)==0);
    assert(fabsf(phase_core(NAN,.25f)-.10f)<.001f);
    assert(phase_speed_percent(52)==50&&phase_speed_percent(100)==75&&phase_speed_percent(2)==25);
    assert(check(p(-.8f,0),p(-.6f,0),p(0,0),true,idle,idle,.3)==PHASE_NORMAL);
    assert(check(p(-.55f,0),p(-.4f,0),p(0,0),true,idle,idle,.3)==PHASE_SLOW);
    assert(check(p(-.4f,0),p(-.2f,0),p(0,0),true,idle,idle,.3)==PHASE_BLOCKED);
    assert(check(p(-.4f,0),p(.4f,0),p(0,0),true,idle,idle,0)==PHASE_SLOW);
    assert(check(p(-.55f,0),p(-.4f,0),p(0,0),true,idle,idle,.5)==PHASE_BLOCKED);
    assert(check(p(-.55f,0),p(-.4f,0),p(0,0),false,idle,idle,.3)==PHASE_SLOW);
    assert(check(p(-.55f,0),p(-.4f,0),p(0,0),true,idle,aim(1,0),.3)==PHASE_BLOCKED);
    assert(check(p(0,-.55f),p(0,-.4f),p(0,0),true,idle,aim(1,0),.3)==PHASE_BLOCKED);
    assert(check(p(.55f,0),p(.4f,0),p(0,0),true,idle,aim(1,0),.3)==PHASE_SLOW);
    assert(check(p(.4f,0),p(.2f,0),p(0,0),true,aim(1,0),idle,.3)==PHASE_BLOCKED);
    assert(check(p(.55f,0),p(.4f,0),p(0,0),true,aim(1,0),aim(-1,0),.3)==PHASE_SLOW);
    assert(check(p(-.55f,0),p(-.4f,0),p(0,0),true,aim(1,0),aim(-1,0),.3)==PHASE_BLOCKED);
    assert(check(p(-.55f,0),p(-.4f,0),p(0,0),true,aim(-1,0),aim(1,0),.3)==PHASE_SLOW);
    assert(check(p(.2f,0),p(.25f,0),p(0,0),true,idle,idle,.3)==PHASE_SLOW);
    assert(check(p(.2f,0),p(.1f,0),p(0,0),true,idle,idle,.3)==PHASE_BLOCKED);
    assert(check(p(.4f,0),p(.45f,0),p(0,0),true,aim(1,0),idle,.3)==PHASE_NORMAL);
    assert(phase_evaluate(p(.4f,0),p(.45f,0),p(0,0),true,true,idle,idle,1,true,.5,.3)==PHASE_NORMAL);
    assert(phase_evaluate(p(.4f,0),p(.2f,0),p(0,0),true,true,idle,idle,1,true,.5,.3)==PHASE_BLOCKED);
    assert(!phase_contact(p(0,0),p(1,0),(Position){.5f,3,0},.5));
    assert(phase_contact(p(-1,0),p(1,0),p(0,0),.3));
    assert(!phase_retreat(p(0,0),p(0,1),aim(1,0)));
    assert(phase_retreat(p(0,0),p(-1,1),aim(1,0)));
    Position points[]={p(1,0),p(1,1),p(2,1)},end;
    unsigned char params[36]={0};
    assert(phase_predict(p(0,0),points,params,3,0,0,16,.5f,&end)&&fabsf(end.x-.5f)<.001f&&end.z==0);
    assert(phase_predict(p(0,0),points,params,3,0,0,16,1.5f,&end)&&end.x==1&&fabsf(end.z-.5f)<.001f);
    params[0]=1;
    assert(phase_predict(p(0,0),points,params,3,0,0,16,1.5f,&end)&&end.x==1&&end.z==0);
    assert(phase_predict(p(0,0),points,params,3,0,100,16,1.5f,&end)&&end.x==0&&end.z==0);
    assert(!phase_predict(p(0,0),points,params,3,-1,0,16,1.5f,&end));
    /* Existing queue and swept geometry contracts remain callable. */
    TrafficHold hold={0};
    assert(traffic_priority(&hold,p(0,0),p(.4f,0),1,0,1,0,1)==-1);
    puts("Solid Characters: radii, full/soft contact, engagement, independent retreat, core, separation, leader and path prediction passed.");
    return 0;
}
