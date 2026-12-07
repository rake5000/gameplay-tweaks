#pragma once
#include <math.h>
#include <stdbool.h>

/* A one-shot perspective fit, independent of the camera controller. World
 * pan is constrained to X/Z; zoom moves the eye along its backward axis.
 * Projection coefficients are the native matrix's absolute diagonal scales.
 */
typedef struct { double x,y,z; } FramePoint;
typedef struct {
    FramePoint eye,right,up,back;
    double sx,sy,near_depth,margin,max_extra;
} FrameCamera;
typedef struct { double dx,dz,extra; bool both; } FrameResult;
typedef struct { double a,b,c; } FramePlane;
static inline double frame_dot(FramePoint a,FramePoint b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline bool frame_finite(FramePoint a){return isfinite(a.x)&&isfinite(a.y)&&isfinite(a.z);}
static inline bool frame_contains(const FramePlane *p,int n,double x,double z){
    if(!isfinite(x)||!isfinite(z))return false;
    for(int i=0;i<n;++i)if(p[i].a*x+p[i].b*z>p[i].c+1e-9*(1+fabs(p[i].c)))return false;
    return true;
}
static inline void frame_candidate(const FramePlane *p,int n,double x,double z,double *best,double *u,double *v){
    double d=x*x+z*z;
    if(d<*best&&frame_contains(p,n,x,z)){*best=d;*u=x;*v=z;}
}
static inline bool frame_solve(const FrameCamera *c,const FramePoint *points,int count,double extra,double *u,double *v){
    const double tx=(1-2*c->margin)/c->sx,ty=(1-2*c->margin)/c->sy;
    if(count<1||count>4)return false;
    FramePlane p[20];int n=0;
    for(int i=0;i<count;++i){
        FramePoint delta={points[i].x-c->eye.x,points[i].y-c->eye.y,points[i].z-c->eye.z};
        double r=frame_dot(c->right,delta),up=frame_dot(c->up,delta),depth=extra-frame_dot(c->back,delta);
        if(!isfinite(depth)||!isfinite(up)||!isfinite(r))return false;
        for(int s=-1;s<=1;s+=2){
            p[n++]=(FramePlane){-s*c->right.x-tx*c->back.x,-s*c->right.z-tx*c->back.z,tx*depth-s*r};
            p[n++]=(FramePlane){-s*c->up.x-ty*c->back.x,-s*c->up.z-ty*c->back.z,ty*depth-s*up};
        }
        p[n++]=(FramePlane){-c->back.x,-c->back.z,depth-c->near_depth};
    }
    /* Closest feasible point: origin, an edge projection, or a vertex. */
    if(frame_contains(p,n,0,0)){*u=*v=0;return true;}
    double best=HUGE_VAL;
    for(int i=0;i<n;++i){
        double norm=p[i].a*p[i].a+p[i].b*p[i].b;
        if(norm>1e-20)frame_candidate(p,n,p[i].a*p[i].c/norm,p[i].b*p[i].c/norm,&best,u,v);
        for(int j=0;j<i;++j){
            double det=p[i].a*p[j].b-p[j].a*p[i].b;
            if(fabs(det)>1e-12)frame_candidate(p,n,(p[i].c*p[j].b-p[j].c*p[i].b)/det,
                (p[i].a*p[j].c-p[j].a*p[i].c)/det,&best,u,v);
        }
    }
    return isfinite(best);
}
static inline bool frame_valid(const FrameCamera *c){
    if(!c||!frame_finite(c->eye)||!frame_finite(c->right)||!frame_finite(c->up)||!frame_finite(c->back)||
       !isfinite(c->sx)||c->sx<=0||!isfinite(c->sy)||c->sy<=0||!isfinite(c->near_depth)||c->near_depth<=0||
       !isfinite(c->margin)||c->margin<0||c->margin>=.5||!isfinite(c->max_extra)||c->max_extra<0||
       c->back.y<.05)return false;
    FramePoint axes[]={c->right,c->up,c->back};
    for(int i=0;i<3;++i){
        if(fabs(frame_dot(axes[i],axes[i])-1)>.001)return false;
        for(int j=0;j<i;++j)if(fabs(frame_dot(axes[i],axes[j]))>.001)return false;
    }
    return true;
}
/* DK2's view matrix stores the right/up/back axes and their translations
 * in consecutive groups of four floats. Recover the actual rendered eye. */
static inline bool frame_from_view(const float view[16],const float projection[16],double near_depth,double max_extra,FrameCamera *out){
    if(!view||!projection||!out)return false;
    FrameCamera c={{0,0,0},{view[0],view[1],view[2]},{view[4],view[5],view[6]},
        {view[8],view[9],view[10]},fabs(projection[0]),fabs(projection[5]),near_depth,.1,max_extra};
    c.eye=(FramePoint){-c.right.x*view[3]-c.up.x*view[7]-c.back.x*view[11],
        -c.right.y*view[3]-c.up.y*view[7]-c.back.y*view[11],
        -c.right.z*view[3]-c.up.z*view[7]-c.back.z*view[11]};
    if(!frame_valid(&c))return false;
    *out=c;return true;
}
static inline bool frame_fit(const FrameCamera *c,const FramePoint *points,int count,
        int enemy_count,FramePoint enemy_fallback,bool allow_zoom,FrameResult *out){
    if(!out||!frame_valid(c)||count<1||count>4||enemy_count<1||enemy_count>count||!frame_finite(enemy_fallback))return false;
    for(int i=0;i<count;++i)if(!frame_finite(points[i]))return false;
    double extra=0,x=0,z=0;
    bool both=frame_solve(c,points,count,0,&x,&z);
    if(!both&&allow_zoom&&c->max_extra>0){
        double low=0,high=c->max_extra;
        if(frame_solve(c,points,count,high,&x,&z)){
            for(int i=0;i<48;++i){double mid=(low+high)*.5;
                if(frame_solve(c,points,count,mid,&x,&z))high=mid;else low=mid;}
            /* Headroom for rounding to native float positions. */
            extra=fmin(c->max_extra,high+1e-5*fmax(1.0,high));
            both=frame_solve(c,points,count,extra,&x,&z);
        }else extra=high;
    }
    if(!both&&!frame_solve(c,points,enemy_count,extra,&x,&z)&&
       !frame_solve(c,&enemy_fallback,1,extra,&x,&z))return false;
    *out=(FrameResult){x,z,extra,both};return true;
}
static inline bool frame_contact(const FrameCamera *c,FramePoint enemy,FramePoint spotter,bool allow_zoom,FrameResult *out){
    FramePoint points[]={enemy,spotter};
    return frame_fit(c,points,2,1,enemy,allow_zoom,out);
}

/* Stable numeric values shared by the settings and versioned TOC export. */
enum {
    FRAME_MINIMUM=0, FRAME_BALANCED=1, FRAME_ENEMY_BIASED=2,
    FRAME_ENEMY_FOCUSED=3, FRAME_ENEMY_ONLY=4, FRAME_MODE_COUNT=5
};
static inline int frame_setting_mode(int saved,bool legacy_keep){
    return saved>=0&&saved<FRAME_MODE_COUNT?saved:(legacy_keep?FRAME_MINIMUM:FRAME_ENEMY_ONLY);
}
/* Conservative standing height relative to the entity origin. This covers
 * vertical extent, not the full animated mesh or weapon. */
#define FRAME_BODY_HEIGHT 1.9
#define FRAME_TORSO_HEIGHT 1.0
static inline FramePoint frame_raise(FramePoint p,double height){p.y+=height;return p;}
/* All modes share the minimum-zoom solution for both vertical segments.
 * Center preferences use torso height; the four endpoints are constraints.
 * If both cannot fit, keep the full enemy segment if possible, otherwise
 * prioritize its torso. */
static inline bool frame_contact_mode(const FrameCamera *c,FramePoint enemy,FramePoint spotter,
        bool allow_zoom,int mode,FrameResult *out){
    FramePoint points[]={enemy,frame_raise(enemy,FRAME_BODY_HEIGHT),spotter,frame_raise(spotter,FRAME_BODY_HEIGHT)};
    if(mode<FRAME_MINIMUM||mode>FRAME_ENEMY_FOCUSED||
       !frame_fit(c,points,4,2,frame_raise(enemy,FRAME_TORSO_HEIGHT),allow_zoom,out))return false;
    if(mode==FRAME_MINIMUM||!out->both)return true;
    double weight=mode==FRAME_BALANCED?.5:mode==FRAME_ENEMY_BIASED?.7:1.0;
    FramePoint focus={spotter.x+(enemy.x-spotter.x)*weight,
        spotter.y+(enemy.y-spotter.y)*weight+FRAME_TORSO_HEIGHT,spotter.z+(enemy.z-spotter.z)*weight};
    double height=(focus.y-c->eye.y)/c->back.y;
    double dx=focus.x-c->eye.x-height*c->back.x;
    double dz=focus.z-c->eye.z-height*c->back.z;
    if(!isfinite(dx)||!isfinite(dz))return true;
    FrameCamera shifted=*c;
    shifted.eye.x+=dx;shifted.eye.z+=dz;
    double x,z;
    if(frame_solve(&shifted,points,4,out->extra,&x,&z)){
        out->dx=dx+x;out->dz=dz+z;
    }
    return true;
}
