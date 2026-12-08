#include "contact_framing.h"
#include "test_native_camera_framing.h"
#include "test_partial_spotter.h"
#include <assert.h>
#include <stdio.h>
static bool close_to(double a,double b){return fabs(a-b)<0.0002;}
static FrameCamera camera(double yaw,double pitch,double d,double fov,double aspect,double max){
    const double y=yaw*.017453292519943295,t=pitch*.017453292519943295;
    double sy=sin(y),cy=cos(y),sp=sin(t),cp=cos(t);
    FramePoint back={cp*sy,-sp,cp*cy};
    double scale=1/tan(fov*.008726646259971648);
    return (FrameCamera){{back.x*d,back.y*d,back.z*d},{cy,0,-sy},{sp*sy,cp,sp*cy},back,
        scale/aspect,scale,.1,.1,max-d};
}
static bool visible(FrameCamera c,FrameResult o,FramePoint p){
    FramePoint delta={p.x-c.eye.x-o.dx-c.back.x*o.extra,p.y-c.eye.y-c.back.y*o.extra,p.z-c.eye.z-o.dz-c.back.z*o.extra};
    double d=-frame_dot(c.back,delta),margin=1-2*c.margin;
    return d>=c.near_depth-1e-6&&fabs(frame_dot(c.right,delta)*c.sx)<=d*margin+1e-6&&fabs(frame_dot(c.up,delta)*c.sy)<=d*margin+1e-6;
}
static bool body_visible(FrameCamera c,FrameResult o,FramePoint p){
    return visible(c,o,p)&&visible(c,o,frame_raise(p,FRAME_BODY_HEIGHT));
}
int main(void){
    test_native_camera_framing();
    test_partial_spotter();
    FrameCamera c=camera(0,-90,10,90,1,30);FrameResult o;
    FramePoint e={2,0,2},s={-3,0,-2};
    assert(frame_contact(&c,e,s,true,&o)&&o.both&&close_to(o.dx,0)&&close_to(o.dz,0)&&close_to(o.extra,0));
    e=(FramePoint){10,0,0};s=(FramePoint){0,0,0};
    assert(frame_contact(&c,e,s,true,&o)&&o.both&&close_to(o.dx,2)&&close_to(o.dz,0)&&close_to(o.extra,0));
    e.x=12;s.x=-12;
    assert(frame_contact(&c,e,s,true,&o)&&o.both&&close_to(o.extra,5)&&close_to(o.dx,0));
    assert(visible(c,o,e)&&visible(c,o,s));
    assert(frame_contact(&c,e,s,false,&o)&&!o.both&&close_to(o.extra,0)&&close_to(o.dx,4)&&visible(c,o,e));
    c.max_extra=2;
    assert(frame_contact(&c,e,s,true,&o)&&!o.both&&close_to(o.extra,2)&&visible(c,o,e));
    c=camera(90,-90,10,90,1,30);e=(FramePoint){0,0,10};s=(FramePoint){0,0,0};
    assert(frame_contact(&c,e,s,true,&o)&&o.both&&close_to(o.dx,0)&&close_to(o.dz,2));
    /* Distinct focal preferences at a wide zoom and constrained framing. */
    c=camera(0,-90,20,90,1,30);
    e=(FramePoint){6,0,0};s=(FramePoint){-2,0,0};
    const double expected[]={0,2,3.6,6};
    for(int mode=FRAME_MINIMUM;mode<=FRAME_ENEMY_FOCUSED;++mode){
        assert(frame_contact_mode(&c,e,s,true,mode,&o)&&o.both&&close_to(o.extra,0));
        assert(close_to(o.dx,expected[mode])&&close_to(o.dz,0)&&body_visible(c,o,e)&&body_visible(c,o,s));
    }
    c=camera(0,-90,10,90,1,30);e.x=10;s.x=0;
    assert(frame_contact_mode(&c,e,s,true,FRAME_ENEMY_FOCUSED,&o)&&o.both&&close_to(o.dx,6.48)&&body_visible(c,o,e)&&body_visible(c,o,s));
    e.x=12;s.x=-12;c.max_extra=2;
    for(int mode=FRAME_MINIMUM;mode<=FRAME_ENEMY_FOCUSED;++mode){
        assert(frame_contact_mode(&c,e,s,true,mode,&o)&&!o.both&&close_to(o.extra,2)&&body_visible(c,o,e));
        assert(frame_contact_mode(&c,e,s,false,mode,&o)&&!o.both&&close_to(o.extra,0)&&body_visible(c,o,e));
    }
    assert(!frame_contact_mode(&c,e,s,true,FRAME_ENEMY_ONLY,&o));
    assert(!frame_contact_mode(&c,e,s,true,-1,&o));
    assert(frame_setting_mode(-1,true)==FRAME_MINIMUM&&frame_setting_mode(-1,false)==FRAME_ENEMY_ONLY);
    assert(frame_setting_mode(FRAME_ENEMY_BIASED,false)==FRAME_ENEMY_BIASED);
    assert(frame_setting_mode(99,true)==FRAME_MINIMUM);
    /* Shallow tilted camera: feet fit, but enemy head is above safe viewport. */
    c=camera(0,-25,10,45,16.0/9,50);
    e=(FramePoint){0,0,-15};s=(FramePoint){0,0,0};
    assert(frame_contact(&c,e,s,true,&o)&&o.both&&close_to(o.dx,0)&&close_to(o.dz,0)&&close_to(o.extra,0));
    assert(!body_visible(c,o,e));
    for(int mode=FRAME_MINIMUM;mode<=FRAME_ENEMY_FOCUSED;++mode){
        assert(frame_contact_mode(&c,e,s,true,mode,&o)&&o.both&&body_visible(c,o,e)&&body_visible(c,o,s));
    }
    /* Even a single standing segment can exceed the viewport at close zoom.
     * When zoom is disabled, use torso fallback rather than a legacy foot pan. */
    c=camera(0,-60,2,20,1,2);e=(FramePoint){0,0,0};s=(FramePoint){30,0,0};
    assert(frame_contact_mode(&c,e,s,false,FRAME_MINIMUM,&o)&&!o.both&&o.extra==0&&visible(c,o,frame_raise(e,FRAME_TORSO_HEIGHT)));
    /* Vary yaw, pitch, aspect, zoom, elevation and anchor. Check projection directly. */
    for(int i=0;i<4000;++i){
        c=camera(i*37.0,-25-(i%66),5+i%20,45,(i%3==0)?4.0/3:(i%3==1)?16.0/9:32.0/9,500);
        c.eye.x+=17;c.eye.z-=11;
        e=(FramePoint){sin(i*.37)*25+17,(i%5)*.2,cos(i*.51)*25-11};
        s=(FramePoint){cos(i*.29)*25+17,(i%7)*.2,sin(i*.17)*25-11};
        assert(frame_contact(&c,e,s,true,&o)&&o.both&&o.extra>=0&&visible(c,o,e)&&visible(c,o,s));
        FrameResult minimum;
        assert(frame_contact_mode(&c,e,s,true,FRAME_MINIMUM,&minimum)&&minimum.both&&minimum.extra>=o.extra-1e-6);
        FrameResult preferred;
        for(int mode=FRAME_MINIMUM;mode<=FRAME_ENEMY_FOCUSED;++mode){
            assert(frame_contact_mode(&c,e,s,true,mode,&preferred)&&preferred.both);
            assert(close_to(preferred.extra,minimum.extra)&&body_visible(c,preferred,e)&&body_visible(c,preferred,s));
            if(mode==FRAME_MINIMUM)assert(preferred.dx==minimum.dx&&preferred.dz==minimum.dz&&preferred.extra==minimum.extra);
            assert(frame_contact_mode(&c,e,s,false,mode,&preferred)&&preferred.extra==0);
            if(preferred.both)assert(body_visible(c,preferred,e)&&body_visible(c,preferred,s));
            else {double x,z;FramePoint ep[]={e,frame_raise(e,FRAME_BODY_HEIGHT)};
                if(frame_solve(&c,ep,2,0,&x,&z))assert(body_visible(c,preferred,e));
                else assert(visible(c,preferred,frame_raise(e,FRAME_TORSO_HEIGHT)));}
        }
        double x,z;FramePoint p[]={e,s};
        if(o.extra>.01)assert(!frame_solve(&c,p,2,o.extra-.01,&x,&z));
        else if(o.extra==0)assert(frame_solve(&c,p,2,0,&x,&z));
        FramePoint body[]={e,frame_raise(e,FRAME_BODY_HEIGHT),s,frame_raise(s,FRAME_BODY_HEIGHT)};
        if(minimum.extra>.01)assert(!frame_solve(&c,body,4,minimum.extra-.01,&x,&z));
        else if(minimum.extra==0)assert(frame_solve(&c,body,4,0,&x,&z));
    }
    c=camera(37,-55,18,45,16.0/9,180);
    float view[]={c.right.x,c.right.y,c.right.z,-frame_dot(c.right,c.eye),
        c.up.x,c.up.y,c.up.z,-frame_dot(c.up,c.eye),c.back.x,c.back.y,c.back.z,-frame_dot(c.back,c.eye),0,0,0,1};
    float proj[16]={0};proj[0]=c.sx;proj[5]=c.sy;FrameCamera recovered;
    assert(frame_from_view(view,proj,.1,100,&recovered));
    assert(close_to(c.eye.x,recovered.eye.x)&&close_to(c.eye.y,recovered.eye.y)&&close_to(c.eye.z,recovered.eye.z));
    c.sx=NAN;assert(!frame_contact(&c,e,s,true,&o));
    assert(!frame_contact_mode(&c,e,s,true,FRAME_MINIMUM,&o));
    c=camera(0,-90,10,90,1,30);c.right.x=2;assert(!frame_contact(&c,e,s,true,&o));
    puts("PASS: matrix-based contact framing; 4000 cases, zoom minimality, invalid projection/basis");
    puts("PASS: four framing preferences, common zoom, viewport containment, legacy setting migration");
    puts("PASS: feet/head constraints, shallow-tilt cropping, torso fallback, full-height minimum zoom");
}
