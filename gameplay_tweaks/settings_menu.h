#ifndef RGO_SETTINGS_MENU_H
#define RGO_SETTINGS_MENU_H

#include <commctrl.h>
#include "../enemy_autopause/sdk/include/rake_settings_api.h"

#define RGO_TITLE "Realistic Gameplay Overhaul settings"
#define RGO_MENU_INTERFACE "Rake5000.Settings.StandaloneRGO"

static const DK2ML_API *menu_api;
static bool menu_open, menu_claimed;
static int window_flags, tab_flags, current_page=-1;
static bool (*menu_begin)(const char *,bool *,int);
static void (*menu_end)(void);
static bool (*menu_tabs_begin)(const char *,int);
static void (*menu_tabs_end)(void);
static bool (*menu_tab)(const char *,bool *,int);
static bool (*menu_button)(const char *,const GT_HotkeyVec *);
static void (*menu_same_line)(float,float);
static void (*menu_separator)(void);
static void (*menu_spacing)(void);
static void (*menu_dummy)(const GT_HotkeyVec *);
static void **menu_imgui_context;
static int io_offset, mouse_offset, keyboard_offset;

static const struct {
    const char *label,*provider;
} pages[]={
    {"NPC Control","Rake5000.Settings.ControlHVTs"},
    {"Solid Characters","Rake5000.Settings.SolidCharacters"},
    {"Actions While Moving","Rake5000.Settings.ReloadWhileMoving"},
    {"Friendly Fire Prevention","Rake5000.Settings.FriendlyFiringLanes"},
    {"Suppression","Rake5000.Settings.MovingSuppression"},
    {"Pause On Contact","Rake5000.Settings.PauseOnContact"}
};

static void menu_capture(bool capture){
    if(capture!=menu_claimed&&menu_api->CaptureGameInput(capture)==DK2ML_OK)
        menu_claimed=capture;
}

static void close_menu(void){
    menu_open=false;
    current_page=-1;
    gameplay_capture_cancel();
    menu_capture(false);
}

static LRESULT CALLBACK menu_window_proc(HWND window,UINT message,WPARAM key,LPARAM data,
                                         UINT_PTR id,DWORD_PTR user){
    (void)user;
    if(message==WM_NCDESTROY){
        RemoveWindowSubclass(window,menu_window_proc,id);
        close_menu();
        memset(gt_capture_swallowed,0,sizeof gt_capture_swallowed);
    }else if(key<256&&gameplay_capture_message(message,(unsigned)key)){
        return 0;
    }else if(message==WM_KILLFOCUS){
        gameplay_capture_message(message,0);
    }
    return DefSubclassProc(window,message,key,data);
}

static void toggle_menu(void *item,float x,float y,void *user){
    (void)item;(void)x;(void)y;(void)user;
    if(!menu_api->IsGameMenuOpen()||menu_api->IsReplaying())return;
    if(menu_open){
        close_menu();
        return;
    }
    HWND window=menu_api->GetGameWindow();
    if(window)SetWindowSubclass(window,menu_window_proc,1,0);
    menu_open=true;
}

static void menu_gui_loaded(const DK2ML_Event *event,void *user){
    (void)event;(void)user;
    if(menu_open)close_menu();
}

static bool menu_wants_input(void){
    const unsigned char *context=*menu_imgui_context;
    if(!context)return false;
    bool mouse,keyboard;
    memcpy(&mouse,context+io_offset+mouse_offset,sizeof mouse);
    memcpy(&keyboard,context+io_offset+keyboard_offset,sizeof keyboard);
    return mouse||keyboard;
}

static void draw_menu(void){
    const GT_HotkeyVec width={760,0}, automatic={0,0};
    menu_dummy(&width);
    const R5K_SettingsModule *visible=NULL;
    int page=-1;
    if(menu_tabs_begin("##rgo_pages",0)){
        for(unsigned i=0;i<sizeof pages/sizeof pages[0];i++){
            const R5K_SettingsModule *provider=menu_api->GetInterface(pages[i].provider,R5K_SETTINGS_API_VERSION,NULL);
            if(!provider||provider->structSize<sizeof *provider||!provider->draw||
               !menu_tab(pages[i].label,NULL,tab_flags))continue;
            page=(int)i;
            if(page!=current_page)gameplay_capture_cancel();
            provider->draw();
            visible=provider;
        }
        menu_tabs_end();
    }
    if(page!=current_page&&page<0)gameplay_capture_cancel();
    current_page=page;
    menu_spacing();
    menu_separator();
    menu_spacing();
    if(visible&&visible->structSize>=sizeof(R5K_ResettableSettingsModule)){
        if(menu_button("Reset this tab",&automatic)){
            r5k_reset_module(visible);
            if(!strcmp(pages[page].provider,"Rake5000.Settings.PauseOnContact")){
                diagnostics_option=diagnostics_active=false;
                diagnostics_save(NULL,NULL);
            }
        }
        menu_same_line(0,-1);
    }
    if(menu_button("Close",&automatic))menu_open=false;
}

