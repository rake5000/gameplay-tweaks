#include <math.h>
#include <stdbool.h>
#include <assert.h>
#include <stdio.h>
typedef struct {float x,y,z;} ContactPoint;
#include "wait_placement.h"
static bool near(double a,double b){return fabs(a-b)<0.00001;}
int main(void){
 ContactPoint p[]={{0,0,0},{1,0,0},{2,0,0}},cur={1.8f,0,0};
 double d=0;
 // Auto wait reaches exact endpoint: native final planned pie at index 2
 // must precede the new wait at terminal cursor 3.
 WaitPlacement w=wait_placement(cur,p,3,2);
 assert(w.segment==3&&near(w.point.x,2));
 assert(wait_route_distance(cur,p,3,2,w,&d)&&near(d,.2));
 WaitPlacement legacy={{2,0,0},1};
 assert(wait_markers_near(cur,p,3,2,w,legacy));
 // Exact distance, clamped distance and stationary endpoint.
 w=wait_placement_distance((ContactPoint){1,0,0},p,3,2,1);
 assert(w.segment==3&&near(w.point.x,2));
 w=wait_placement_distance(p[2],p,3,3,.3f);
 assert(w.segment==3&&wait_route_distance(p[2],p,3,3,w,&d)&&near(d,0));
 // Earlier waits retain original segment semantics and travel distance.
 w=wait_placement_distance((ContactPoint){.5f,0,0},p,3,1,.3f);
 assert(w.segment==0&&near(w.point.x,.8));
 assert(wait_route_distance((ContactPoint){.5f,0,0},p,3,1,w,&d)&&near(d,.3));
 w=wait_placement_distance((ContactPoint){.5f,0,0},p,3,1,.5f);
 assert(w.segment==0&&near(w.point.x,1));
 // An endpoint marker on a looping route denotes the last occurrence.
 ContactPoint loop[]={{0,0,0},{1,0,0},{0,0,0}};
 w=wait_placement_distance(loop[0],loop,3,1,3);
 assert(w.segment==3&&wait_route_distance(loop[0],loop,3,1,w,&d)&&near(d,2));
 w.point.x=.5f;assert(!wait_route_distance(loop[0],loop,3,1,w,&d));
 // Coordination: terminal hold is distinct from an earlier wait, but
 // two clamped holds at the same endpoint must not create an extra hold.
 WaitPlacement early=wait_placement_distance(p[0],p,3,1,.3f);
 WaitPlacement end=wait_placement_distance(p[0],p,3,1,3);
 double a,z;
 assert(wait_route_distance(p[0],p,3,1,early,&a)&&wait_route_distance(p[0],p,3,1,end,&z)&&z>a);
 assert(wait_markers_near(p[0],p,3,1,end,wait_placement_distance(p[0],p,3,1,4)));
 puts("PASS: terminal cursor ordering, route distance, duplicate holds and ordinary segments");
 return 0;
}
