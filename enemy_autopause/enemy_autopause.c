#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdbool.h>
#include <stdio.h>
#include <mmsystem.h>
#include "sdk/include/dk2ml.h"
#include "contact.h"
#include "feedback.h"
#include "contact_framing.h"
#include "contact_settings.h"
#include "native_camera_framing.h"
#include "resume_guard.h"
#include "../gameplay_tweaks/hotkeys.h"
#include "sdk/include/rake_settings_api.h"
#include "sdk/include/rake_settings_heading.h"

DK2ML_PLUGIN_MANIFEST(3, "Pause On Contact", "0.4.4", "Rake5000", "", 112);
static ResumeGuard resume_guard;
static const float resume_lockout_min=0.0f,resume_lockout_max=CONTACT_DELAY_MAX,resume_lockout_default=CONTACT_DELAY_DEFAULT;
static float resume_lockout_seconds=CONTACT_DELAY_DEFAULT;
static int64_t pause_command,resume_command;
static const DK2ML_API *api;
static bool enabled=true, baseline=true;
static GT_Hotkey pause_hotkey={.key='P',.modifiers=GT_CTRL,.default_key='P',.default_modifiers=GT_CTRL};
static GT_Hotkey wait_hotkey={.key='P',.modifiers=GT_CTRL|GT_SHIFT,.default_key='P',.default_modifiers=GT_CTRL|GT_SHIFT};
static GT_Hotkey clear_hotkey={.default_key='V',.default_modifiers=GT_ALT};
static GT_Hotkey clear_gocodes_hotkey={.default_key='V',.default_modifiers=GT_SHIFT|GT_ALT};
static bool pie_aim_diagnostics=false;
static const char pie_aim_label[]="Pie aim diagnostics (restart required)";
static bool sound_enabled=true,text_enabled=CONTACT_TEXT_DEFAULT,pan_enabled=true,wait_enabled=true;
static bool coord_enabled=true;
static bool auto_zoom_out=true;
static int framing_mode=CONTACT_FRAMING_DEFAULT;
static const char *framing_names[]={"Minimum movement","Balanced","Enemy-biased","Enemy-focused","Enemy only"};
static bool old_toc_warning;
static float coord_radius=CONTACT_RADIUS_DEFAULT,coord_extra=CONTACT_TRAVEL_DEFAULT;
static float coord_teammate_m=CONTACT_TRAVEL_DEFAULT;
static int coord_code=CONTACT_CODE_DEFAULT;
static const char *coord_names[]={"Alpha","Bravo","Charlie","Delta"};
static bool (*imgui_slider)(const char *,int,void *,const void *,const void *,const char *,int);
static bool (*imgui_combo_legacy)(const char *,int *,bool (*)(void *,int,const char **),void *,int,int);
static bool (*imgui_combo_array)(const char *,int *,const char *const *,int,int);
static int64_t coord_float_type,coord_int_type=-1,coord_no_input;
static int coord_radius_ticks=30,coord_extra_ticks=3,coord_teammate_ticks=3;
static unsigned char chime[CONTACT_SOUND_BYTES];
static unsigned char denied_sound[DENIED_SOUND_BYTES];
static bool denial_played;
static BOOL (WINAPI *sound_player)(LPCWSTR,HMODULE,DWORD)=PlaySoundW;
static char notification[128];
static bool notification_is_contact;
static wchar_t settings[MAX_PATH];
static Contact contacts[4096];
static void *last_client;
static int32_t last_time=-1;
static ULONGLONG notification_until;
static void **server_slot;
static void *human_list;
static void (*toggle_pause)(void);
static bool (*is_paused)(void *);
static void (*move_to_point)(void *,const ContactPoint *);
static bool (*imgui_begin)(const char *,bool *,int);
static bool (*imgui_checkbox)(const char *,bool *);
#include "notice_position_115.h"
static bool notice_center_115;
static void **imgui_context;
static int off_current_window,off_window_size;
static void (*imgui_set_position)(void *,const NoticeVec *,int);
static void (*imgui_end)(void);
static void (*imgui_text)(const char *,...);
static int off_time,off_template,off_health,off_id,off_hidden,off_surrendered;
static int off_human_type,off_head,off_next,off_owner;
static int off_origin,off_camera,off_eye,off_view;
static int off_projection,off_near_plane,off_bounds,off_beauty,off_freelook;
static bool native_frame_supported;
static int off_base_pos,off_min_height,off_pitch_at_max,off_beauty_angles;
static StockRotation native_stock_rotation;
#ifdef GAMEPLAY_SUITE_BUILD
static StockRotation115 native_stock_rotation_115;
static void rotate_stock_115(float *matrix,const float *angles) {
    stock_rotation_115(native_stock_rotation_115,matrix,angles);
}
#endif
static int64_t running,badguy,notice_flags;

#define AT(T,p,o) (*(T *)((unsigned char *)(p)+(o)))
#include "auto_wait_native.h"
#include "clear_holds_native.h"
#include "wait_aim_handoff.h"
#include "wait_facing_trace.h"
#include "partial_spotter_native.h"

