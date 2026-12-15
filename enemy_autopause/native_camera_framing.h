#pragma once
#include "contact_framing.h"
#include <stddef.h>

/* 114-B Camera::Update (RVA 1a1ba0) computes rendered view = base view *
 * beauty rotation. MoveToPoint_Add (1a1aa0) queues m_pos and clamps all
 * three coordinates to m_bounds. Work in that unrotated coordinate space.
 * Matrix::ToRotation supplies the exact game's rotation convention. */
typedef void (*StockRotation)(float *,const float *);
typedef void (*StockRotation115)(float *,float,float,float);
static inline void stock_rotation_115(StockRotation115 rotate,float *matrix,const float *angles) {
    rotate(matrix,angles[0],angles[1],angles[2]);
}
typedef struct {
    FrameCamera base;
    FramePoint lo,hi,beauty_angles;
    float min_height,pitch_at_max_zoom;
    bool beauty;
    StockRotation rotation;
    double near_clearance;
} StockFrame;
static inline FramePoint stock_transform(const float m[16],FramePoint p){
    return (FramePoint){m[0]*p.x+m[1]*p.y+m[2]*p.z,
        m[4]*p.x+m[5]*p.y+m[6]*p.z,m[8]*p.x+m[9]*p.y+m[10]*p.z};
}
static inline FramePoint stock_inverse(const float m[16],FramePoint p){
    return (FramePoint){m[0]*p.x+m[4]*p.y+m[8]*p.z,
        m[1]*p.x+m[5]*p.y+m[9]*p.z,m[2]*p.x+m[6]*p.y+m[10]*p.z};
}
static inline bool stock_rotation_at(const StockFrame *s,double height,float m[16]){
    if(!isfinite(height))return false;
    if(!s->beauty){
        for(int i=0;i<16;++i)m[i]=(i%5==0)?1.0f:0.0f;
    }else{
        /* Native clamps the height blend to [0,1] with upper height 40. */
        if(!s->rotation||!isfinite(s->min_height)||fabsf(40.0f-s->min_height)<.001f||
           !isfinite(s->pitch_at_max_zoom)||!frame_finite(s->beauty_angles))return false;
        float t=fmaxf(0,fminf(1,((float)height-s->min_height)/(40.0f-s->min_height)));
        float angles[]={s->pitch_at_max_zoom+(0.0f-s->pitch_at_max_zoom)*t+(float)s->beauty_angles.x,
            (float)s->beauty_angles.y,(float)s->beauty_angles.z};
        s->rotation(m,angles);
    }
    FramePoint axes[]={{m[0],m[1],m[2]},{m[4],m[5],m[6]},{m[8],m[9],m[10]}};
    for(int i=0;i<3;++i){
        if(!frame_finite(axes[i])||fabs(frame_dot(axes[i],axes[i])-1)>.001)return false;
        for(int j=0;j<i;++j)if(fabs(frame_dot(axes[i],axes[j]))>.001)return false;
    }
    return true;
}
static inline bool stock_frame_prepare(StockFrame *s,const FrameCamera *rendered,FramePoint pos){
    if(!frame_valid(rendered)||!frame_finite(pos)||!frame_finite(s->lo)||!frame_finite(s->hi)||
       s->lo.x>s->hi.x||s->lo.y>s->hi.y||s->lo.z>s->hi.z||pos.y<=0||
       pos.y<s->lo.y-.05||pos.y>s->hi.y+.05)return false;
    float rotation[16];
    if(!stock_rotation_at(s,pos.y,rotation))return false;
    FramePoint recovered=stock_transform(rotation,rendered->eye);
    /* Do not take over a transient or unrecognized camera pose. */
    if(fabs(recovered.x-pos.x)>.05||fabs(recovered.y-pos.y)>.05||fabs(recovered.z-pos.z)>.05)return false;
    s->base=*rendered;s->base.eye=pos;s->base.max_extra=0;
    s->base.right=stock_transform(rotation,rendered->right);
    s->base.up=stock_transform(rotation,rendered->up);
    s->base.back=stock_transform(rotation,rendered->back);
    /* GameClient::UpdateCamera (188484..1884dc): near=max(3, actualY -
     * max(10,map ceiling) - .05). Infer clearance from the current view;
     * if already on the near floor, the minimum clearance is conservative. */
    s->near_clearance=fmax(10.05,rendered->eye.y-rendered->near_depth);
    return frame_valid(&s->base);
}
static inline bool stock_preferred_pan(const FrameCamera *c,FramePoint focus,double *x,double *z){
    double h=(focus.y-c->eye.y)/c->back.y;
    *x=focus.x-c->eye.x-h*c->back.x;
    *z=focus.z-c->eye.z-h*c->back.z;
    return isfinite(*x)&&isfinite(*z);
}
static inline bool stock_nearest(FramePlane *planes,int n,double px,double pz,double *x,double *z){
    /* Shift origin to the preferred pan and reuse the half-plane solver. */
    for(int i=0;i<n;++i)planes[i].c-=planes[i].a*px+planes[i].b*pz;
    double a=0,b=0,best=HUGE_VAL;
    if(frame_contains(planes,n,0,0)){*x=px;*z=pz;return true;}
    for(int i=0;i<n;++i){
        double norm=planes[i].a*planes[i].a+planes[i].b*planes[i].b;
        if(norm>1e-20)frame_candidate(planes,n,planes[i].a*planes[i].c/norm,planes[i].b*planes[i].c/norm,&best,&a,&b);
        for(int j=0;j<i;++j){
            double det=planes[i].a*planes[j].b-planes[j].a*planes[i].b;
            if(fabs(det)>1e-12)frame_candidate(planes,n,(planes[i].c*planes[j].b-planes[j].c*planes[i].b)/det,
                (planes[i].a*planes[j].c-planes[j].a*planes[i].c)/det,&best,&a,&b);
        }
    }
    if(!isfinite(best))return false;
    *x=px+a;*z=pz+b;return isfinite(*x)&&isfinite(*z);
}
static inline bool stock_fit_height(const StockFrame *s,const FramePoint *world,int count,double height,
        const FramePoint *preferred,FramePoint *target){
    if(count<1||count>4)return false;
    float rotation[16];if(!stock_rotation_at(s,height,rotation))return false;
    FrameCamera c=s->base;c.eye.y=height;
    double tx=(1-2*c.margin)/c.sx,ty=(1-2*c.margin)/c.sy;
    double actual_y=stock_inverse(rotation,c.eye).y;
    FramePlane planes[28];int n=0;
    for(int i=0;i<count;++i){
        FramePoint p=stock_transform(rotation,world[i]);
        FramePoint delta={p.x-c.eye.x,p.y-c.eye.y,p.z-c.eye.z};
        double r=frame_dot(c.right,delta),u=frame_dot(c.up,delta),depth=-frame_dot(c.back,delta);
        if(!isfinite(r)||!isfinite(u)||!isfinite(depth))return false;
        for(int sign=-1;sign<=1;sign+=2){
            planes[n++]=(FramePlane){-sign*c.right.x-tx*c.back.x,-sign*c.right.z-tx*c.back.z,tx*depth-sign*r};
            planes[n++]=(FramePlane){-sign*c.up.x-ty*c.back.x,-sign*c.up.z-ty*c.back.z,ty*depth-sign*u};
        }
        planes[n++]=(FramePlane){-c.back.x,-c.back.z,depth-3};
        planes[n++]=(FramePlane){rotation[1]-c.back.x,rotation[9]-c.back.z,depth-actual_y+s->near_clearance};
    }
    /* The native queue clamps X/Z. Include these limits before solving. */
    planes[n++]=(FramePlane){1,0,s->hi.x-c.eye.x};
    planes[n++]=(FramePlane){-1,0,c.eye.x-s->lo.x};
    planes[n++]=(FramePlane){0,1,s->hi.z-c.eye.z};
    planes[n++]=(FramePlane){0,-1,c.eye.z-s->lo.z};
    double px=0,pz=0,x,z;
    if(preferred&&!stock_preferred_pan(&c,stock_transform(rotation,*preferred),&px,&pz))return false;
    if(!stock_nearest(planes,n,px,pz,&x,&z))return false;
    *target=(FramePoint){c.eye.x+x,height,c.eye.z+z};
    return frame_finite(*target);
}
static inline bool stock_frame_contact(const StockFrame *s,FramePoint enemy,FramePoint spotter,bool allow_zoom,
        int mode,FramePoint *target,bool *both){
    if(mode<FRAME_MINIMUM||mode>FRAME_ENEMY_FOCUSED||!frame_finite(enemy)||!frame_finite(spotter))return false;
    FramePoint points[]={enemy,frame_raise(enemy,FRAME_BODY_HEIGHT),spotter,frame_raise(spotter,FRAME_BODY_HEIGHT)};
    double height=s->base.eye.y,high=s->hi.y;
    *both=stock_fit_height(s,points,4,height,NULL,target);
    if(!*both&&allow_zoom&&high>height){
        if(stock_fit_height(s,points,4,high,NULL,target)){
            double low=height;
            /* Stock beauty tilt changes with height, so evaluate the actual
             * rotation at each candidate, rather than a fixed rendered axis. */
            for(int i=0;i<36;++i){
                double mid=(low+high)*.5;
                if(stock_fit_height(s,points,4,mid,NULL,target))high=mid;else low=mid;
            }
            height=fmin(s->hi.y,high+.0001);
            *both=stock_fit_height(s,points,4,height,NULL,target);
        }else height=high;
    }
    if(*both){
        if(mode!=FRAME_MINIMUM){
            double w=mode==FRAME_BALANCED?.5:mode==FRAME_ENEMY_BIASED?.7:1.0;
            FramePoint focus={spotter.x+(enemy.x-spotter.x)*w,
                spotter.y+(enemy.y-spotter.y)*w+FRAME_TORSO_HEIGHT,spotter.z+(enemy.z-spotter.z)*w};
            FramePoint preferred;
            if(stock_fit_height(s,points,4,height,&focus,&preferred))*target=preferred;
        }
        return true;
    }
    FramePoint torso=frame_raise(enemy,FRAME_TORSO_HEIGHT);
    return stock_fit_height(s,points,2,height,NULL,target)||stock_fit_height(s,&torso,1,height,NULL,target);
}
static inline bool stock_frame_enemy_only(const StockFrame *s,FramePoint enemy,FramePoint *target){
    /* Original intent: center enemy without changing native zoom. */
    float rotation[16];double dx,dz;
    if(!frame_finite(enemy)||!stock_rotation_at(s,s->base.eye.y,rotation)||
       !stock_preferred_pan(&s->base,stock_transform(rotation,enemy),&dx,&dz))return false;
    *target=(FramePoint){fmax(s->lo.x,fmin(s->hi.x,s->base.eye.x+dx)),s->base.eye.y,
        fmax(s->lo.z,fmin(s->hi.z,s->base.eye.z+dz))};
    return frame_finite(*target);
}
