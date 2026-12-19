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
