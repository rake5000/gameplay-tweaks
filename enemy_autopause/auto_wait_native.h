#pragma once
#include "wait_placement.h"
static void *wait_server_list;
static int w_head,w_next,w_owner,w_type,w_view,w_list,w_count,w_route,w_points,w_index,w_controllable;
static int w_actions,w_action,w_triggered,w_atype,w_code,w_origin,w_ownerid,w_wpindex,w_direction,w_clear;
static int64_t w_good,w_wait,w_waitcode,w_event,w_netall,w_codes[4];
static unsigned w_action_size;
static void *(*w_add_event)(const void *,int,int);
static void (*w_write_bits)(void *,int,int);
static void (*w_serialize)(const void *,void *);
static uint32_t wait_troopers[4096];
static unsigned wait_count;
static ULONGLONG wait_expires;
#include "wait_pie_native.h"
static void *wait_find(void *list,int head_offset,int next_offset,int owner_offset,uint32_t id) {
    void *head=AT(void *,list,head_offset),*node=AT(void *,list,next_offset);
    for(unsigned n=0;node && node!=head && n<12000;n++) {
        void *object=AT(void *,node,owner_offset);node=AT(void *,node,next_offset);
        if(object && AT(uint32_t,object,off_id)==id)return object;
    }
    return NULL;
}
/* Select a living, controllable operator whose native visibility list
 * contains this exact enemy. Independent of automatic Wait for clear. */
