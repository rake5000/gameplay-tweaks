#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <math.h>
#include <stdlib.h>
#include <wchar.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"
#include "sliding.h"
#include "../gameplay_tweaks/waypoint_movement.h"
#include "phasing.h"
#include "../gameplay_tweaks/hotkeys.h"
#include "../enemy_autopause/sdk/include/rake_settings_api.h"
#include "../enemy_autopause/sdk/include/rake_settings_heading.h"
#include "../enemy_autopause/notice_position_115.h"

DK2ML_PLUGIN_MANIFEST(3,"Solid Characters","0.11.0","Rake5000","",116);
static const DK2ML_API *api;
static int health_offset,origin_offset;
static bool enabled=true,escape=true;
static GT_Hotkey solid_hotkey={.key='B',.modifiers=GT_CTRL,.default_key='B',.default_modifiers=GT_CTRL};
static bool leader_priority=true;
static int human_type_offset=-1;
static int64_t trooper_kind;
static int owner_mask_offset=-1;
static void **server_slot;
static int id_offset;
static int waypoints_offset,index_offset,points_offset,list_offset,count_offset;
static int game_time_offset;
static bool (*imgui_begin)(const char *,bool *,int);
static void **imgui_context;
static void (*imgui_end)(void),(*imgui_text)(const char *,...);
static int notice_flags,slider_type;
static bool (*imgui_checkbox)(const char *,bool *);
static const float radius_min=.05f,radius_max=.45f;
static bool (*imgui_slider)(const char *,int,void *,const void *,const void *,const char *,int);
static ULONGLONG notice_until;
static wchar_t settings[MAX_PATH];
static void *pointer_at(const void *p,int offset) {void *v;memcpy(&v,(const char *)p+offset,sizeof v);return v;}
typedef struct {uintptr_t a,b;unsigned aid,bid;TrafficHold hold;} TrafficPair;
static TrafficPair traffic_pairs[1024];
static bool path_heading(const unsigned char *human,Position origin,double *x,double *z) {
    const unsigned char *wp=human+waypoints_offset,*points=wp+points_offset;
    int index,count;memcpy(&index,wp+index_offset,4);memcpy(&count,points+count_offset,4);
    const Position *locations=pointer_at(points,list_offset);
    if(!locations||index<0||index>=count)return false;
    bool found=false;
    for(int i=index;i<count&&i<index+16;i++) {
        *x=(double)locations[i].x-origin.x;*z=(double)locations[i].z-origin.z;
        if(hypot(*x,*z)>.01)found=true;
        if(hypot(*x,*z)>=.30)return true;
    }
    return found;
}
// +1: this moving teammate leads; -1: it follows. Never give rear priority
// over another owner/faction, a stationary person, or opposing traffic.
static int priority_for(const unsigned char *self,const unsigned char *other,Position start,Position end,Position other_pos) {
    if(!leader_priority||owner_mask_offset<0||!self||!other||!server_slot||!*server_slot)return 0;
    unsigned a_owner,b_owner,aid,bid;
    memcpy(&a_owner,self+owner_mask_offset,4);memcpy(&b_owner,other+owner_mask_offset,4);
    if(!(a_owner&b_owner))return 0;
    // Use local requested motion for the caller. The other trooper need
    // not have an active route: a rear waiting person must not pin the front man.
    double ax=(double)end.x-start.x,az=(double)end.z-start.z,bx=0,bz=0;
    if(hypot(ax,az)<.00001&&!path_heading(self,start,&ax,&az)){ax=0;az=0;}
    if(!path_heading(other,other_pos,&bx,&bz)){bx=0;bz=0;}
    if(hypot(ax,az)<.00001&&hypot(bx,bz)<.00001)return 0;
    memcpy(&aid,self+id_offset,4);memcpy(&bid,other+id_offset,4);
    // Canonical identity means both callback orders share one decision.
    bool first=aid<bid||(aid==bid&&(uintptr_t)self<(uintptr_t)other);
    const unsigned char *a=first?self:other,*b=first?other:self;
    unsigned low=first?aid:bid,high=first?bid:aid;
    Position pa=first?start:other_pos,pb=first?other_pos:start;
    double adx=first?ax:bx,adz=first?az:bz,bdx=first?bx:ax,bdz=first?bz:az;
    TrafficPair *pair=&traffic_pairs[(low*131u+high)%1024];
    if(pair->a!=(uintptr_t)a||pair->b!=(uintptr_t)b||pair->aid!=low||pair->bid!=high)
        *pair=(TrafficPair){.a=(uintptr_t)a,.b=(uintptr_t)b,.aid=low,.bid=high};
    int now;memcpy(&now,(const unsigned char *)*server_slot+game_time_offset,4);
    int role=traffic_priority(&pair->hold,pa,pb,adx,adz,bdx,bdz,now);
    if(!role&&distance_xz(pa,pb)<=body_distance()+.10) {
        double al=hypot(adx,adz),bl=hypot(bdx,bdz);
        double ux=(al>.00001?adx/al:0)+(bl>.00001?bdx/bl:0);
        double uz=(al>.00001?adz/al:0)+(bl>.00001?bdz/bl:0),ul=hypot(ux,uz);
        bool opposing=al>.00001&&bl>.00001&&(adx*bdx+adz*bdz)/(al*bl)<0;
        if(ul>.0001&&!opposing) {
            ux/=ul;uz/=ul;
            double along=(pb.x-pa.x)*ux+(pb.z-pa.z)*uz;
            if(fabs(along)<.08) {
                role=1;
                pair->hold=(TrafficHold){.role=role,.last_time=now,.axis_x=ux,.axis_z=uz};
            }
        }
    }
    return first?role:-role;
}
#include "phasing_native.h"
static void changed(const DK2ML_Option *,void *);
static void toggle_solid(void) {enabled=!enabled;memset(traffic_pairs,0,sizeof traffic_pairs);}
static void frame(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;
    if(gt_hotkey_poll(&solid_hotkey,api->IsGameFocused()!=0,api->IsGameMenuOpen()!=0)) {
        toggle_solid();changed(NULL,NULL);notice_until=GetTickCount64()+1800;
    }
    if(GetTickCount64()<notice_until&&api->IsGameFocused()&&
       notice_position_115(imgui_context?*imgui_context:NULL)) {
        if(imgui_begin("Solid Characters##Rake5000SolidCharacters",NULL,notice_flags))
            imgui_text("Solid Characters: %s",enabled?"ON":"OFF");
        imgui_end();
    }
}

