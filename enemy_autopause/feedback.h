#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>
static void wav16(unsigned char *p,uint16_t v){memcpy(p,&v,2);}
static void wav32(unsigned char *p,uint32_t v){memcpy(p,&v,4);}
typedef struct {float x,y,z;} ContactPoint;
static bool contact_camera_target(ContactPoint enemy,ContactPoint eye,ContactPoint back,
                                  ContactPoint *target,ContactPoint *ground) {
    if(!isfinite(eye.x)||!isfinite(eye.y)||!isfinite(eye.z)||!isfinite(back.x)||
       !isfinite(back.y)||!isfinite(back.z)||back.y<0.05f||eye.y<=0)return false;
    ground->x=eye.x-eye.y*back.x/back.y;
    ground->y=0;
    ground->z=eye.z-eye.y*back.z/back.y;
    *target=(ContactPoint){enemy.x+eye.x-ground->x,eye.y,enemy.z+eye.z-ground->z};
    return isfinite(target->x)&&isfinite(target->z);
}
#define DENIED_SOUND_SAMPLES 1760
#define DENIED_SOUND_BYTES (44+DENIED_SOUND_SAMPLES*2)
static void contact_denial_sound(unsigned char wav[DENIED_SOUND_BYTES]) {
    memcpy(wav,"RIFF",4);wav32(wav+4,DENIED_SOUND_BYTES-8);
    memcpy(wav+8,"WAVEfmt ",8);wav32(wav+16,16);wav16(wav+20,1);wav16(wav+22,1);
    wav32(wav+24,16000);wav32(wav+28,32000);wav16(wav+32,2);wav16(wav+34,16);
    memcpy(wav+36,"data",4);wav32(wav+40,DENIED_SOUND_SAMPLES*2);
    for(unsigned i=0;i<DENIED_SOUND_SAMPLES;i++) {
        double t=(double)i/16000;
        // One blunt, low "bot" pulse: rounded buzzer harmonics, a slight
        // downward bend, and short edge fades. No speech or second note.
        double phase=6.283185307179586*(240*t-180*t*t);
        double envelope=fmin(1,t/0.005)*fmin(1,(0.11-t)/0.025);
        double tone=0.60*sin(phase)+0.27*sin(3*phase)+0.13*sin(5*phase);
        int16_t sample=(int16_t)(tone*envelope*4200);
        memcpy(wav+44+2*i,&sample,2);
    }
}
#define CONTACT_SOUND_SAMPLES 3840
#define CONTACT_SOUND_BYTES (44+CONTACT_SOUND_SAMPLES*2)
static void contact_chime(unsigned char wav[CONTACT_SOUND_BYTES]) {
    memcpy(wav,"RIFF",4);wav32(wav+4,CONTACT_SOUND_BYTES-8);
    memcpy(wav+8,"WAVEfmt ",8);wav32(wav+16,16);wav16(wav+20,1);wav16(wav+22,1);
    wav32(wav+24,16000);wav32(wav+28,32000);wav16(wav+32,2);wav16(wav+34,16);
    memcpy(wav+36,"data",4);wav32(wav+40,CONTACT_SOUND_SAMPLES*2);
    for(unsigned i=0;i<CONTACT_SOUND_SAMPLES;i++) {
        double t=(double)i/16000;
        // Two muted warning pulses with close, slightly falling tones. Short
        // fades prevent clicks; the silence between pulses gives urgency
        // without a loud attack, musical upward interval or repeating siren.
        double u=t<0.125?t:t-0.125;
        double envelope=0;
        if(u<0.095) {
            double attack=fmin(1,u/0.008);
            double release=fmin(1,(0.095-u)/0.020);
            envelope=attack*release;
        }
        double phase=650*u-180*u*u;
        double tone=0.68*sin(6.283185307179586*phase)+
                    0.22*sin(6.283185307179586*(phase+60*u))+
                    0.10*sin(12.566370614359172*phase);
        int16_t sample=(int16_t)(tone*envelope*5200);
        memcpy(wav+44+2*i,&sample,2);
    }
}