static bool find_contact_spotter(uint32_t enemy,ContactPoint target,ContactPoint *position,uint32_t *selected_id){
    void *head=AT(void *,wait_server_list,w_head),*node=AT(void *,wait_server_list,w_next);
    double best=HUGE_VAL;uint32_t best_id=UINT32_MAX;
    for(unsigned n=0;node&&node!=head&&n<12000;n++){
        void *human=AT(void *,node,w_owner);node=AT(void *,node,w_next);
        if(!human||AT(int,human,w_type)!=w_good||!(AT(float,human,off_health)>0))continue;
        uint32_t id=AT(uint32_t,human,off_id);
        void *client_human=wait_find(human_list,off_head,off_next,off_owner,id);
        if(!client_human||!AT(bool,client_human,w_controllable))continue;
        void *view=(unsigned char *)human+w_view;
        int total=AT(int,view,w_count);uint32_t *ids=AT(uint32_t *,view,w_list);
        if(total<0||total>12000||(total&&!ids))continue;
        bool sees=false;
        for(int i=0;i<total;i++)if(ids[i]==enemy){sees=true;break;}
        if(!sees)continue;
        ContactPoint point=AT(ContactPoint,client_human,off_origin);
        double dx=(double)point.x-target.x,dz=(double)point.z-target.z,d=dx*dx+dz*dz;
        if(isfinite(point.y)&&isfinite(d)&&(d<best||(d==best&&id<best_id))){
            best=d;best_id=id;*position=point;
        }
    }
    *selected_id=best_id;
    return isfinite(best);
}
static void wait_collect(const uint32_t *enemies,unsigned count) {
    wait_count=0;wait_expires=GetTickCount64()+3000;
    void *head=AT(void *,wait_server_list,w_head),*node=AT(void *,wait_server_list,w_next);
    for(unsigned n=0;node && node!=head && n<12000;n++) {
        void *human=AT(void *,node,w_owner);node=AT(void *,node,w_next);
        if(!human || AT(int,human,w_type)!=w_good || !(AT(float,human,off_health)>0))continue;
        uint32_t id=AT(uint32_t,human,off_id);
        void *client_human=wait_find(human_list,off_head,off_next,off_owner,id);
        if(!client_human || !AT(bool,client_human,w_controllable))continue;
        void *view=(unsigned char *)human+w_view;
        int total=AT(int,view,w_count);uint32_t *ids=AT(uint32_t *,view,w_list);
        if(total<0 || total>12000 || (total && !ids))continue;
        bool spots=false;
        for(int i=0;i<total && !spots;i++)for(unsigned j=0;j<count;j++)
            if(ids[i]==enemies[j]){spots=true;break;}
        if(spots && wait_count<4096)wait_troopers[wait_count++]=id;
    }
}
static bool wait_already_present(void *human,ContactPoint current,const ContactPoint *points,
                                 int total,int next,WaitPlacement proposed) {
    void *actions=(unsigned char *)human+w_actions;
    int count=AT(int,actions,w_count);void **items=AT(void **,actions,w_list);
    if(count<0 || count>4096 || (count && !items))return false;
    for(int i=0;i<count;i++) {
        void *object=items[i];if(!object || AT(bool,object,w_triggered))continue;
        void *action=(unsigned char *)object+w_action;
        if(AT(int,action,w_atype)!=w_wait || AT(int,action,w_code)!=w_waitcode)continue;
        if(AT(uint32_t,action,w_ownerid)!=AT(uint32_t,human,off_id))continue;
        WaitPlacement existing={AT(ContactPoint,action,w_origin),AT(int,action,w_wpindex)};
        if(wait_markers_near(current,points,total,next,proposed,existing))return true;
    }
    return false;
}
static bool wait_send(void *client,uint32_t id,WaitPlacement placement,int code) {
    static unsigned char action[256];memset(action,0,sizeof action);
    AT(int,action,w_atype)=(int)w_wait;AT(int,action,w_code)=code;
    AT(uint32_t,action,w_ownerid)=id;AT(int,action,w_wpindex)=placement.segment;
    placement.point.y=0.11f;AT(ContactPoint,action,w_origin)=placement.point;
    AT(ContactPoint,action,w_direction)=((ContactPoint){0,1,0});AT(int16_t,action,w_clear)=500;
    if(wait_pie_ready)AT(int,action,WAIT_REQUEST_STATE)=wait_creation_tag();
    void *packet=w_add_event(client,(int)w_event,(int)w_netall);
    if(!packet)return false;
    w_write_bits(packet,0,1);w_serialize(action,packet);
    return true;
}
static bool coordination_present(void *human,ContactPoint current,const ContactPoint *points,int total,int next,
                                 WaitPlacement proposed,double after,double travel) {
    void *actions=(unsigned char *)human+w_actions;
    int count=AT(int,actions,w_count);void **items=AT(void **,actions,w_list);
    if(count<0 || count>4096 || (count && !items))return false;
    const double radius=fmax(0.30,travel);
    double wanted;
    bool have_distance=wait_route_distance(current,points,total,next,proposed,&wanted);
    for(int i=0;i<count;i++) {
        void *object=items[i];if(!object)continue;
        void *action=(unsigned char *)object+w_action;
        if(AT(int,action,w_atype)!=w_wait || AT(int,action,w_code)!=w_codes[coord_code] ||
           AT(uint32_t,action,w_ownerid)!=AT(uint32_t,human,off_id))continue;
        // An active hold can be triggered and still carry its pending go code.
        if(wait_is_unedited_automatic(object))return true;
        if(!have_distance || AT(bool,object,w_triggered))continue;
        WaitPlacement existing={AT(ContactPoint,action,w_origin),AT(int,action,w_wpindex)};double at;
        if(wait_existing_distance(current,points,total,next,existing,&at) && at>after &&
           fabs(at-wanted)<=radius+0.00001)return true;
    }
    return false;
}
static void coordinate_nearby(const ContactPoint *centers,unsigned centers_count,unsigned spotters_count,bool *participating) {
    if(!centers_count)return;
    void *head=AT(void *,wait_server_list,w_head),*node=AT(void *,wait_server_list,w_next);
    for(unsigned n=0;node && node!=head && n<12000;n++) {
        void *human=AT(void *,node,w_owner);node=AT(void *,node,w_next);
        if(!human || AT(int,human,w_type)!=w_good || !(AT(float,human,off_health)>0))continue;
        uint32_t id=AT(uint32_t,human,off_id);bool spotter=false;
        for(unsigned j=0;j<spotters_count;j++)if(wait_troopers[j]==id){spotter=true;break;}
        if(spotter || wait_suppressing(human))continue;
        void *client=wait_find(human_list,off_head,off_next,off_owner,id);
        if(!client || !AT(bool,client,w_controllable))continue;
        ContactPoint current=AT(ContactPoint,human,off_origin);bool nearby=false;
        for(unsigned j=0;j<centers_count;j++) {
            double dx=(double)current.x-centers[j].x,dz=(double)current.z-centers[j].z;
            if(dx*dx+dz*dz<=(double)coord_radius*coord_radius){nearby=true;break;}
        }
        if(!nearby)continue;
        void *route=(unsigned char *)human+w_route,*list=(unsigned char *)route+w_points;
        int total=AT(int,list,w_count),next=AT(int,route,w_index);ContactPoint *points=AT(ContactPoint *,list,w_list);
        if(total<0 || total>12000 || next<0 || (total && !points))continue;
        WaitPlacement hold={current,next<total?next-1:next};
        if(coord_teammate_m>0)
            hold=wait_placement_distance(current,points,total,next,coord_teammate_m);
        bool held=coordination_present(human,current,points,total,next,hold,-1,coord_teammate_m) ||
                  wait_send(client,id,hold,(int)w_codes[coord_code]);
        if(held)for(unsigned j=0;j<centers_count;j++) {
            double dx=(double)current.x-centers[j].x,dz=(double)current.z-centers[j].z;
            if(dx*dx+dz*dz<=(double)coord_radius*coord_radius)participating[j]=true;
        }
    }
}
static void wait_apply(void) {
    if(!wait_count)return;
    if(GetTickCount64()>=wait_expires){wait_count=0;return;}
    if(!is_paused(*server_slot))return;
    unsigned count=wait_count;wait_count=0;
    static ContactPoint centers[4096];unsigned centers_count=0;
    static bool participating[4096],has_trailing[4096];
    static void *trailing_clients[4096];static uint32_t trailing_ids[4096];
    static WaitPlacement trailing[4096];
    memset(participating,0,sizeof participating);memset(has_trailing,0,sizeof has_trailing);
    for(unsigned i=0;i<count;i++) {
        uint32_t id=wait_troopers[i];
        void *human=wait_find(wait_server_list,w_head,w_next,w_owner,id);
        void *client=wait_find(human_list,off_head,off_next,off_owner,id);
        if(!human || !client || !(AT(float,human,off_health)>0) || !AT(bool,client,w_controllable))continue;
        // A contact can pause the game while this operator already has an
        // active suppression order. Leave that order and its route in control.
        if(wait_suppressing(human))continue;
        void *route=(unsigned char *)human+w_route;
        void *list=(unsigned char *)route+w_points;
        int total=AT(int,list,w_count),next=AT(int,route,w_index);
        ContactPoint *points=AT(ContactPoint *,list,w_list);
        if(total<0 || total>12000 || next<0 || (total && !points))continue;
        ContactPoint current=AT(ContactPoint,human,off_origin);
        WaitPlacement placement=wait_placement(current,points,total,next);
        if(wait_already_present(human,current,points,total,next,placement))continue;
        // Native create requests add action markers without replacing the route.
        if(!wait_send(client,id,placement,(int)w_waitcode))continue;
        if(coord_enabled) {
            unsigned center=centers_count++;centers[center]=current;
            double at;
            if(wait_route_distance(current,points,total,next,placement,&at)) {
                WaitPlacement hold=wait_placement_distance(current,points,total,next,(float)at+coord_extra);
                double finish;
                if(wait_route_distance(current,points,total,next,hold,&finish) && finish>at+0.01 &&
                   !coordination_present(human,current,points,total,next,hold,at+0.01,coord_extra))
                    {has_trailing[center]=true;trailing_clients[center]=client;trailing_ids[center]=id;trailing[center]=hold;}
            }
        }
    }
    if(coord_enabled) {
        // A spotter must not wait for a group that never received a hold.
        // Mark participation per center, not for the entire contact batch.
        coordinate_nearby(centers,centers_count,count,participating);
        for(unsigned i=0;i<centers_count;i++)if(participating[i] && has_trailing[i])
            wait_send(trailing_clients[i],trailing_ids[i],trailing[i],(int)w_codes[coord_code]);
    }
}