static void reset(void) {
    partial_reset();
    wait_pie_reset();
    wait_facing_reset();
    if(clear_holds_ready)clear_holds_reset();
    wait_count=0;
    denial_played=false;
    resume_guard=(ResumeGuard){0};
    memset(contacts,0,sizeof contacts);
    last_time=-1; baseline=true;
    if(notification_is_contact)notification_until=0;
}
static void normalize_contact_settings(void) {
    coord_radius=contact_tenths(coord_radius,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX,CONTACT_RADIUS_DEFAULT);
    coord_extra=contact_tenths(coord_extra,CONTACT_SPOTTER_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT);
    coord_teammate_m=contact_tenths(coord_teammate_m,CONTACT_TEAMMATE_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT);
    coord_radius_ticks=contact_distance_ticks(coord_radius,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX,CONTACT_RADIUS_DEFAULT);
    coord_extra_ticks=contact_distance_ticks(coord_extra,CONTACT_SPOTTER_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT);
    coord_teammate_ticks=contact_distance_ticks(coord_teammate_m,CONTACT_TEAMMATE_MIN,CONTACT_TRAVEL_MAX,CONTACT_TRAVEL_DEFAULT);
    resume_lockout_seconds=fmaxf(resume_lockout_min,fminf(resume_lockout_max,resume_lockout_seconds));
}
static void save(void) {
    normalize_contact_settings();
    const wchar_t *keys[]={L"Enabled",L"ContactSound",L"ContactText",L"PanCamera",L"WaitForClear",L"Coordination",L"KeepSpotterInFrame",L"AutoZoomOut",L"PieAimDiagnostics"};
    bool values[]={enabled,sound_enabled,text_enabled,pan_enabled,wait_enabled,coord_enabled,framing_mode!=FRAME_ENEMY_ONLY,auto_zoom_out,pie_aim_diagnostics};
    bool ok=settings[0]!=0;
    for(unsigned i=0;i<sizeof values/sizeof values[0] && settings[0];i++)
        if(!WritePrivateProfileStringW(L"AutoPause",keys[i],values[i]?L"1":L"0",settings))ok=false;
    if(settings[0]) {
        wchar_t value[40];
        swprintf(value,40,L"%d",framing_mode);ok=WritePrivateProfileStringW(L"AutoPause",L"CameraFramingMode",value,settings)&&ok;
        swprintf(value,40,L"%.3f",resume_lockout_seconds);ok=WritePrivateProfileStringW(L"AutoPause",L"ResumeLockoutSeconds",value,settings)&&ok;
        swprintf(value,40,L"%.3f",coord_radius);ok=WritePrivateProfileStringW(L"AutoPause",L"CoordinationRadius",value,settings)&&ok;
        swprintf(value,40,L"%.3f",coord_extra);ok=WritePrivateProfileStringW(L"AutoPause",L"CoordinationExtra",value,settings)&&ok;
        // Keep the existing centimeters key compatible with older builds.
        swprintf(value,40,L"%.3f",coord_teammate_m*100.0f);ok=WritePrivateProfileStringW(L"AutoPause",L"CoordinationTeammateTravelCm",value,settings)&&ok;
        swprintf(value,40,L"%d",coord_code);ok=WritePrivateProfileStringW(L"AutoPause",L"CoordinationCode",value,settings)&&ok;
    }
    if(!ok)
        api->Log("Could not save auto-pause setting");
}
static void changed(const DK2ML_Option *option,void *user);
static void wait_changed(void) {
    if(!wait_enabled)wait_count=0;
    save();notification_until=GetTickCount64()+2000;notification_is_contact=false;
    snprintf(notification,sizeof notification,"Automatic Wait for clear: %s",wait_enabled?"ON":"OFF");
    api->Log("Automatic Wait for clear: %s",wait_enabled?"ON":"OFF");
}
static bool coordination_item(void *data,int index,const char **out) {
    (void)data;if(index<0 || index>=4)return false;*out=coord_names[index];return true;
}
static bool framing_item(void *data,int index,const char **out){
    (void)data;if(index<0||index>=FRAME_MODE_COUNT)return false;*out=framing_names[index];return true;
}
static float coordination_read(const wchar_t *key,float fallback,float low,float high) {
    wchar_t value[40];GetPrivateProfileStringW(L"AutoPause",key,L"",value,40,settings);
    if(!value[0])return fallback;
    wchar_t *end;float result=wcstof(value,&end);
    return end==value || *end || !isfinite(result)?fallback:fmaxf(low,fminf(high,result));
}
static void distance_ticks_changed(const DK2ML_Option *option,void *user) {
    (void)option;(void)user;
    coord_radius=contact_distance_metres(coord_radius_ticks,5,300);
    coord_extra=contact_distance_metres(coord_extra_ticks,1,10);
    coord_teammate_m=contact_distance_metres(coord_teammate_ticks,0,10);
    save();
}
static void draw_distance(const char *label,int *ticks,int min,int max,float *metres) {
    if(coord_int_type<0){
        float low=min/10.0f,high=max/10.0f;
        if(imgui_slider(label,(int)coord_float_type,metres,&low,&high,"%.1f m",0))save();
        return;
    }
    // A literal format displays metres for an integer slider. Disable text
    // entry for that format; older ImGui versions display integer dm instead.
    char format[32];
    if(coord_no_input)snprintf(format,sizeof format,"%d.%d m",*ticks/10,*ticks%10);
    else snprintf(format,sizeof format,"%%d dm");
    if(imgui_slider(label,(int)coord_int_type,ticks,&min,&max,format,(int)coord_no_input))
        distance_ticks_changed(NULL,NULL);
}
static void draw_module_settings(void) {
    r5k_settings_heading(api,imgui_text,"Contact response",false);
    if(imgui_checkbox("Auto-pause on enemy contact###contact_enabled",&enabled))changed(NULL,NULL);
    gt_draw_binding_at(&pause_hotkey,"Toggle Pause On Contact","gt_contact_binding",20.0f);
    if(imgui_slider("Unpause delay",(int)coord_float_type,&resume_lockout_seconds,&resume_lockout_min,&resume_lockout_max,"%.1f s",0))save();
    if(imgui_checkbox("Play sounds",&sound_enabled))save();
    if(imgui_checkbox("Show contact text notification",&text_enabled))save();
    if(imgui_checkbox("Pan camera to spotted enemy",&pan_enabled))save();
    if(pan_enabled){
        bool mode_changed=imgui_combo_array
            ? imgui_combo_array("Camera framing mode",&framing_mode,framing_names,FRAME_MODE_COUNT,-1)
            : imgui_combo_legacy("Camera framing mode",&framing_mode,framing_item,NULL,FRAME_MODE_COUNT,-1);
        if(mode_changed)save();
        if(framing_mode!=FRAME_ENEMY_ONLY && imgui_checkbox("Allow automatic zoom out",&auto_zoom_out))save();
    }
    r5k_settings_heading(api,imgui_text,"Automatic holds",false);
    if(imgui_checkbox("Place Wait for clear###contact_wait",&wait_enabled))wait_changed();
    gt_draw_binding_at(&wait_hotkey,"Toggle automatic Wait for clear","gt_wait_binding",20.0f);
    if(clear_holds_ready) {
        gt_draw_binding_at(&clear_hotkey,"Clear automatic Wait for Clear and go-codes","gt_clear_holds_binding",20.0f);
        gt_draw_binding_at(&clear_gocodes_hotkey,"Clear automatic go-codes only","gt_clear_gocodes_binding",20.0f);
    }
    r5k_settings_heading(api,imgui_text,"Teammate coordination",false);
    if(imgui_checkbox("Coordinate nearby teammates with go codes",&coord_enabled))save();
    draw_distance("Nearby teammate radius",&coord_radius_ticks,5,300,&coord_radius);
    const char *coordination_label="Coordination go code";
    bool code_changed=imgui_combo_array
        ? imgui_combo_array(coordination_label,&coord_code,coord_names,4,-1)
        : imgui_combo_legacy(coordination_label,&coord_code,coordination_item,NULL,4,-1);
    if(code_changed)save();
    draw_distance("Spotter travel beyond Wait for clear",&coord_extra_ticks,1,10,&coord_extra);
    draw_distance("Nearby teammate travel distance",&coord_teammate_ticks,0,10,&coord_teammate_m);
    if(api->GetGameVersion()==115) {
        r5k_settings_heading(api,imgui_text,"Diagnostics",false);
        if(imgui_checkbox(pie_aim_label,&pie_aim_diagnostics))save();
    }
}
static void reset_module_settings(void){
 enabled=sound_enabled=pan_enabled=wait_enabled=coord_enabled=auto_zoom_out=true;
 pie_aim_diagnostics=false;
 text_enabled=CONTACT_TEXT_DEFAULT;
 gt_hotkey_reset(&pause_hotkey);gt_hotkey_reset(&wait_hotkey);
 if(clear_holds_ready){gt_hotkey_reset(&clear_hotkey);gt_hotkey_reset(&clear_gocodes_hotkey);}
 framing_mode=CONTACT_FRAMING_DEFAULT;
 resume_lockout_seconds=resume_lockout_default;
 coord_radius=CONTACT_RADIUS_DEFAULT;coord_extra=coord_teammate_m=CONTACT_TRAVEL_DEFAULT;coord_code=CONTACT_CODE_DEFAULT;
 changed(NULL,NULL);
}
static const R5K_ResettableSettingsModule settings_module={
 {sizeof(R5K_ResettableSettingsModule),"Pause On Contact",draw_module_settings},reset_module_settings
};
static void changed(const DK2ML_Option *option,void *user) {
    (void)user;
    if(option && option->value==&wait_enabled){wait_changed();return;}
    save();
    if(!option || option->value==&enabled) {
        if(!enabled)resume_guard=(ResumeGuard){0};
        baseline=true; notification_until=GetTickCount64()+2000;notification_is_contact=false;
        snprintf(notification,sizeof notification,"Pause On Contact: %s",enabled?"ON":"OFF");
        api->Log("Pause On Contact: %s",enabled?"ON":"OFF");
    }
}
static bool camera_points(void *client,ContactPoint enemy,ContactPoint *target,ContactPoint *ground) {
    unsigned char *camera=(unsigned char *)client+off_camera;
    ContactPoint eye=AT(ContactPoint,camera,off_eye),back;
    // Matrix is four Vector4 columns; column 2 is the camera's back axis.
    memcpy(&back,camera+off_view+8*sizeof(float),sizeof back);
    return contact_camera_target(enemy,eye,back,target,ground);
}
/* These fields are independently bound and cross-checked against the
 * existing TOC 114-B native layout. Unsupported layouts retain legacy pan. */
