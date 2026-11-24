#pragma once
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
static float character_radius=.25f;
static inline float valid_radius(float value) {return !isfinite(value)?.25f:fmaxf(.05f,fminf(.45f,value));}
static inline double body_distance(void) {return 2.0*valid_radius(character_radius);}
typedef struct {float x,y,z;} Position;
typedef bool (*SlideClear)(Position,Position,void *);
typedef struct {bool active;int side,gate,stalled,reason;Position goal,gates[2],last;double now,side_until,progress_at;} Detour;
static inline bool avoidance_latch(bool current,double nearest) {return current?nearest<=body_distance()+.40:nearest<=body_distance()+.25;}
static double distance_xz(Position a,Position b) {return hypot((double)a.x-b.x,(double)a.z-b.z);}
typedef struct {int role;double axis_x,axis_z,last_time;} TrafficHold;
static int traffic_priority(TrafficHold *hold,Position a,Position b,double ax,double az,double bx,double bz,double now) {
    double al=hypot(ax,az),bl=hypot(bx,bz),rx=b.x-a.x,rz=b.z-a.z;
    if(!isfinite(al)||!isfinite(bl)||!isfinite(rx)||!isfinite(rz)||
       hypot(rx,rz)>body_distance()+.25||fabs(a.y-b.y)>.8) {hold->role=0;return 0;}
    bool a_moving=al>.00001,b_moving=bl>.00001;
    if(a_moving){ax/=al;az/=al;}
    if(b_moving){bx/=bl;bz/=bl;}
    if(hold->role&&now>=hold->last_time) {
        // Keep the queue order until physical separation, not a timer or
        // agreement between future routes. An explicit leader reversal ends it.
        double leader_dot=hold->role>0?(a_moving?ax*hold->axis_x+az*hold->axis_z:0):
            (b_moving?bx*hold->axis_x+bz*hold->axis_z:0);
        if(leader_dot>=-.75){hold->last_time=now;return hold->role;}
        hold->role=0;
    } else hold->role=0;
    if(!a_moving&&!b_moving)return 0;
    if(a_moving&&b_moving&&ax*bx+az*bz<0)return 0;
    double common_x=(a_moving?ax:0)+(b_moving?bx:0),common_z=(a_moving?az:0)+(b_moving?bz:0);
    double length=hypot(common_x,common_z);if(length<.00001)return 0;
    common_x/=length;common_z/=length;
    double along=rx*common_x+rz*common_z;
    if(fabs(along)<.08)return 0; // Canonical pair's ID breaks only genuine ties.
    hold->role=along<0?1:-1;hold->axis_x=common_x;hold->axis_z=common_z;hold->last_time=now;
    return hold->role;
}
static inline bool tolerant_escape(Position start,Position end,Position other) {
    double before=distance_xz(start,other),after=distance_xz(end,other);
    return before<body_distance()&&after>=before-.01&&after>=fmax(0,body_distance()-.03);
}
static inline int route_goal_index(Position start,const Position *points,int index,int limit) {
    double walked=distance_xz(start,points[index]);
    while(index<limit&&walked<2.2){walked+=distance_xz(points[index],points[index+1]);index++;}
    return index;
}
static inline int clear_rejoin_index(Position start,const Position *points,int index,int limit,const Position *humans,size_t count) {
    int chosen=route_goal_index(start,points,index,limit);
    double walked=0;for(int i=index;i<=chosen;i++)walked+=distance_xz(i==index?start:points[i-1],points[i]);
    while(chosen<limit&&walked<4.4) {
        bool occupied=false;for(size_t i=0;i<count;i++)if(distance_xz(points[chosen],humans[i])<body_distance()+.30){occupied=true;break;}
        if(!occupied)break;
        walked+=distance_xz(points[chosen],points[chosen+1]);chosen++;
    }
    return chosen;
}
static bool human_clear(Position start,double dx,double dz,double distance,
                        const Position *obstacles,size_t count,double radius) {
    for(size_t i=0;i<count;i++) {
        double rx=(double)start.x-obstacles[i].x,rz=(double)start.z-obstacles[i].z;
        double dot=rx*dx+rz*dz,initial=rx*rx+rz*rz;
        if(initial<radius*radius) {if(dot < -1e-7) {
                double travel=fmax(0,fmin(distance,-dot));
                double closest=hypot(rx+dx*travel,rz+dz*travel);
                if(closest<sqrt(initial)-.01||closest<fmax(0,radius-.03))return false;
            }continue;}
        double travel=fmax(0,fmin(distance,-dot));
        double x=rx+dx*travel,z=rz+dz*travel;
        if(x*x+z*z<radius*radius)return false;
    }
    return true;
}
static bool segment_clear_radius(Position a,Position b,const Position *obstacles,size_t count,double radius) {
    double len=distance_xz(a,b);
    return len<1e-8||human_clear(a,(b.x-a.x)/len,(b.z-a.z)/len,len,obstacles,count,radius);
}
static bool humans_on_segment(Position a,Position b,const Position *obstacles,size_t count) {
    return segment_clear_radius(a,b,obstacles,count,body_distance()+.25);
}
// Avoidance may choose a direction, but only physical body contact may stop
// forward progress. Native forward steps already follow the game's wall path.
static Position soft_step(Position start,Position desired,const Position *humans,size_t count,
                          int *side,bool native_forward,bool hold_side,SlideClear clear,void *context) {
    double step=distance_xz(start,desired);
    if(!isfinite(step)||step<.00001||step>.5)return start;
    if(segment_clear_radius(start,desired,humans,count,body_distance())&&(native_forward||clear(start,desired,context)))return desired;
    double dx=(desired.x-start.x)/step,dz=(desired.z-start.z)/step;
    if(!*side)*side=1;
    for(int pass=0;pass<(hold_side?1:2);pass++)for(int degrees=15;degrees<=90;degrees+=15) {
        int chosen=pass?-*side:*side;double angle=chosen*degrees*.017453292519943295;
        double c=cos(angle),s=sin(angle);
        Position next={start.x+(float)((dx*c-dz*s)*step),desired.y,start.z+(float)((dx*s+dz*c)*step)};
        if(segment_clear_radius(start,next,humans,count,body_distance())&&clear(start,next,context)) {*side=chosen;return next;}
    }
    return start;
}
// Fixed world-space gates persist across updates. Do not rotate a sidestep
// from the changing native movement heading on each update.
static bool slide_step(Position start,Position desired,Position goal,const Position *obstacles,size_t count,
                       Detour *plan,SlideClear clear,void *context,Position *result) {
    double step=distance_xz(start,desired),goal_distance=distance_xz(start,goal);
    plan->reason=0;
    if(!isfinite(step)||!isfinite(goal_distance)){plan->reason=1;return false;}
    if(step<.00001){plan->reason=2;return false;}
    if(step>.5){plan->reason=3;return false;}
    if(goal_distance<.00001){plan->reason=4;return false;}
    if(plan->active&&distance_xz(goal,plan->goal)>.05)plan->active=false;
    if(plan->active) {
        if(plan->now>=plan->side_until&&humans_on_segment(start,goal,obstacles,count)&&clear(start,goal,context))plan->active=false;
        else {
            plan->stalled=distance_xz(start,plan->last)<.001?plan->stalled+1:0;
            if(distance_xz(start,plan->last)>=.001)plan->progress_at=plan->now;
            if(plan->now>=plan->side_until&&plan->now-plan->progress_at>=500){plan->active=false;plan->side=-plan->side;plan->side_until=plan->now+400;plan->progress_at=plan->now;}
        }
    }
    plan->last=start;
    double gx=(goal.x-start.x)/goal_distance,gz=(goal.z-start.z)/goal_distance;
    if(!plan->active) {
        double nearest=1.8;int blocker=-1;bool occupied=false;
        for(size_t i=0;i<count;i++) {
            double x=(double)obstacles[i].x-start.x,z=(double)obstacles[i].z-start.z;
            double along=x*gx+z*gz,across=x*gz-z*gx;
            if(along<=0||along>=nearest||along>goal_distance||fabs(across)>=body_distance()+.25)continue;
            if(distance_xz(goal,obstacles[i])<body_distance()){occupied=true;continue;}
            nearest=along;blocker=(int)i;
        }
        if(blocker<0){plan->reason=occupied?6:5;return false;}
        if(!plan->side)plan->side=1;
        const double gaps[]={body_distance()+.35,body_distance()+.25,body_distance()+.20,body_distance()+.15};
        for(int attempt=0;attempt<8;attempt++) {
            if(attempt%2&&plan->now<plan->side_until)continue;
            int side=attempt%2?-plan->side:plan->side;
            Position center=obstacles[blocker];double nx=-gz*side,nz=gx*side;
            double gap=gaps[attempt/2];
            double back=fmin(gap,fmax(0,((double)center.x-start.x)*gx+((double)center.z-start.z)*gz));
            double forward=fmin(gap,fmax(0,((double)goal.x-center.x)*gx+((double)goal.z-center.z)*gz));
            Position entry={center.x+(float)(nx*gap-gx*back),desired.y,center.z+(float)(nz*gap-gz*back)};
            Position exit={center.x+(float)(nx*gap+gx*forward),desired.y,center.z+(float)(nz*gap+gz*forward)};
            if(!segment_clear_radius(start,entry,obstacles,count,body_distance())||!segment_clear_radius(entry,exit,obstacles,count,body_distance())){plan->reason=7;continue;}
            if(!clear(start,entry,context)||!clear(entry,exit,context)){plan->reason=8;continue;}
            plan->active=true;plan->side=side;plan->goal=goal;plan->gate=0;plan->stalled=0;plan->progress_at=plan->now;
            plan->gates[0]=entry;plan->gates[1]=exit;break;
        }
        if(!plan->active)return false;
    }
    while(plan->gate<2&&distance_xz(start,plan->gates[plan->gate])<.06)plan->gate++;
    if(plan->gate==2){plan->active=false;return false;}
    Position gate=plan->gates[plan->gate];double length=distance_xz(start,gate);
    double travel=fmin(step,length);
    Position next={start.x+(float)((gate.x-start.x)/length*travel),desired.y,start.z+(float)((gate.z-start.z)/length*travel)};
    // Wait if a new obstacle blocks the committed route, instead of jittering.
    *result=segment_clear_radius(start,next,obstacles,count,body_distance())&&clear(start,next,context)?next:start;
    plan->reason=0;return true;
}
static bool slide_hotkey(bool down,bool ctrl,bool shift,bool alt,bool win,bool focused,bool menu,bool *was_down) {
    bool edge=down&&!*was_down;*was_down=down;
    return edge&&ctrl&&!shift&&!alt&&!win&&focused&&!menu;
}




typedef struct {bool armed,passing;double began,last;} CivilianWait;
static inline bool civilian_delay_ready(CivilianWait *wait,double now,double delay,bool within_contact,bool blocked) {
    if(!within_contact||((wait->armed||wait->passing)&&(now<wait->last||now-wait->last>250)))*wait=(CivilianWait){0};
    if(!within_contact)return false;
    if(wait->passing){wait->last=now;return true;}
    if(blocked&&!wait->armed){wait->armed=true;wait->began=now;}
    if(blocked)wait->last=now;
    if(wait->armed&&now-wait->began>=delay){wait->passing=true;wait->last=now;return true;}
    return false;
}
