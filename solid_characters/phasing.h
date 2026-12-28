#pragma once
#include "sliding.h"
#include <stdint.h>

/* Radii are per character; pair tests use centre-to-centre distances. */
typedef enum { PHASE_NORMAL, PHASE_SLOW, PHASE_BLOCKED } PhaseResult;
typedef struct { bool active; double x,z; } PhaseAim;
static inline float phase_radius(float v) {
    return roundf(valid_radius(v)*20.0f)/20.0f;
}
static inline float phase_core(float v,float outer) {
    return fminf(phase_radius(outer),fmaxf(0,roundf((isfinite(v)?v:.10f)*20.0f)/20.0f));
}
static inline float phase_speed_percent(float v) {
    return fmaxf(25,fminf(75,roundf((isfinite(v)?v:50)*.2f)*5));
}
static inline bool phase_retreat(Position a,Position b,PhaseAim aim) {
    double x=(double)b.x-a.x,z=(double)b.z-a.z;
    double m=hypot(x,z),n=hypot(aim.x,aim.z);
    return aim.active&&isfinite(m)&&isfinite(n)&&m>1e-8&&n>1e-8&&
           (x*aim.x+z*aim.z)<-.25*m*n;
}
static inline bool phase_contact(Position a,Position b,Position other,double radius) {
    if(!(radius>0)||!isfinite(a.y)||!isfinite(b.y)||!isfinite(other.y)||
       (fabs((double)a.y-other.y)>.8&&fabs((double)b.y-other.y)>.8))return false;
    double x=(double)a.x-other.x,z=(double)a.z-other.z;
    double dx=(double)b.x-a.x,dz=(double)b.z-a.z;
    if(!isfinite(x)||!isfinite(z)||!isfinite(dx)||!isfinite(dz))return false;
    double dd=dx*dx+dz*dz;
    double t=dd>1e-16?fmax(0,fmin(1,-(x*dx+z*dz)/dd)):0;
    x+=dx*t;z+=dz*t;
    return x*x+z*z<radius*radius;
}
static inline bool phase_separating(Position a,Position b,Position other) {
    double dx=(double)b.x-a.x,dz=(double)b.z-a.z;
    double rx=(double)a.x-other.x,rz=(double)a.z-other.z;
    return isfinite(dx)&&isfinite(dz)&&isfinite(rx)&&isfinite(rz)&&dx*rx+dz*rz>=0;
}
/* Test against the peer's current position so recovery never depends on
   the peer's predicted step actually happening. */
static inline bool phase_friendly_separating(Position a,Position b,Position other,
                                             bool friendly,bool allow_escape,double outer) {
    return friendly&&allow_escape&&phase_contact(a,a,other,outer)&&
           distance_xz(a,b)>=1e-8&&phase_separating(a,b,other);
}

static inline bool phase_engagement_blocks(bool protect,PhaseAim own,PhaseAim their,
                                           Position a,Position b) {
    PhaseAim aim=own.active?own:their;
    return protect&&aim.active&&!phase_retreat(a,b,aim);
}
static inline double phase_hard_distance(bool friendly,bool protect,PhaseAim own,PhaseAim other,
                                         Position a,Position b,double outer,double core) {
    if(!friendly)return 0;
    return phase_engagement_blocks(protect,own,other,a,b)?outer:core;
}
static inline bool phase_core_pass(Position a,Position b,Position other,
        bool friendly,bool protect,PhaseAim own,PhaseAim their,
        double core,bool moving_troopers) {
    if(!moving_troopers||!friendly||!phase_contact(a,b,other,core))return false;
    // The separate engagement guard still applies, even if core equals outer.
    return !phase_engagement_blocks(protect,own,their,a,b);
}
/* Evaluate the requesting actor only. A rear-priority exception never
   authorizes deeper hard-core penetration. Separating leaders keep normal
   speed; other soft contact uses the shared non-stacking multiplier. */
static inline PhaseResult phase_evaluate(Position a,Position b,Position other,
        bool friendly,bool protect,PhaseAim own,PhaseAim their,int priority,bool allow_escape,
        double outer,double core) {
    if(distance_xz(a,b)<1e-8||!phase_contact(a,b,other,outer))return PHASE_NORMAL;
    double hard=phase_hard_distance(friendly,protect,own,their,a,b,outer,core);
    bool apart=phase_separating(a,b,other);
    bool leader=friendly&&priority>0&&apart;
    if(phase_contact(a,b,other,hard)&&!(apart&&(allow_escape||leader)))return PHASE_BLOCKED;
    return hard>=outer||leader?PHASE_NORMAL:PHASE_SLOW;
}
/* Relative soft contact uses both predicted displacements. The hard core,
   engagement and escape checks still use the original stationary-peer sweep. */
