#pragma once
#include "phasing.h"

enum { TRAFFIC_SAMPLES=9, TRAFFIC_STALL_MS=750 };
static const double traffic_sample_spacing=.18;

typedef struct {
    Position point[TRAFFIC_SAMPLES];
    unsigned count;
    float speed;
} TrafficRoute;

typedef struct {
    Position merge, progress;
    int role, last_seen, last_progress;
    int arrival[2];
    bool has_merge, arrived[2], entered, stalled;
} TrafficHold;

static Position traffic_direction(const TrafficRoute *route,unsigned i) {
    Position from=route->point[i?i-1:0];
    Position to=route->point[i?i:1];
    return (Position){to.x-from.x,0,to.z-from.z};
}

static double traffic_remaining(const TrafficRoute *route,Position merge) {
    double travelled=0,remaining=0,closest=INFINITY;
    for(unsigned i=1;i<route->count;i++) {
        Position a=route->point[i-1],b=route->point[i];
        double dx=(double)b.x-a.x,dz=(double)b.z-a.z;
        double length=hypot(dx,dz);
        if(length<1e-5)continue;
        double x=(double)merge.x-a.x,z=(double)merge.z-a.z;
        double t=fmax(0,fmin(1,(x*dx+z*dz)/(length*length)));
        double gap=hypot(x-t*dx,z-t*dz);
        if(gap<closest) {
            closest=gap;
            remaining=travelled+t*length;
        }
        travelled+=length;
    }
    return remaining;
}

/* Find the first place the upcoming paths share while travelling in compatible
   directions. Use incoming directions at the merge so exit turns do not vote. */
static bool traffic_find_merge(const TrafficRoute routes[2],double outer,
                               Position *merge,double remaining[2]) {
    const TrafficRoute *a=&routes[0],*b=&routes[1];
    double best=INFINITY,reach=fmin(outer*.65,.22);
    bool found=false;
    for(unsigned i=0;i<a->count;i++) {
        Position pa=a->point[i],da=traffic_direction(a,i);
        for(unsigned j=0;j<b->count;j++) {
            Position pb=b->point[j],db=traffic_direction(b,j);
            if(fabs(pa.y-pb.y)>.8)continue;
            double gap=distance_xz(pa,pb);
            if(gap>reach||da.x*db.x+da.z*db.z<0)continue;
            double cost=fmax(i,j)*traffic_sample_spacing+gap;
            if(cost>=best)continue;
            best=cost;found=true;
            *merge=(Position){(pa.x+pb.x)*.5f,(pa.y+pb.y)*.5f,(pa.z+pb.z)*.5f};
        }
    }
    if(found) {
        remaining[0]=traffic_remaining(a,*merge);
        remaining[1]=traffic_remaining(b,*merge);
    }
    return found;
}

static int traffic_choose_leader(const TrafficRoute routes[2],const double remaining[2],
                                 const TrafficHold *hold) {
    double ahead=remaining[1]-remaining[0];
    if(fabs(ahead)>.03)return ahead>0?1:-1;
    double faster=(double)routes[0].speed-routes[1].speed;
    if(fabs(faster)>.0001*fmax(routes[0].speed,routes[1].speed))return faster>0?1:-1;
    if(hold->arrived[0]&&hold->arrived[1]&&hold->arrival[0]!=hold->arrival[1])
        return hold->arrival[0]<hold->arrival[1]?1:-1;
    return hold->arrived[1]&&!hold->arrived[0]?-1:1;
}

static bool traffic_near_route(const TrafficRoute *route,Position merge,double radius) {
    for(unsigned i=1;i<route->count;i++) {
        if(phase_contact(route->point[i-1],route->point[i],merge,radius))return true;
    }
    return false;
}

static int traffic_priority(TrafficHold *hold,const TrafficRoute routes[2],double outer,int now) {
    if(routes[0].count<2||routes[1].count<2||
       fabs(routes[0].point[0].y-routes[1].point[0].y)>.8) {
        *hold=(TrafficHold){0};
        return 0;
    }
    if(now<hold->last_seen||now-hold->last_seen>TRAFFIC_STALL_MS)
        *hold=(TrafficHold){0};
    hold->last_seen=now;
    if(hold->role) {
        const TrafficRoute *leader=&routes[hold->role>0?0:1];
        Position position=leader->point[0];
        double to_merge=distance_xz(position,hold->merge);
        double moved=distance_xz(position,hold->progress);
        bool overlap=phase_contact(routes[0].point[0],routes[0].point[0],routes[1].point[0],outer);
        if(to_merge<outer*.65)hold->entered=true;
        bool cleared=hold->entered&&to_merge>=outer&&!overlap;
        bool rerouted=!hold->entered&&!traffic_near_route(leader,hold->merge,outer*.65);
        if(cleared||rerouted||(hold->stalled&&moved>=.12)) {
            *hold=(TrafficHold){.last_seen=now};
        } else {
            if(hold->stalled)return 0;
            if(moved>=.025) {
                hold->progress=position;
                hold->last_progress=now;
            }
            if(now-hold->last_progress<TRAFFIC_STALL_MS)return hold->role;
            hold->stalled=true;
            return 0;
        }
    }

    Position merge;
    double remaining[2];
    if(!traffic_find_merge(routes,outer,&merge,remaining)) {
        *hold=(TrafficHold){.last_seen=now};
        return 0;
    }
    if(!hold->has_merge||distance_xz(merge,hold->merge)>.3)
        *hold=(TrafficHold){.last_seen=now,.merge=merge,.has_merge=true};
    double approach=outer+.22;
    for(unsigned i=0;i<2;i++) {
        if(!hold->arrived[i]&&remaining[i]<=approach) {
            hold->arrived[i]=true;
            hold->arrival[i]=now;
        }
    }
    if(remaining[0]>approach||remaining[1]>approach)return 0;
    hold->merge=merge;
    hold->role=traffic_choose_leader(routes,remaining,hold);
    unsigned leader=hold->role>0?0:1;
    hold->progress=routes[leader].point[0];
    hold->last_progress=now;
    hold->entered=distance_xz(hold->progress,merge)<outer*.65;
    return hold->role;
}

static bool traffic_yields(int role,Position start,Position end,Position leader,
                           Position merge,double outer) {
    if(role>=0||distance_xz(start,end)<1e-8)return false;
    bool overlap=phase_contact(start,start,leader,outer);
    if(overlap&&phase_separating(start,end,leader))return false;
    return phase_contact(start,end,leader,outer)||
           (!phase_separating(start,end,merge)&&phase_contact(start,end,merge,outer*.65));
}