// A collision must not prevent recovery from initial penetration. The
// derivative of squared separation is twice this dot product. Nonnegative
// means the entire straight step stays as far away or moves farther away.
static int collision_pre(DK2ML_Regs *r,void *user) {
    (void)user;
    if(!enabled)return DK2ML_CALL_ORIGINAL;
    const unsigned char *other=(void *)(uintptr_t)DK2ML_Arg(r,1);
    const Position *start=(void *)(uintptr_t)DK2ML_Arg(r,3);
    int *time=(void *)(uintptr_t)DK2ML_Arg(r,4);
    Position *end=(void *)(uintptr_t)DK2ML_Arg(r,5);
    if(!other||!start||!end||!time)return DK2ML_CALL_ORIGINAL;
    float health;memcpy(&health,other+health_offset,sizeof health);
    Position origin;memcpy(&origin,other+origin_offset,sizeof origin);
    const unsigned char *self=(void *)(uintptr_t)DK2ML_Arg(r,0);
    bool block=false;
    {
        block=health>0&&phase_pair(self,other,*start,*end,origin)==PHASE_BLOCKED;
    }
    if(block) {
        // Match the native blocking response. DoCollisions subsequently clips
        // the destination to the sweep hit; do not alter positions directly.
        Position saved=*start;*end=saved;*time=(int)DK2ML_Arg(r,2);
    }
    r->rax=(r->rax&~UINT64_C(255))|(block?1:0);
    return DK2ML_SKIP_ORIGINAL;
}
static void changed(const DK2ML_Option *option,void *user) {
    (void)option;(void)user;
    character_radius=phase_radius(character_radius);
    friendly_core_radius=phase_core(friendly_core_radius,character_radius);
    phasing_speed=phase_speed_percent(phasing_speed);
    memset(traffic_pairs,0,sizeof traffic_pairs);
    if(settings[0]) {
        {
            wchar_t core_text[32],speed_text[32];
            swprintf(core_text,32,L"%.2f",(double)friendly_core_radius);
            swprintf(speed_text,32,L"%.0f",(double)phasing_speed);
            WritePrivateProfileStringW(L"SolidCharacters",L"FriendlyCoreRadiusMeters",core_text,settings);
            WritePrivateProfileStringW(L"SolidCharacters",L"PhasingSpeedPercent",speed_text,settings);
            WritePrivateProfileStringW(L"SolidCharacters",L"ProtectEngagingFriendlies",protect_engaging?L"1":L"0",settings);
        }
        wchar_t radius_text[32];swprintf(radius_text,32,L"%.4f",(double)character_radius);
        WritePrivateProfileStringW(L"SolidCharacters",L"RadiusMeters",radius_text,settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"LeaderPriority",leader_priority?L"1":L"0",settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"Enabled",enabled?L"1":L"0",settings);
        WritePrivateProfileStringW(L"SolidCharacters",L"AllowSeparation",escape?L"1":L"0",settings);
    }
}
static void draw_module_settings(void) {
    r5k_settings_heading(api,imgui_text,"Solid Characters",false);
    if(imgui_checkbox("Solid Characters###solid_enabled",&enabled))changed(NULL,NULL);
    gt_draw_binding(&solid_hotkey,"Toggle Solid Characters","gt_solid_binding");
    if(imgui_checkbox("Leader priority through turns",&leader_priority))changed(NULL,NULL);
    if(imgui_checkbox("Allow characters to move apart",&escape))changed(NULL,NULL);
    {
        if(imgui_slider("Slow phasing radius",slider_type,&character_radius,&radius_min,&radius_max,"%.2f m",0))changed(NULL,NULL);
        if(imgui_slider("Friendly solid core radius",slider_type,&friendly_core_radius,&core_min,&character_radius,"%.2f m",0))changed(NULL,NULL);
        if(imgui_slider("Phasing movement speed",slider_type,&phasing_speed,&phase_min,&phase_max,"%.0f%%",0))changed(NULL,NULL);
        if(imgui_checkbox("Prevent squeezing during engagement (except retreating)",&protect_engaging))changed(NULL,NULL);
    }
}
static void reset_module_settings(void){
 enabled=escape=leader_priority=true;
 character_radius=0.25f;
 friendly_core_radius=.10f;phasing_speed=50;protect_engaging=true;
 gt_hotkey_reset(&solid_hotkey);
 changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule settings_module={
 {sizeof(R5K_ResettableSettingsModule),"Solid Characters",draw_module_settings},reset_module_settings
};
static float solid_friendly_spacing(void) {
    return enabled?2.0f*friendly_core_radius:-1.0f;
}
static const struct {
    uint32_t struct_size;
    float (*friendly_spacing)(void);
} solid_spacing_api={sizeof solid_spacing_api,solid_friendly_spacing};
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;api=loader;
    if(!api||api->apiVersion<3)return 1;
    void *target=api->ResolveSymbol("Human_Server::OnHumanCollision");
    server_slot=api->ResolveSymbol("g_pGameServer");
    imgui_begin=(bool (*)(const char *,bool *,int))api->ResolveSymbol("ImGui::Begin");
    imgui_context=api->ResolveSymbol("GImGui");
    imgui_checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
    imgui_slider=(bool (*)(const char *,int,void *,const void *,const void *,const char *,int))api->ResolveSymbol("ImGui::SliderScalar");
    imgui_end=(void (*)(void))api->ResolveSymbol("ImGui::End");
    imgui_text=(void (*)(const char *,...))api->ResolveSymbol("ImGui::Text");
    human_type_offset=api->GetFieldOffset("Human_Server","m_humanType");
    if(human_type_offset<0||api->GetEnumValue("eHumanType","HUMAN_GOODGUY",&trooper_kind)!=DK2ML_OK)return 2;
    owner_mask_offset=api->GetFieldOffset("Human_Server","m_ownerMask");
    id_offset=api->GetFieldOffset("Entity_Common","m_id");
    game_time_offset=api->GetFieldOffset("GameCommon","m_gameTime");
    waypoints_offset=api->GetFieldOffset("Human_Server","m_waypoints");
    index_offset=api->GetFieldOffset("Waypoints","m_iCurrentIndex");
    points_offset=api->GetFieldOffset("Waypoints","m_vPoints");
    list_offset=api->GetFieldOffset("List<Vector3>","m_list");
    count_offset=api->GetFieldOffset("List<Vector3>","m_elements");
    health_offset=api->GetFieldOffset("Entity_Common","m_health");
    origin_offset=api->GetFieldOffset("Entity_Common","m_origin");
    if(!target||health_offset<0||origin_offset<0||api->GetTypeSize("Vector3")!=sizeof(Position))return 2;
    if(owner_mask_offset<0||!server_slot||!imgui_begin||!imgui_end||!imgui_text||id_offset<0||
       waypoints_offset<0||index_offset<0||points_offset<0||list_offset<0||count_offset<0||game_time_offset<0)return 2;
    int64_t data_type;
    if(!imgui_checkbox||!imgui_slider||api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&data_type)!=DK2ML_OK)return 2;
    slider_type=(int)data_type;
    const char *flags[]={"ImGuiWindowFlags_NoDecoration","ImGuiWindowFlags_AlwaysAutoResize",
        "ImGuiWindowFlags_NoSavedSettings","ImGuiWindowFlags_NoInputs",
        "ImGuiWindowFlags_NoFocusOnAppearing","ImGuiWindowFlags_NoBringToFrontOnFocus"};
    for(unsigned i=0;i<sizeof flags/sizeof flags[0];i++) {
        int64_t value;if(api->GetEnumValue("ImGuiWindowFlags_",flags[i],&value)!=DK2ML_OK)return 2;
        notice_flags|=(int)value;
    }
    if(!phase_native_init()){
        api->Log("Solid Characters: native phasing guard or hook installation failed.");
        return 2;
    }
    const wchar_t *dir=api->GetConfigDir();
    if(dir&&dir[0]&&wcslen(dir)+wcslen(L"settings.ini")<MAX_PATH) {
        wcscpy(settings,dir);wcscat(settings,L"settings.ini");
        wchar_t radius_text[64];
        GetPrivateProfileStringW(L"SolidCharacters",L"RadiusMeters",L"0.25",radius_text,64,settings);
        wchar_t *radius_end;double radius_value=wcstod(radius_text,&radius_end);
        character_radius=valid_radius(radius_end==radius_text?.25f:(float)radius_value);
        wchar_t core_text[64];
        GetPrivateProfileStringW(L"SolidCharacters",L"FriendlyCoreRadiusMeters",L"0.10",core_text,64,settings);
        wchar_t *core_end;double core_value=wcstod(core_text,&core_end);
        friendly_core_radius=phase_core(core_end==core_text?.10f:(float)core_value,character_radius);
        phasing_speed=phase_speed_percent((float)GetPrivateProfileIntW(L"SolidCharacters",L"PhasingSpeedPercent",50,settings));
        protect_engaging=GetPrivateProfileIntW(L"SolidCharacters",L"ProtectEngagingFriendlies",1,settings)!=0;
        leader_priority=GetPrivateProfileIntW(L"SolidCharacters",L"LeaderPriority",1,settings)!=0;
        enabled=GetPrivateProfileIntW(L"SolidCharacters",L"Enabled",1,settings)!=0;
        escape=GetPrivateProfileIntW(L"SolidCharacters",L"AllowSeparation",1,settings)!=0;
    }
    gt_hotkey_init(&solid_hotkey,settings,L"SolidCharacters",L"ToggleKey",L"ToggleModifiers");
    DK2ML_Option option={0};option.structSize=sizeof option;
    option.type=DK2ML_OPTION_HEADER;option.label="Solid Characters";
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    if(api->PublishInterface("Rake5000.Settings.SolidCharacters",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 3;
    if(api->PublishInterface("Rake5000.SolidCharacters.Spacing",1,&solid_spacing_api)!=DK2ML_OK)
        api->Log("Solid Characters: spacing interface unavailable.");
    option.type=DK2ML_OPTION_BOOL;option.label="Solid Characters";
    option.tooltip="Reduce unrealistic character overlap while allowing characters to squeeze past each other.";
    option.value=&enabled;option.onChange=changed;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.label="Leader priority through turns";option.tooltip="Give leading troopers movement priority so teammates following behind do not obstruct them when moving around corners.";option.value=&leader_priority;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    option.label="Allow characters to move apart";
    option.tooltip="Allow overlapping characters to move apart to prevent them from getting stuck.";
    option.value=&escape;
    if(api->AddOption(&option)!=DK2ML_OK)return 3;
    {
        option.type=DK2ML_OPTION_FLOAT;option.label="Slow phasing radius";
        option.tooltip="Determines how close characters can get before slowing down to squeeze past each other.";
        option.value=&character_radius;option.min=radius_min;option.max=radius_max;option.format="%.2f m";
        if(api->AddOption(&option)!=DK2ML_OK)return 3;
        option.label="Friendly solid core radius";option.tooltip="Keep friendlies from moving through each other's core. Two moving troopers can pass at half squeeze speed. Set to 0 to remove the core; engagement protection is separate.";
        option.value=&friendly_core_radius;option.min=core_min;option.max=radius_max;
        if(api->AddOption(&option)!=DK2ML_OK)return 3;
        option.label="Phasing movement speed";option.tooltip="Percentage of relative movement speed while squeezing past another character. Characters moving together retain their shared movement speed.";
        option.value=&phasing_speed;option.min=phase_min;option.max=phase_max;option.format="%.0f%%";
        if(api->AddOption(&option)!=DK2ML_OK)return 3;
        option.type=DK2ML_OPTION_BOOL;option.label="Prevent squeezing during engagement (except retreating)";
        option.tooltip="Keep friendlies from interfering with shots while allowing them to squeeze past when moving away from the target.";
        option.value=&protect_engaging;
        if(api->AddOption(&option)!=DK2ML_OK)return 3;
    }
    if(!gt_hotkey_add_options(api,&solid_hotkey,"Solid Characters toggle key","Solid Characters modifiers"))return 3;
    if(api->CreateSafeHook(target,collision_pre,NULL,NULL)!=DK2ML_OK||api->EnableHook(target)!=DK2ML_OK)return 4;
    if(api->Subscribe(DK2ML_EVENT_FRAME,frame,NULL)!=DK2ML_OK)return 4;
    changed(NULL,NULL);
    return 0;
}