static inline double phase_relative_fraction(Position a,Position b,Position other,
                                             Position peer_end,double outer) {
    double ax=(double)b.x-a.x,az=(double)b.z-a.z;
    double bx=(double)peer_end.x-other.x,bz=(double)peer_end.z-other.z;
    double x=(double)a.x-other.x,z=(double)a.z-other.z;
    double dx=ax-bx,dz=az-bz,aa=ax*ax+az*az;
    if(!(outer>0)||!isfinite(aa)||aa<1e-16||
       !isfinite(x)||!isfinite(z)||!isfinite(dx)||!isfinite(dz)||
       !isfinite(a.y)||!isfinite(b.y)||!isfinite(other.y)||!isfinite(peer_end.y)||
       (fabs((double)a.y-other.y)>.8&&fabs((double)b.y-peer_end.y)>.8))return 0;
    double rr=outer*outer,dot=x*dx+z*dz,dd=dx*dx+dz*dz;
    // Already overlapping and not approaching: no resistance to separation.
    if(x*x+z*z<rr&&dot>=0)return 0;
    double t=dd>1e-16?fmax(0,fmin(1,-dot/dd)):0;
    double sx=x+dx*t,sz=z+dz*t;
    if(sx*sx+sz*sz>=rr)return 0;
    return fmax(0,fmin(1,(dx*ax+dz*az)/aa));
}
static inline bool phase_priority_pass(Position a,Position b,bool friendly,
        bool protect,PhaseAim own,PhaseAim their,int priority) {
    return friendly&&priority!=0&&!phase_engagement_blocks(protect,own,their,a,b);
}

static inline double phase_step_scale(Position a,Position b,Position other,
        bool friendly,bool protect,PhaseAim own,PhaseAim their,int priority,bool allow_escape,
        double outer,double core,double configured,bool peer_valid,double relative_fraction,
        bool moving_troopers) {
    if(phase_priority_pass(a,b,friendly,protect,own,their,priority)) {
        if(priority>0)return 1;
        // The follower keeps moving but gives the leader room to pull ahead.
        // Shared velocity does not cancel the squeeze while they overlap.
        if(phase_contact(a,b,other,core))return configured*.5;
        if(phase_contact(a,b,other,outer)||relative_fraction>0)return configured;
        return 1;
    }
    if(phase_friendly_separating(a,b,other,friendly,allow_escape,outer))return 1;
    if(phase_core_pass(a,b,other,friendly,protect,own,their,core,moving_troopers))
        return configured*.5;
    PhaseResult old=phase_evaluate(a,b,other,friendly,protect,own,their,priority,allow_escape,outer,core);
    if(old==PHASE_BLOCKED)return 0;
    if(!peer_valid)return old==PHASE_SLOW?configured:1;
    if(phase_hard_distance(friendly,protect,own,their,a,b,outer,core)>=outer||
       (friendly&&priority>0&&phase_separating(a,b,other)))return 1;
    return 1-(1-configured)*relative_fraction;
}
/* Native AdvanceAlongPath on 114-B consumes XZ distance, updates Y from
   the current waypoint, and stops at a waypoint with a nonzero wait.
   Predict on copies; never mutate the native path or advance its index. */
static inline bool phase_predict(Position start,const Position *points,
        const unsigned char *params,int count,int index,int wait,int dt,
        float budget,Position *end) {
    *end=start;
    if(!points||!params||index<0||index>=count||count>12000||
       !isfinite(budget)||budget<=0||dt<0)return false;
    if(wait>dt)return true;
    double remaining=budget;
    for(int i=index;i<count;i++) {
        Position p=points[i];
        if(!isfinite(p.x)||!isfinite(p.y)||!isfinite(p.z))return false;
        double dx=(double)p.x-end->x,dz=(double)p.z-end->z,len=hypot(dx,dz);
        if(!isfinite(len))return false;
        end->y=p.y;
        if(len>=remaining&&len>1e-8) {
            double t=remaining/len;
            end->x+=(float)(dx*t);end->z+=(float)(dz*t);
            return true;
        }
        end->x=p.x;end->z=p.z;remaining=fmax(0,remaining-len);
        uint16_t pause;memcpy(&pause,params+12*(size_t)i,sizeof pause);
        if(pause||remaining<=1e-8)return true;
    }
    return true;
}
