#include "notice_position_115.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    unsigned char context[0x4038]={0}, expected[sizeof context];
    unsigned char view[20]={0};
    void *view_list[]={view};
    void **views=view_list;
    int32_t count=1,flags=0;
    NoticeVec pos={100.0f,200.0f},size={1920.0f,1080.0f};
    unsigned char *n=context+0x3f30;
    memset(n,0xa5,0x70);
    memcpy(n,&flags,sizeof flags);
    memcpy(context+0x4028,&count,sizeof count);
    memcpy(context+0x4030,&views,sizeof views);
    memcpy(view+4,&pos,sizeof pos);
    memcpy(view+12,&size,sizeof size);

    assert(!notice_position_115(NULL));
    memcpy(expected,context,sizeof context);
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));

    context[0x3db4]=1;
    flags=0x10;
    memcpy(n,&flags,sizeof flags);
    memcpy(expected,context,sizeof context);
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));

    flags=0;
    memcpy(n,&flags,sizeof flags);
    count=0;
    memcpy(context+0x4028,&count,sizeof count);
    memcpy(expected,context,sizeof context);
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));
    count=1;
    memcpy(context+0x4028,&count,sizeof count);
    view_list[0]=NULL;
    memcpy(expected,context,sizeof context);
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));
    view_list[0]=view;

    size.x=0;
    memcpy(view+12,&size,sizeof size);
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));
    size.x=1920;
    pos.x=NAN;
    memcpy(view+4,&pos,sizeof pos);
    memcpy(view+12,&size,sizeof size);
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));

    pos.x=100;
    memcpy(view+4,&pos,sizeof pos);
    const int32_t one=1;
    const NoticeVec center={1060,740},pivot={0.5f,0.5f};
    memcpy(expected+0x3f30,&one,sizeof one);
    memcpy(expected+0x3f34,&one,sizeof one);
    memcpy(expected+0x3f40,&center,sizeof center);
    memcpy(expected+0x3f48,&pivot,sizeof pivot);
    assert(notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));
    /* Until Begin consumes HasPos, do not overwrite the request. */
    assert(!notice_position_115(context));
    assert(!memcmp(expected,context,sizeof context));
    puts("PASS: 116 notice position, pivot, field isolation and request guards");
    return 0;
}