static bool wait_init(void) {
    wait_server_list=api->ResolveSymbol("Human_Server::typeList");
    w_add_event=(void *(*)(const void *,int,int))api->ResolveSymbol("Entity_Common::Net_AddReliableEvent");
    w_write_bits=(void (*)(void *,int,int))api->ResolveSymbol("BitPacker::WriteBits");
    w_serialize=(void (*)(const void *,void *))api->ResolveSymbol("sActionWP::Net_SerializeStateWrite");
    if(!wait_server_list || !w_add_event || !w_write_bits || !w_serialize)return false;
    struct {int *offset;const char *type,*name;} fields[]={
        {&w_head,"LinkedList<Human_Server>","head"},{&w_next,"LinkedList<Human_Server>","next"},
        {&w_owner,"LinkedList<Human_Server>","owner"},{&w_type,"Human_Server","m_humanType"},
        {&w_view,"Human_Server","m_entitiesInView"},{&w_list,"List<unsigned int>","m_list"},
        {&w_count,"List<unsigned int>","m_elements"},{&w_route,"Human_Server","m_waypoints"},
        {&w_points,"Waypoints","m_vPoints"},{&w_index,"Waypoints","m_iCurrentIndex"},
        {&w_controllable,"Human_Client","m_isControlable"},{&w_actions,"Human_Server","m_actionWaypoints"},
        {&w_action,"ActionWP_Server","m_action"},{&w_triggered,"ActionWP_Server","m_alreadyTriggered"},
        {&w_atype,"sActionWP","type"},{&w_code,"sActionWP","gocode"},{&w_origin,"sActionWP","origin"},
        {&w_ownerid,"sActionWP","ownerId"},{&w_wpindex,"sActionWP","wpIndex"},
        {&w_direction,"sActionWP","direction"},{&w_clear,"sActionWP","waitForClearTime"}};
    for(unsigned i=0;i<sizeof fields/sizeof fields[0];i++) {
        *fields[i].offset=api->GetFieldOffset(fields[i].type,fields[i].name);
        if(*fields[i].offset<0)return false;
    }
    if(api->GetFieldOffset("List<Vector3>","m_list")!=w_list ||
       api->GetFieldOffset("List<Vector3>","m_elements")!=w_count ||
       api->GetFieldOffset("List<ActionWP_Server *>","m_list")!=w_list ||
       api->GetFieldOffset("List<ActionWP_Server *>","m_elements")!=w_count)return false;
    w_action_size=api->GetTypeSize("sActionWP");
    if(!w_action_size || w_action_size>256)return false;
    struct {int64_t *value;const char *type,*name;} enums[]={
        {&w_good,"eHumanType","HUMAN_GOODGUY"},{&w_wait,"eActionType","ACTION_WAIT_FOR_GOCODE"},
        {&w_waitcode,"eGoCode","GOCODE_WAIT_FOR_CLEAR"},
        {&w_event,"Entity_Common::eEntityEvent","EV_HUMAN_REQUEST_WAYPOINT_CREATE"},
        {&w_netall,"eNetworkMask","NET_ALL"}};
    for(unsigned i=0;i<sizeof enums/sizeof enums[0];i++)
        if(api->GetEnumValue(enums[i].type,enums[i].name,enums[i].value)!=DK2ML_OK)return false;
    const char *code_names[]={"GOCODE_A","GOCODE_B","GOCODE_C","GOCODE_D"};
    for(unsigned i=0;i<4;i++)if(api->GetEnumValue("eGoCode",code_names[i],&w_codes[i])!=DK2ML_OK)return false;
    wait_pie_init();
    return true;
}
