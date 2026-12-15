#pragma once
#include "native_camera_framing.h"
#include <assert.h>
#include <stdio.h>

/* A pure rotation test double, with the X-tilt convention of the native
 * stock camera. Production calls the verified Matrix::ToRotation binding. */
static void stock_test_rotation(float m[16],const float *angles){
    double a=angles[0]*.017453292519943295;
    for(int i=0;i<16;++i)m[i]=0;
    m[0]=m[15]=1;m[5]=m[10]=(float)cos(a);m[6]=(float)sin(a);m[9]=-m[6];
}
static FrameCamera stock_test_rendered(const StockFrame *s,FramePoint pos){
    float r[16];assert(stock_rotation_at(s,pos.y,r));
    FrameCamera c=s->base;
    c.eye=stock_inverse(r,pos);c.right=stock_inverse(r,c.right);
    c.up=stock_inverse(r,c.up);c.back=stock_inverse(r,c.back);
    c.near_depth=fmax(3,c.eye.y-10.05);return c;
}
static bool stock_test_visible(const StockFrame *s,FramePoint pos,FramePoint p){
    FrameCamera c=stock_test_rendered(s,pos);
    FramePoint d={p.x-c.eye.x,p.y-c.eye.y,p.z-c.eye.z};
    double depth=-frame_dot(c.back,d),margin=1-2*c.margin;
    return depth>=c.near_depth-1e-4&&fabs(frame_dot(c.right,d)*c.sx)<=depth*margin+1e-4&&
        fabs(frame_dot(c.up,d)*c.sy)<=depth*margin+1e-4;
}
static bool stock_test_body(const StockFrame *s,FramePoint pos,FramePoint p){
    return stock_test_visible(s,pos,p)&&stock_test_visible(s,pos,frame_raise(p,FRAME_BODY_HEIGHT));
}
static StockFrame stock_test_model(FramePoint pos,bool beauty,double yaw){
    StockFrame s={0};
    double a=yaw*.017453292519943295;
    s.base=(FrameCamera){pos,{cos(a),0,-sin(a)},{-sin(a),0,-cos(a)},{0,1,0},3.19157,5.67128,3,.1,0};
    s.lo=(FramePoint){-100,5,-100};s.hi=(FramePoint){100,160,100};
    s.min_height=5;s.pitch_at_max_zoom=22.72f;s.beauty=beauty;s.rotation=stock_test_rotation;
    FrameCamera rendered=stock_test_rendered(&s,pos);
    assert(stock_frame_prepare(&s,&rendered,pos));return s;
}
static void stock_test_rotation_115(float *m,float x,float y,float z) {
    assert(x==12.0f&&y==-34.0f&&z==56.0f);
    m[0]=x;m[1]=y;m[2]=z;
}
static void test_native_camera_framing(void){
    float matrix[16]={0},angles[]={12.0f,-34.0f,56.0f};
    stock_rotation_115(stock_test_rotation_115,matrix,angles);
    assert(matrix[0]==angles[0]&&matrix[1]==angles[1]&&matrix[2]==angles[2]);
    /* Geometry of the logged long-distance contact #3. */
    FramePoint pos={-8.7553,24.7270,-6.0134},e={15,0,-7},p={-6.2942,0,-6.0932},target;
    StockFrame s=stock_test_model(pos,true,0);s.hi.y=65.78687;
    bool both;
    assert(stock_frame_contact(&s,e,p,true,FRAME_ENEMY_FOCUSED,&target,&both)&&both);
    assert(target.y>pos.y&&target.y<=s.hi.y&&stock_test_body(&s,target,e)&&stock_test_body(&s,target,p));
    double zoom=target.y;
    for(int mode=FRAME_MINIMUM;mode<=FRAME_ENEMY_FOCUSED;++mode){
        assert(stock_frame_contact(&s,e,p,true,mode,&target,&both)&&both);
        assert(fabs(target.y-zoom)<1e-6&&stock_test_body(&s,target,e)&&stock_test_body(&s,target,p));
        assert(stock_frame_contact(&s,e,p,false,mode,&target,&both)&&!both&&target.y==pos.y&&stock_test_body(&s,target,e));
    }
    assert(stock_frame_enemy_only(&s,e,&target)&&target.y==pos.y);
    FrameCamera rendered=stock_test_rendered(&s,target);
    FramePoint delta={e.x-rendered.eye.x,e.y-rendered.eye.y,e.z-rendered.eye.z};
    assert(fabs(frame_dot(rendered.right,delta))<1e-4&&fabs(frame_dot(rendered.up,delta))<1e-4);
    s.hi.y=30;
    assert(stock_frame_contact(&s,e,p,true,FRAME_ENEMY_FOCUSED,&target,&both)&&!both&&target.y==30&&stock_test_body(&s,target,e));
    /* Both already visible: minimum mode must not move or zoom. */
    pos=(FramePoint){0,25,0};s=stock_test_model(pos,false,0);
    e=(FramePoint){1,0,1};p=(FramePoint){-1,0,-1};
    assert(stock_frame_contact(&s,e,p,true,FRAME_MINIMUM,&target,&both)&&both);
    assert(target.x==pos.x&&target.y==pos.y&&target.z==pos.z);
    /* Native queue bounds participate in the solve, not a post-solve clamp. */
    s.lo.x=-2;s.hi.x=2;e.x=7;p.x=4;
    assert(stock_frame_contact(&s,e,p,true,FRAME_ENEMY_FOCUSED,&target,&both)&&both);
    assert(target.x<=2.00001&&stock_test_body(&s,target,e)&&stock_test_body(&s,target,p));
    /* Invalid base pose must be rejected, never silently reinterpret it. */
    rendered=stock_test_rendered(&s,pos);rendered.eye.x+=1;
    assert(!stock_frame_prepare(&s,&rendered,pos));
    for(int i=0;i<500;++i){
        pos=(FramePoint){sin(i*.1)*10,15+i%25,cos(i*.11)*10};
        s=stock_test_model(pos,i%2==0,i*37.0);s.hi.y=300;
        e=(FramePoint){sin(i*.37)*25,(i%3)*.2,cos(i*.51)*25};
        p=(FramePoint){cos(i*.29)*25,(i%5)*.2,sin(i*.17)*25};
        FramePoint points[]={e,frame_raise(e,FRAME_BODY_HEIGHT),p,frame_raise(p,FRAME_BODY_HEIGHT)};
        assert(stock_frame_contact(&s,e,p,true,FRAME_MINIMUM,&target,&both)&&both);
        zoom=target.y;assert(zoom>=pos.y&&zoom<=s.hi.y);
        if(zoom>pos.y+.01)assert(!stock_fit_height(&s,points,4,zoom-.01,NULL,&target));
        for(int mode=FRAME_MINIMUM;mode<=FRAME_ENEMY_FOCUSED;++mode){
            assert(stock_frame_contact(&s,e,p,true,mode,&target,&both)&&both);
            assert(fabs(target.y-zoom)<1e-6&&stock_test_body(&s,target,e)&&stock_test_body(&s,target,p));
        }
    }
    puts("PASS: native base/beauty pose, stock zoom, bounds, mode preferences, invalid pose and 500 generated cases");
}
