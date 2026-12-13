#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <string.h>

/* DK2 114-B KHM animation-only files: node-major, frame-minor. */
typedef struct KhmTransform {
    float qRot[4],vTrans[3],vScale[3];
} KhmTransform;
typedef struct KhmAnimation {
    KhmTransform *pNodeTransforms;
    int32_t numNodes,numNodeFrames;
    float frameDurationMs;
} KhmAnimation;
_Static_assert(sizeof(KhmTransform)==0x28,"KHM transform size");
_Static_assert(offsetof(KhmTransform,vTrans)==0x10,"KHM translation");
_Static_assert(offsetof(KhmTransform,vScale)==0x1c,"KHM scale");
_Static_assert(sizeof(KhmAnimation)==0x18,"KHM animation size");
_Static_assert(offsetof(KhmAnimation,numNodes)==8,"KHM node count");
_Static_assert(offsetof(KhmAnimation,numNodeFrames)==12,"KHM frame count");
_Static_assert(offsetof(KhmAnimation,frameDurationMs)==0x10,"KHM frame duration");

enum { ARES_BODY_NODES=43, ARES_SOURCE_NODES=54, ARES_FRAMES=31,
       ARES_MAX_NODES=55, STOCK_FIRE_NODES=44, STOCK_FIRE_FRAMES=6 };
static const char *const ares_helpers[]={
    "shield","Prop_L","Prop_R","prop_back_rifle","prop_back_rpg",
    "vest_right","vest_left","vest_back_right","vest_back_left",
    "prop_front_rifle","prop_sidearm"
};
_Static_assert(sizeof(ares_helpers)/sizeof(*ares_helpers)==ARES_SOURCE_NODES-ARES_BODY_NODES,
               "ARES helper count");

/* Source track mapping for the live skeleton. Body indices 0-42 are
   identical in the verified ARES and stock assets. A trailing unmatched
   helper is filled by native UpdateAnimation, not by a fabricated pose. */
static inline bool ares_fire_layout(const uintptr_t manager,int8_t map[ARES_MAX_NODES],
                                    unsigned *nodes) {
    unsigned n=*(const uint32_t *)manager,prop=*(const uint32_t *)(manager+0x4220);
    if(n<44 || n>ARES_MAX_NODES || prop<ARES_BODY_NODES || prop>=n)return false;
    memset(map,-1,ARES_MAX_NODES);
    for(unsigned i=0;i<ARES_BODY_NODES;i++)map[i]=(int8_t)i;
    for(unsigned i=ARES_BODY_NODES;i<n;i++) {
        const char *name=(const char *)(manager+8+(uintptr_t)i*0xa8+0x60);
        for(unsigned j=0;j<sizeof(ares_helpers)/sizeof(*ares_helpers);j++)
            if(!strcmp(name,ares_helpers[j])) {map[i]=(int8_t)(ARES_BODY_NODES+j);break;}
        if(map[i]<0) {
            if(i==n-1 && !strcmp(name,"vest_back_m320")) {n--;break;}
            return false;
        }
    }
    if(prop>=n || map[prop]!=45)return false;
    *nodes=n;return true;
}

/* Shortest-arc quaternion SLERP; only the stock tracks are resampled. */
static inline KhmTransform ares_fire_interpolate(const KhmTransform *a,
                                                  const KhmTransform *b,float t) {
    if(t==0)return *a;
    if(t==1)return *b;
    KhmTransform out;
    float dot=0;
    for(unsigned i=0;i<4;i++)dot+=a->qRot[i]*b->qRot[i];
    float sign=dot<0?-1.0f:1.0f;
    dot=fminf(fabsf(dot),1.0f);
    float wa=1-t,wb=t;
    if(dot<0.9995f) {
        float angle=acosf(dot),den=sinf(angle);
        wa=sinf((1-t)*angle)/den;wb=sinf(t*angle)/den;
    }
    float norm=0;
    for(unsigned i=0;i<4;i++) {
        out.qRot[i]=wa*a->qRot[i]+wb*sign*b->qRot[i];
        norm+=out.qRot[i]*out.qRot[i];
    }
    if(norm>0) {
        float inv=1/sqrtf(norm);
        for(unsigned i=0;i<4;i++)out.qRot[i]*=inv;
    }
    for(unsigned i=0;i<3;i++) {
        out.vTrans[i]=a->vTrans[i]+t*(b->vTrans[i]-a->vTrans[i]);
        out.vScale[i]=a->vScale[i]+t*(b->vScale[i]-a->vScale[i]);
    }
    return out;
}

static inline bool ares_fire_build(KhmAnimation *out,KhmTransform *data,
                                    const KhmAnimation *original,const KhmAnimation *stock,
                                    const int8_t map[ARES_MAX_NODES],unsigned nodes) {
    if(!original || !stock || !original->pNodeTransforms || !stock->pNodeTransforms ||
       original->numNodes!=ARES_SOURCE_NODES || original->numNodeFrames!=ARES_FRAMES ||
       stock->numNodes!=STOCK_FIRE_NODES || stock->numNodeFrames!=STOCK_FIRE_FRAMES ||
       nodes<44 || nodes>ARES_MAX_NODES)return false;
    for(unsigned i=0;i<nodes;i++) {
        int src=map[i];
        if(src<0 || src>=ARES_SOURCE_NODES)return false;
        KhmTransform *track=data+i*ARES_FRAMES;
        if(i<ARES_BODY_NODES || src==45) {
            unsigned stock_node=i<ARES_BODY_NODES?i:43;
            const KhmTransform *s=stock->pNodeTransforms+stock_node*STOCK_FIRE_FRAMES;
            for(unsigned f=0;f<ARES_FRAMES;f++) {
                unsigned lo=f/6,hi=lo<5?lo+1:5;
                track[f]=ares_fire_interpolate(s+lo,s+hi,(float)(f%6)/6);
            }
        } else memcpy(track,original->pNodeTransforms+src*ARES_FRAMES,
                      ARES_FRAMES*sizeof(*track));
    }
    *out=(KhmAnimation){data,(int32_t)nodes,ARES_FRAMES,original->frameDurationMs};
    return true;
}