static void init_native_framing(void){
#ifdef GAMEPLAY_SUITE_BUILD
    bool v115=gameplay_is_115(api);
    if(!v115&&!gameplay_is_114_b(api))return;
    off_projection=api->GetFieldOffset("Camera","m_matProjection");
    off_near_plane=api->GetFieldOffset("Camera","m_nearPlane");
    off_bounds=api->GetFieldOffset("Camera","m_bounds");
    off_beauty=api->GetFieldOffset("Camera","m_beautyMode");
    off_freelook=api->GetFieldOffset("GameClient","m_freelook");
    off_base_pos=api->GetFieldOffset("Camera","m_pos");
    off_min_height=api->GetFieldOffset("Camera","m_minHeight");
    off_pitch_at_max=api->GetFieldOffset("Camera","m_pitchAngleAtMaxZoom");
    off_beauty_angles=api->GetFieldOffset("Camera","m_beautyAngles");
    /* Exact 114-B PDB and disassembly: Matrix::ToRotation is pure matrix
       construction. The native camera calls it before its view multiplication. */
    uintptr_t image=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-(v115?0x19ed10:0x187f60);
    void *rotation=api->ResolveSymbol(v115?"?ToRotation@Matrix@@QEAAXMMM@Z":"?ToRotation@Matrix@@QEAAXQEBM@Z");
    static const unsigned char head[]={0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x57,0x48,0x81,0xec,0x80,0x00,0x00,0x00};
    static const unsigned char head115[]={0x40,0x53,0x48,0x81,0xec,0x80,0,0,0,0x0f,0x29,0x74,0x24,0x70,0x48,0x8b,0xd9};
    unsigned char actual_head[sizeof head115];SIZE_T got=0;
    size_t head_size=v115?sizeof head115:sizeof head;
    bool rotation_ok=(uintptr_t)rotation==image+(v115?0x256a20:0x233ec0)&&
        ReadProcessMemory(GetCurrentProcess(),rotation,actual_head,head_size,&got)&&
        got==head_size&&!memcmp(actual_head,v115?head115:head,head_size);
    native_stock_rotation_115=v115&&rotation_ok?(StockRotation115)rotation:NULL;
    native_stock_rotation=rotation_ok?(v115?rotate_stock_115:(StockRotation)rotation):NULL;
    native_frame_supported=api->GetTypeSize("Camera")==376&&off_camera==0x107294&&
        off_view==48&&off_eye==24&&off_projection==180&&off_bounds==120&&
        off_beauty==252&&off_freelook==0x107594&&
        off_near_plane==148&&off_base_pos==12&&off_min_height==112&&
        off_pitch_at_max==116&&off_beauty_angles==256&&rotation_ok&&
        (uintptr_t)move_to_point==image+(v115?0x1b91b0:0x1a1aa0)&&
        api->GetFieldOffset("GameClient::sFreelook","bEnabled")==0;
    api->Log("Pause On Contact: native adaptive framing %s",native_frame_supported?"ready":"unavailable; legacy pan retained");
#endif
}
static FramePoint native_point(ContactPoint p){return (FramePoint){p.x,p.y,p.z};}
static bool native_frame_model(void *client,StockFrame *s){
    if(!native_frame_supported)return false;
    unsigned char *camera=(unsigned char *)client+off_camera;
    if(AT(unsigned char,client,off_freelook))return false;
    /* Beauty mode is the normal stock zoom-linked camera tilt, not freelook. */
    float view[16],projection[16];memcpy(view,camera+off_view,sizeof view);
    memcpy(projection,camera+off_projection,sizeof projection);
    FrameCamera rendered;
    if(!frame_from_view(view,projection,AT(float,camera,off_near_plane),0,&rendered))
        return false;
    ContactPoint actual=AT(ContactPoint,camera,off_eye);
    if(!frame_finite(native_point(actual))||fabs(rendered.eye.x-actual.x)>.05||
       fabs(rendered.eye.y-actual.y)>.05||fabs(rendered.eye.z-actual.z)>.05)
        return false;
    *s=(StockFrame){0};
    s->lo=native_point(AT(ContactPoint,camera,off_bounds));
    s->hi=native_point(AT(ContactPoint,camera,off_bounds+12));
    s->min_height=AT(float,camera,off_min_height);
    s->pitch_at_max_zoom=AT(float,camera,off_pitch_at_max);
    s->beauty=AT(unsigned char,camera,off_beauty)!=0;
    s->beauty_angles=native_point(AT(ContactPoint,camera,off_beauty_angles));
    s->rotation=native_stock_rotation;
    if(!stock_frame_prepare(s,&rendered,native_point(AT(ContactPoint,camera,off_base_pos))))
        return false;
    return true;
}
static bool native_frame_contact(void *client,ContactPoint enemy,ContactPoint spotter){
    StockFrame s;
    if(!native_frame_model(client,&s))return false;
    FramePoint result;bool both;
    if(!stock_frame_contact(&s,native_point(enemy),native_point(spotter),auto_zoom_out,framing_mode,&result,&both))
        return false;
    double dx=result.x-s.base.eye.x,dz=result.z-s.base.eye.z,extra=result.y-s.base.eye.y;
    if(fabs(dx)+fabs(dz)+fabs(extra)<.00001)return true;
    static ContactPoint target;
    target=(ContactPoint){(float)result.x,(float)result.y,(float)result.z};
    if(!frame_finite(native_point(target)))return false;
    /* Queue the native base position. The game owns movement, collision,
       zoom-dependent beauty rotation and smoothing. */
    move_to_point((unsigned char *)client+off_camera,&target);
    return true;
}
static bool native_legacy_focus(void *client,ContactPoint enemy){
    StockFrame s;FramePoint result;
    if(!native_frame_model(client,&s)||!stock_frame_enemy_only(&s,native_point(enemy),&result))return false;
    static ContactPoint target;
    target=(ContactPoint){(float)result.x,(float)result.y,(float)result.z};
    if(!frame_finite(native_point(target)))return false;
    move_to_point((unsigned char *)client+off_camera,&target);
    return true;
}
static void pan_to_contact(void *client,ContactPoint enemy,const ContactPoint *spotter) {
    HMODULE toc=GetModuleHandleW(L"Rake5000RTSCamera.dll");
    if(!toc)toc=GetModuleHandleW(L"DK2RTSCamera.addon64");
    if(toc) {
        if(framing_mode!=FRAME_ENEMY_ONLY&&spotter){
            bool (*frame_mode)(float,float,float,float,float,float,bool,int)=(void*)GetProcAddress(toc,"DK2RTSCamera_FrameContactMode");
            if(frame_mode){
                bool handled=frame_mode(enemy.x,enemy.y,enemy.z,spotter->x,spotter->y,spotter->z,auto_zoom_out,framing_mode);
                if(handled)return;
            }else{
                bool (*frame)(float,float,float,float,float,float,bool)=(void*)GetProcAddress(toc,"DK2RTSCamera_FrameContact");
                if(frame&&frame(enemy.x,enemy.y,enemy.z,spotter->x,spotter->y,spotter->z,auto_zoom_out)){
                    if(framing_mode!=FRAME_MINIMUM&&!old_toc_warning){
                        old_toc_warning=true;
                        api->Log("Pause On Contact: older Tactical Orbit Camera supports minimum movement only; update TOC for framing modes.");
                    }
                    return;
                }
            }
        }
        bool (*pan)(float,float)=(bool (*)(float,float))GetProcAddress(toc,"DK2RTSCamera_PanToContact");
        if(!pan) {
            api->Log("Camera pan unavailable: compatible Tactical Orbit Camera integration is required");
            return;
        }
        bool handled=pan(enemy.x,enemy.z);
        if(handled)return;
        // TOC is inactive or failed to initialize. Use the native camera.
    }
    if(framing_mode!=FRAME_ENEMY_ONLY&&spotter&&native_frame_contact(client,enemy,*spotter))return;
    if(native_frame_supported&&native_legacy_focus(client,enemy))return;
    static ContactPoint target;
    ContactPoint ground;
    if(camera_points(client,enemy,&target,&ground)){
        move_to_point((unsigned char *)client+off_camera,&target);
    }
}
// Net_OnClientCommand(this, sClient&, eClientCommand, uint32, const BitPacker&).
// Safe hooks preserve the game's live registers. Filter by local server and
// command; movement, planning, camera input and unrelated commands pass through.
static int command_pre(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *server=(void *)(uintptr_t)DK2ML_Arg(regs,0);
    int32_t command=(int32_t)DK2ML_Arg(regs,2);
    bool ours=enabled && server && server==*server_slot;
    regs->scratch[0]=ours?(uintptr_t)server:0;
    regs->scratch[1]=(uint32_t)command;
    if(ours && command==resume_command &&
       resume_guard_blocks(&resume_guard,(uintptr_t)server,GetTickCount64())) {
        if(!denial_played) {
            denial_played=true;
            if(sound_enabled)sound_player((LPCWSTR)denied_sound,NULL,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
        }
        return DK2ML_SKIP_ORIGINAL; // Discard it: never replay a blocked input later.
    }
    return DK2ML_CALL_ORIGINAL;
}
static void command_post(DK2ML_Regs *regs,void *user) {
    (void)user;
    void *server=(void *)(uintptr_t)regs->scratch[0];
    if(server && (int32_t)regs->scratch[1]==pause_command && resume_guard.pending)
        resume_guard_confirm(&resume_guard,(uintptr_t)server,GetTickCount64(),is_paused(server),(uint64_t)(resume_lockout_seconds*1000.0f+0.5f));
}
static void frame(const DK2ML_Event *event,void *user) {
    (void)user;
    bool focused=api->IsGameFocused()!=0;
    bool menu=api->IsGameMenuOpen()!=0;
    bool pause_pressed=gt_hotkey_poll(&pause_hotkey,focused,menu);
    bool wait_pressed=gt_hotkey_poll(&wait_hotkey,focused,menu);
    bool clear_pressed=clear_holds_ready && gt_hotkey_poll(&clear_hotkey,focused,menu);
    bool clear_gocodes_pressed=clear_holds_ready && gt_hotkey_poll(&clear_gocodes_hotkey,focused,menu);
    if(pause_pressed){enabled=!enabled;changed(NULL,NULL);}
    if(wait_pressed){wait_enabled=!wait_enabled;wait_changed();}
    if (focused && GetTickCount64()<notification_until && (!notification_is_contact || text_enabled)) {
        if(notice_center_115) {
            /* Begin consumes NextWindowData even when it returns false.
               Do not consume another window's pending request. */
            if(notice_position_115(imgui_context?*imgui_context:NULL)) {
                bool shown=imgui_begin("Pause On Contact###pause_on_contact_notice",NULL,(int)notice_flags);
                if(shown)imgui_text("%s",notification);
                imgui_end();
            }
        } else {
            bool shown=imgui_begin("Pause On Contact###pause_on_contact_notice",NULL,(int)notice_flags);
            void *context=imgui_set_position&&imgui_context?*imgui_context:NULL;
            void *window=context&&off_current_window>=0&&off_window_size>=0?AT(void *,context,off_current_window):NULL;
            RECT area;
            if(window && GetClientRect(api->GetGameWindow(),&area)) {
                NoticeVec size=AT(NoticeVec,window,off_window_size);
                NoticeVec position={(area.right-area.left-size.x)*0.5f,(area.bottom-area.top-size.y)*0.5f};
                imgui_set_position(window,&position,0);
            }
            if(shown)imgui_text("%s",notification);
            imgui_end();
        }
    }
    void *client=event->gameClient,*server=*server_slot;
    if (!client || api->GetGameState()!=running || api->IsReplaying() || !server) {
        reset(); last_client=client; return;
    }
    // Server simulation time stops while paused and follows the speed changer.
    int32_t now=AT(int32_t,server,off_time);
    if (client!=last_client || now<last_time) reset();
    last_client=client; last_time=now;
    if(clear_pressed) {
        wait_count=0;
        clear_holds_queue(server,false);
    } else if(clear_gocodes_pressed) {
        clear_holds_queue(server,true);
    } else if(enabled && wait_enabled)wait_apply();
    else wait_count=0;
    bool seed=baseline || !enabled;
    bool trigger=false;
    unsigned contact_count=0;
    static uint32_t trigger_ids[4096];unsigned trigger_count=0;
    uint32_t target_id=UINT32_MAX;
    double target_distance=HUGE_VAL;
    ContactPoint chosen={0},ignored,center={0};
    camera_points(client,(ContactPoint){0},&ignored,&center);
    unsigned count=0;
    void *head=AT(void *,human_list,off_head);
    void *node=AT(void *,human_list,off_next);
    while (node && node!=head && count++<12000) {
        void *human=AT(void *,node,off_owner);
        node=AT(void *,node,off_next);
        if (!human) continue;
        void *definition=AT(void *,human,off_template);
        if (!definition || AT(int32_t,definition,off_human_type)!=badguy ||
            !(AT(float,human,off_health)>0) || AT(bool,human,off_surrendered)) continue;
        uint32_t id=AT(uint32_t,human,off_id);
        // Open-addressed table: no assumption about the game's entity ID range.
        unsigned slot=(id*2654435761u)%4096u;
        unsigned probes=0;
        while (contacts[slot].used && contacts[slot].id!=id && ++probes<4096)
            slot=(slot+1)%4096;
        if (probes>=4096) continue;
        bool visible=!AT(bool,human,off_hidden);
        if (contact_update(&contacts[slot],(uintptr_t)human,id,visible,now,seed)) {
            trigger=true;contact_count++;
            if(trigger_count<4096)trigger_ids[trigger_count++]=id;
            ContactPoint position=AT(ContactPoint,human,off_origin);
            double dx=(double)position.x-center.x,dz=(double)position.z-center.z;
            double distance=dx*dx+dz*dz;
            if(isfinite(distance) && (distance<target_distance || (distance==target_distance && id<target_id))) {
                chosen=position;target_distance=distance;target_id=id;
            }
        }
    }
    baseline=false;
    // All contacts are recorded before sending ONE pause command. No repeated
    // toggles from multiple enemies or snapshots arriving while already paused.
    if (enabled && trigger && !is_paused(server) && focused && !api->IsGameMenuOpen()) {
        if(wait_enabled && !clear_pressed)wait_collect(trigger_ids,trigger_count);
        resume_guard_request(&resume_guard,(uintptr_t)server,GetTickCount64());
        denial_played=false;
        toggle_pause();
        if(sound_enabled)sound_player((LPCWSTR)chime,NULL,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
        if(text_enabled) {
            if(contact_count==1)snprintf(notification,sizeof notification,"Enemy spotted - auto-pause");
            else snprintf(notification,sizeof notification,"%u enemies spotted - auto-pause",contact_count);
            notification_is_contact=true;notification_until=GetTickCount64()+3500;
        }
        if(pan_enabled && target_id!=UINT32_MAX){
            ContactPoint spotter;
            uint32_t spotter_id=UINT32_MAX;
            bool found=framing_mode!=FRAME_ENEMY_ONLY&&find_contact_spotter(target_id,chosen,&spotter,&spotter_id);
            if(!found&&framing_mode!=FRAME_ENEMY_ONLY&&partial_find_spotter(server,target_id,&spotter,&spotter_id)){
                found=true;
            }
            pan_to_contact(client,chosen,found?&spotter:NULL);
        }
    }
    int cleared=clear_holds_ready?clear_holds_confirm(server):0;
    if(cleared) {
        snprintf(notification,sizeof notification,"%s",cleared==2?"Automatic go-codes cleared":"Automatic Wait for Clear and go-codes cleared");
        notification_is_contact=false;
        notification_until=GetTickCount64()+2000;
    }
}
static void map_loaded(const DK2ML_Event *event,void *user) {
    (void)event;(void)user;reset();
}
static bool field(int *out,const char *type,const char *name) {
    *out=api->GetFieldOffset(type,name);return *out>=0;
}
static bool enumeration(int64_t *out,const char *type,const char *name) {
    return api->GetEnumValue(type,name,out)==DK2ML_OK;
}
DK2ML_EXPORT int DK2ML_PluginInit(const DK2ML_API *loader,const DK2ML_PluginInfo *info) {
    (void)info;api=loader;
    if (api->apiVersion<3) return 1;
    server_slot=api->ResolveSymbol("g_pGameServer");
    human_list=api->ResolveSymbol("Human_Client::typeList");
    toggle_pause=(void (*)(void))api->ResolveSymbol("GameClient::TogglePlayPause");
    is_paused=(bool (*)(void *))api->ResolveSymbol("GameServer::IsGamePaused");
    move_to_point=(void (*)(void *,const ContactPoint *))api->ResolveSymbol("Camera::MoveToPoint_Add");
    imgui_begin=(bool (*)(const char *,bool *,int))api->ResolveSymbol("ImGui::Begin");
    imgui_checkbox=(bool (*)(const char *,bool *))api->ResolveSymbol("ImGui::Checkbox");
    imgui_slider=(void *)api->ResolveSymbol("ImGui::SliderScalar");
    bool modern=api->GetGameVersion()>=113;
    imgui_combo_array=modern?(void *)api->ResolveSymbol("?Combo@ImGui@@YA_NPEBDPEAHQEBQEBDHH@Z"):NULL;
    imgui_combo_legacy=modern?NULL:(void *)api->ResolveSymbol("ImGui::Combo");
    /* 114-B retains the callback overload; verify exact mapped identity and
       the observed entry before using its undecorated name. */
#ifdef GAMEPLAY_SUITE_BUILD
    if(gameplay_is_114_b(api)) {
        uintptr_t base=(uintptr_t)api->ResolveSymbol("GameClient::UpdateCamera")-0x187f60;
        void *combo=api->ResolveSymbol("ImGui::Combo");
        static const unsigned char head[]={0x48,0x89,0x5c,0x24,0x20,0x55,0x57,0x41,0x54,0x41,0x55,0x41,0x56};
        unsigned char actual[sizeof head]; SIZE_T count=0;
        if((uintptr_t)combo!=base+0x3161b0 ||
           !ReadProcessMemory(GetCurrentProcess(),combo,actual,sizeof actual,&count) ||
           count!=sizeof actual || memcmp(actual,head,sizeof head))return 2;
        imgui_combo_array=NULL;
        imgui_combo_legacy=(void*)combo;
    }
#endif
    if(!imgui_slider || (!imgui_combo_array&&!imgui_combo_legacy) ||
       api->GetEnumValue("ImGuiDataType_","ImGuiDataType_Float",&coord_float_type)!=DK2ML_OK)return 2;
    if(api->GetEnumValue("ImGuiDataType_","ImGuiDataType_S32",&coord_int_type)!=DK2ML_OK){
        coord_int_type=-1;
        api->Log("Pause On Contact: integer slider type unavailable; using rounded float distance controls.");
    }
    if(api->GetEnumValue("ImGuiSliderFlags_","ImGuiSliderFlags_NoInput",&coord_no_input)!=DK2ML_OK)
        coord_no_input=0;
    imgui_context=api->ResolveSymbol("GImGui");
    imgui_set_position=NULL;
#ifdef GAMEPLAY_SUITE_BUILD
    notice_center_115=imgui_context && gameplay_is_115(api);
#endif
    if(api->GetGameVersion()!=115) {
        imgui_set_position=(void (*)(void *,const NoticeVec *,int))api->ResolveSymbol("ImGui::SetWindowPos");
        off_current_window=api->GetFieldOffset("ImGuiContext","CurrentWindow");
        off_window_size=api->GetFieldOffset("ImGuiWindow","Size");
        if(!imgui_context || !imgui_set_position || off_current_window<0 || off_window_size<0)return 2;
    } else if(notice_center_115) {
        api->Log("Pause On Contact: DK2 1.15 native notification centering ready.");
    } else {
        api->Log("Pause On Contact: native notification centering unavailable; default ImGui placement retained.");
    }
    imgui_end=(void (*)(void))api->ResolveSymbol("ImGui::End");
    imgui_text=(void (*)(const char *,...))api->ResolveSymbol("ImGui::Text");
    if (!server_slot || !human_list || !toggle_pause || !is_paused || !move_to_point || !imgui_begin || !imgui_checkbox || !imgui_end || !imgui_text) return 2;
    if (!field(&off_time,"GameCommon","m_gameTime") ||
        !field(&off_template,"Entity_Common","m_pTemplate") ||
        !field(&off_health,"Entity_Common","m_health") ||
        !field(&off_id,"Entity_Common","m_id") ||
        !field(&off_hidden,"Entity_Client","m_bHiddenInFOW") ||
        !field(&off_surrendered,"Human_Client","m_isSurrendered") ||
        !field(&off_human_type,"Human_Template","type") ||
        !field(&off_head,"LinkedList<Human_Client>","head") ||
        !field(&off_next,"LinkedList<Human_Client>","next") ||
        !field(&off_owner,"LinkedList<Human_Client>","owner") ||
        !field(&off_origin,"Entity_Common","m_origin") ||
        !field(&off_camera,"GameClient","m_camera") ||
        !field(&off_eye,"Camera","m_actualPos") ||
        !field(&off_view,"Camera","m_matView")) return 3;
    if(!wait_init())return 8;
    if(api->GetTypeSize("Vector3")!=sizeof(ContactPoint) || api->GetTypeSize("Matrix")!=16*sizeof(float))return 3;
    init_native_framing();
    if (!enumeration(&running,"GameClient::eCGameState","CGAMESTATE_RUNNING") ||
        !enumeration(&badguy,"eHumanType","HUMAN_BADGUY")) return 4;
    if(!enumeration(&pause_command,"eClientCommand","CCMD_PAUSE_GAME") ||
       !enumeration(&resume_command,"eClientCommand","CCMD_RESUME_GAME"))return 4;
    void *command_target=api->ResolveSymbol("GameServer::Net_OnClientCommand");
    if(!command_target || api->CreateSafeHook(command_target,command_pre,command_post,NULL)!=DK2ML_OK ||
       api->EnableHook(command_target)!=DK2ML_OK)return 7;
    const char *flags[]={"ImGuiWindowFlags_NoDecoration","ImGuiWindowFlags_AlwaysAutoResize",
        "ImGuiWindowFlags_NoSavedSettings","ImGuiWindowFlags_NoInputs",
        "ImGuiWindowFlags_NoFocusOnAppearing","ImGuiWindowFlags_NoBringToFrontOnFocus"};
    for (unsigned i=0;i<sizeof flags/sizeof flags[0];i++) {
        int64_t value;
        if (!enumeration(&value,"ImGuiWindowFlags_",flags[i])) return 5;
        notice_flags|=value;
    }
    pie_aim_diagnostics=false;
    const wchar_t *dir=api->GetConfigDir();
    if (dir && dir[0] && wcslen(dir)+wcslen(L"settings.ini")<MAX_PATH) {
        wcscpy(settings,dir);wcscat(settings,L"settings.ini");
        enabled=GetPrivateProfileIntW(L"AutoPause",L"Enabled",1,settings)!=0;
        resume_lockout_seconds=coordination_read(L"ResumeLockoutSeconds",resume_lockout_default,resume_lockout_min,resume_lockout_max);
        sound_enabled=GetPrivateProfileIntW(L"AutoPause",L"ContactSound",1,settings)!=0;
        text_enabled=GetPrivateProfileIntW(L"AutoPause",L"ContactText",CONTACT_TEXT_DEFAULT,settings)!=0;
        coord_enabled=GetPrivateProfileIntW(L"AutoPause",L"Coordination",1,settings)!=0;
        coord_radius=coordination_read(L"CoordinationRadius",CONTACT_RADIUS_DEFAULT,CONTACT_RADIUS_MIN,CONTACT_RADIUS_MAX);
        coord_teammate_m=coordination_read(L"CoordinationTeammateTravelCm",CONTACT_TRAVEL_DEFAULT*100.0f,CONTACT_TEAMMATE_MIN*100.0f,CONTACT_TRAVEL_MAX*100.0f)/100.0f;
        coord_extra=coordination_read(L"CoordinationExtra",CONTACT_TRAVEL_DEFAULT,CONTACT_SPOTTER_MIN,CONTACT_TRAVEL_MAX);
        coord_code=(int)GetPrivateProfileIntW(L"AutoPause",L"CoordinationCode",CONTACT_CODE_DEFAULT,settings);
        if(coord_code<0 || coord_code>3)coord_code=CONTACT_CODE_DEFAULT;
        wait_enabled=GetPrivateProfileIntW(L"AutoPause",L"WaitForClear",1,settings)!=0;
        pie_aim_diagnostics=GetPrivateProfileIntW(L"AutoPause",L"PieAimDiagnostics",0,settings)==1;
        pan_enabled=GetPrivateProfileIntW(L"AutoPause",L"PanCamera",1,settings)!=0;
        framing_mode=contact_saved_framing((int)GetPrivateProfileIntW(L"AutoPause",L"CameraFramingMode",-1,settings),
            (int)GetPrivateProfileIntW(L"AutoPause",L"KeepSpotterInFrame",-1,settings));
        auto_zoom_out=GetPrivateProfileIntW(L"AutoPause",L"AutoZoomOut",1,settings)!=0;
    }
    else settings[0]=0;
    normalize_contact_settings();
    gt_hotkey_init(&pause_hotkey,settings,L"AutoPause",L"ToggleKey",L"ToggleModifiers");
    gt_hotkey_init(&wait_hotkey,settings,L"AutoPause",L"WaitToggleKey",L"WaitToggleModifiers");
    DK2ML_Option option={0};
    option.structSize=sizeof option;option.type=DK2ML_OPTION_HEADER;
    option.label="Pause On Contact";
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    if(api->PublishInterface("Rake5000.Settings.PauseOnContact",R5K_SETTINGS_API_VERSION,&settings_module)!=DK2ML_OK)return 6;
    option.structSize=sizeof option;option.type=DK2ML_OPTION_BOOL;
    option.label="Auto-pause on enemy contact";
    option.tooltip="Automatically pause when an enemy is spotted or spotted again after being out of squad sight for at least 2 seconds.";
    option.value=&enabled;option.onChange=changed;
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    const char *labels[]={"Play sounds","Show contact text notification","Pan camera to spotted enemy","Allow automatic zoom out","Place Wait for clear"};
    const char *tips[]={"Play an audio alert on enemy contact and a warning when attempting to unpause too early.",
        "Shows a brief enemy-contact message when auto-pause triggers.",
        "Automatically move the camera to show the newly spotted enemy. If several enemies are spotted, prioritize the one closest to the camera center.",
        "Zoom out only as much as necessary to fit the enemy and the spotting trooper on screen.",
        "Automatically place a Wait for clear waypoint to let the spotting trooper engage the enemy before continuing along the planned route."};
    bool *values[]={&sound_enabled,&text_enabled,&pan_enabled,&auto_zoom_out,&wait_enabled};
    for(unsigned i=0;i<sizeof values/sizeof values[0];i++) {
        option.label=labels[i];option.tooltip=tips[i];option.value=values[i];
        if(api->AddOption(&option)!=DK2ML_OK)return 6;
    }
    option.type=DK2ML_OPTION_CHOICE;option.label="Camera framing mode";
    option.tooltip="Choose how strongly the camera prioritizes the enemy over the spotting trooper, from minimal camera movement to centering on the enemy.";
    option.value=&framing_mode;option.choices=framing_names;option.choiceCount=FRAME_MODE_COUNT;
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    option.type=DK2ML_OPTION_BOOL;option.choices=NULL;option.choiceCount=0;
    option.label="Coordinate nearby teammates with go codes";option.tooltip="Coordinate nearby teammates so the squad can regroup and resume its advance together after enemy contact.";option.value=&coord_enabled;
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    if(api->GetGameVersion()==115) {
        option.label=pie_aim_label;
        option.tooltip="Log pie aim during automatic holds to the Modloader log. Restart the game to apply changes.";
        option.value=&pie_aim_diagnostics;
        if(api->AddOption(&option)!=DK2ML_OK)return 6;
    }
    option.type=DK2ML_OPTION_INT;option.label="Nearby teammate radius";option.tooltip="Determines how close teammates must be to the spotting trooper to participate in automatic coordination.";option.value=&coord_radius_ticks;option.min=5;option.max=300;option.format="%d dm";option.onChange=distance_ticks_changed;
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    option.type=DK2ML_OPTION_CHOICE;option.label="Coordination go code";option.tooltip="Go code used to resume automatically coordinated teammates. Also affects manually assigned orders using the same code.";option.value=&coord_code;option.choices=coord_names;option.choiceCount=4;option.format=NULL;option.onChange=changed;
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    option.type=DK2ML_OPTION_INT;option.label="Spotter travel beyond Wait for clear";option.tooltip="How far the spotting trooper advances after clearing the threat before waiting for the squad.";option.value=&coord_extra_ticks;option.min=1;option.max=10;option.format="%d dm";option.choices=NULL;option.choiceCount=0;option.onChange=distance_ticks_changed;
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    option.label="Nearby teammate travel distance";option.tooltip="How far nearby teammates advance along their planned routes before waiting. Set to 0 to hold their current positions.";option.value=&coord_teammate_ticks;option.min=0;option.max=10;option.format="%d dm";
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    option.type=DK2ML_OPTION_FLOAT;option.onChange=changed;
    option.label="Unpause delay";option.tooltip="Prevent accidental unpausing immediately after enemy contact. Set to 0 to disable the delay.";
    option.value=&resume_lockout_seconds;option.min=resume_lockout_min;option.max=resume_lockout_max;option.format="%.1f s";
    if(api->AddOption(&option)!=DK2ML_OK)return 6;
    if(!gt_hotkey_add_options(api,&pause_hotkey,"Pause On Contact toggle key","Pause On Contact modifiers") ||
       !gt_hotkey_add_options(api,&wait_hotkey,"Automatic Wait for clear toggle key","Automatic Wait for clear modifiers"))return 6;
    clear_holds_ready=clear_holds_init();
    wait_aim_init();
    if(pie_aim_diagnostics)wait_facing_init();
    if(clear_holds_ready) {
        gt_hotkey_init(&clear_hotkey,settings,L"AutoPause",L"ClearHoldsKey",L"ClearHoldsModifiers");
        if(!gt_hotkey_add_options(api,&clear_hotkey,"Clear automatic Wait for Clear and go-codes key",
                                 "Automatic hold clear modifiers"))return 6;
        gt_hotkey_init(&clear_gocodes_hotkey,settings,L"AutoPause",L"ClearGoCodesKey",L"ClearGoCodesModifiers");
        if(!gt_hotkey_add_options(api,&clear_gocodes_hotkey,"Clear automatic go-codes only key",
                                 "Automatic go-code clear modifiers"))return 6;
    }
    contact_chime(chime);
    contact_denial_sound(denied_sound);
    if (api->Subscribe(DK2ML_EVENT_FRAME,frame,NULL)!=DK2ML_OK ||
        api->Subscribe(DK2ML_EVENT_MAP_LOADED,map_loaded,NULL)!=DK2ML_OK) return 6;
    partial_spotter_supported=partial_native_init();
    api->Log("Pause On Contact: partial-contact observer binding %s",partial_spotter_supported?"ready":"unavailable; ordinary lookup retained");
    api->Log("Pause On Contact ready v0.4.4 by Rake5000; %.1fs contact resume lockout; auto-pause %s; configurable hotkeys; sound=%d text=%d pan=%d",
             resume_lockout_seconds,enabled?"ON":"OFF",sound_enabled,text_enabled,pan_enabled);
    return 0;
}