static void menu_frame(const DK2ML_Event *event,void *user){
    (void)event;(void)user;
    if(!menu_open)return;
    if(!menu_api->IsGameMenuOpen()||menu_api->IsReplaying()){
        close_menu();
        return;
    }
    if(menu_begin(RGO_TITLE "###rgo_settings",&menu_open,window_flags))draw_menu();
    else gameplay_capture_cancel();
    menu_end();
    if(menu_open)menu_capture(menu_wants_input()||gameplay_capture_active());
    else close_menu();
}

static bool register_gameplay_menu(const DK2ML_API *loader){
    menu_api=loader;
    if(!loader->IsGameMenuOpen||!loader->IsReplaying||!loader->GetGameWindow||
       !loader->CaptureGameInput||!loader->GetInterface||!loader->GetEnumValue||
       !loader->AddMenuButton)return false;
    menu_begin=(void *)loader->ResolveSymbol("ImGui::Begin");
    menu_end=(void *)loader->ResolveSymbol("ImGui::End");
    menu_tabs_begin=(void *)loader->ResolveSymbol("ImGui::BeginTabBar");
    menu_tabs_end=(void *)loader->ResolveSymbol("ImGui::EndTabBar");
    menu_tab=(void *)loader->ResolveSymbol("ImGui::BeginTabItem");
    menu_button=(void *)loader->ResolveSymbol("ImGui::Button");
    menu_same_line=(void *)loader->ResolveSymbol("ImGui::SameLine");
    menu_separator=(void *)loader->ResolveSymbol("ImGui::Separator");
    menu_spacing=(void *)loader->ResolveSymbol("ImGui::Spacing");
    menu_dummy=(void *)loader->ResolveSymbol("ImGui::Dummy");
    menu_imgui_context=loader->ResolveSymbol("GImGui");
    io_offset=loader->GetFieldOffset("ImGuiContext","IO");
    mouse_offset=loader->GetFieldOffset("ImGuiIO","WantCaptureMouse");
    keyboard_offset=loader->GetFieldOffset("ImGuiIO","WantCaptureKeyboard");
    if(!menu_begin||!menu_end||!menu_tabs_begin||!menu_tabs_end||!menu_tab||!menu_button||
       !menu_same_line||!menu_separator||!menu_spacing||!menu_dummy||!menu_imgui_context||
       io_offset<0||mouse_offset<0||keyboard_offset<0)return false;

    int64_t value;
    if(loader->GetEnumValue("ImGuiTabItemFlags_","ImGuiTabItemFlags_NoPushId",&value)!=DK2ML_OK)return false;
    tab_flags=(int)value;
    const char *flags[]={"ImGuiWindowFlags_AlwaysAutoResize","ImGuiWindowFlags_NoSavedSettings"};
    for(unsigned i=0;i<sizeof flags/sizeof flags[0];i++){
        if(loader->GetEnumValue("ImGuiWindowFlags_",flags[i],&value)!=DK2ML_OK)return false;
        window_flags|=(int)value;
    }
    const DK2ML_MenuButton button={
        .structSize=sizeof button,.tooltip=RGO_TITLE,
        .icon="data/textures/gui/rgo_settings_normal.tga",
        .iconHover="data/textures/gui/rgo_settings_hover.tga",
        .onClick=toggle_menu
    };
    if(loader->Subscribe(DK2ML_EVENT_FRAME,menu_frame,NULL)!=DK2ML_OK||
       loader->Subscribe(DK2ML_EVENT_GUI_LOADED,menu_gui_loaded,NULL)!=DK2ML_OK||
       loader->AddMenuButton(&button)!=DK2ML_OK)return false;
    static const unsigned menu_version=1;
    return loader->PublishInterface(RGO_MENU_INTERFACE,1,&menu_version)==DK2ML_OK;
}
#endif
