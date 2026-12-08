#pragma once
typedef struct {ContactPoint point;int segment;} WaitPlacement;
static WaitPlacement wait_placement_distance(ContactPoint current,const ContactPoint *points,int count,int next,float distance) {
    WaitPlacement result={current,next};
    if(next<0 || next>=count || !points)return result;
    float remaining=fmaxf(0,distance);
    for(int i=next;i<count;i++) {
        ContactPoint p=points[i];
        float dx=p.x-current.x,dz=p.z-current.z,length=sqrtf(dx*dx+dz*dz);
        if(!isfinite(length))return result;
        result.segment=i-1;
        if(length>remaining && length>0) {
            float t=remaining/length;
            result.point=(ContactPoint){current.x+dx*t,current.y+(p.y-current.y)*t,current.z+dz*t};
            return result;
        }
        result.point=p;remaining-=length;current=p;
        // At the terminal vertex the path cursor is count. A hold at the
        // end must sort after the pre-existing final-vertex actions, not
        // on the incoming segment. Native waits may become look actions
        // and advance to count when triggered; placing them before a
        // planned final pie can strand that pie behind the active action.
        if(i==count-1)result.segment=count;
        if(remaining<=0.000001f)return result;
    }
    return result;
}
static WaitPlacement wait_placement(ContactPoint current,const ContactPoint *points,int count,int next) {
    return wait_placement_distance(current,points,count,next,0.3f);
}
// A marker's segment identifies its occurrence on a route that can cross or
// double back. Never pick the geometrically nearest occurrence on another leg.
static bool wait_route_distance(ContactPoint current,const ContactPoint *points,int count,int next,
                                WaitPlacement marker,double *distance) {
    if(next<0)return false;
    if(next>=count || !points) {
        float dx=marker.point.x-current.x,dz=marker.point.z-current.z;
        if(!isfinite(dx) || !isfinite(dz) || marker.segment!=next || dx*dx+dz*dz>0.0001f)return false;
        *distance=0;return true;
    }
    // The terminal cursor sentinel is an exact endpoint, not another
    // segment. Keep its arc-length semantics for duplicate detection and
    // spotter/teammate coordination, including paths that double back.
    if(marker.segment==count) {
        double ex=(double)marker.point.x-points[count-1].x;
        double ez=(double)marker.point.z-points[count-1].z;
        if(!isfinite(ex)||!isfinite(ez)||ex*ex+ez*ez>0.00010001)return false;
        double along=0;
        for(int i=next;i<count;i++) {
            double len=hypot((double)points[i].x-current.x,(double)points[i].z-current.z);
            if(!isfinite(len))return false;
            along+=len;current=points[i];
        }
        *distance=along;return true;
    }
    if(marker.segment<next-1 || marker.segment>=count-1)return false;
    double along=0;
    for(int i=next;i<count;i++) {
        ContactPoint end=points[i];
        double dx=(double)end.x-current.x,dz=(double)end.z-current.z;
        double length2=dx*dx+dz*dz;
        if(!isfinite(length2))return false;
        if(i-1==marker.segment) {
            double mx=(double)marker.point.x-current.x,mz=(double)marker.point.z-current.z;
            double t=length2>1e-12?(mx*dx+mz*dz)/length2:0;
            if(!isfinite(t) || t< -1e-5 || t>1.00001)return false;
            t=fmax(0,fmin(1,t));
            double ex=mx-t*dx,ez=mz-t*dz;
            if(ex*ex+ez*ez>0.00010001)return false;
            *distance=along+t*sqrt(length2);return true;
        }
        along+=sqrt(length2);current=end;
    }
    return false;
}
// A redrawn path can renumber a surviving marker's segment. Recover its
// position only if the geometry identifies one occurrence on the remaining path.
static bool wait_project_existing(ContactPoint current,const ContactPoint *points,int count,int next,
                                  ContactPoint marker,double *distance) {
    if(next<0 || !isfinite(marker.x) || !isfinite(marker.z))return false;
    const double tolerance=0.0100005;
    if(next>=count || !points) {
        if(hypot((double)marker.x-current.x,(double)marker.z-current.z)>tolerance ||
           !isfinite(current.x) || !isfinite(current.z))return false;
        *distance=0;
        return true;
    }
    double along=0,first=0,last=0,best=0,best_error=INFINITY;
    for(int i=next;i<count;i++) {
        ContactPoint end=points[i];
        double dx=(double)end.x-current.x,dz=(double)end.z-current.z;
        double length=hypot(dx,dz);
        if(!isfinite(length))return false;
        double mx=(double)marker.x-current.x,mz=(double)marker.z-current.z;
        double projection=length>0?(mx*dx+mz*dz)/length:0;
        double offset=fmax(0,fmin(length,projection));
        double t=length>0?offset/length:0;
        double error=hypot(mx-t*dx,mz-t*dz);
        if(error<=tolerance && (i!=next || projection>=-0.00001)) {
            double at=along+offset;
            if(!isfinite(best_error))first=at;
            last=at;
            if(last-first>2*tolerance)return false;
            if(error<best_error){best=at;best_error=error;}
        }
        along+=length;
        current=end;
    }
    if(!isfinite(best_error))return false;
    *distance=best;
    return true;
}
static bool wait_existing_distance(ContactPoint current,const ContactPoint *points,int count,int next,
                                   WaitPlacement existing,double *distance) {
    return wait_route_distance(current,points,count,next,existing,distance) ||
           wait_project_existing(current,points,count,next,existing.point,distance);
}
static bool wait_markers_near(ContactPoint current,const ContactPoint *points,int count,int next,
                              WaitPlacement proposed,WaitPlacement existing) {
    double a,b;
    return wait_route_distance(current,points,count,next,proposed,&a) &&
           wait_existing_distance(current,points,count,next,existing,&b) &&
           fabs(a-b)<=0.30001;
}
