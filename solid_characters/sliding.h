#pragma once
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
static float character_radius=.25f;
static inline float valid_radius(float value) {return !isfinite(value)?.25f:fmaxf(.05f,fminf(.45f,value));}
static inline double body_distance(void) {return 2.0*valid_radius(character_radius);}
typedef struct {float x,y,z;} Position;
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
static inline bool slide_hotkey(bool down,bool ctrl,bool shift,bool alt,bool win,bool focused,bool menu,bool *was_down) {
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
