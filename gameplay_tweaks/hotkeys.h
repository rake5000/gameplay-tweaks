#pragma once
/* Shared Gameplay Tweaks hotkey policy. Modloader stores the base key and an
   exact modifier selection separately; no extra modifier may trigger a chord. */
#include <windows.h>
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>
#include "../enemy_autopause/sdk/include/dk2ml.h"

enum { GT_CTRL=1, GT_SHIFT=2, GT_ALT=4, GT_DISABLED=8 };
typedef struct GT_Hotkey {
    int key, modifiers, default_key, default_modifiers;
    bool was_down, capturing, conflict, capture_down[256];
    unsigned frame_serial, draw_serial;
    const DK2ML_API *ui_api;
    const wchar_t *file, *section, *key_name, *modifier_name;
} GT_Hotkey;
#ifdef GT_CAPTURE_BRIDGE
#include "../enemy_autopause/sdk/include/rake_hotkey_capture.h"
extern GT_Hotkey *gt_active_capture;
void gt_register_capture_binding(GT_Hotkey *h);
bool gt_capture_conflicts(const GT_Hotkey *h,int key,int modifiers);
#endif
static inline bool gt_valid_key(int key) {
    return (key==VK_MBUTTON || key==VK_XBUTTON1 || key==VK_XBUTTON2 ||
           (key>=0x08 && key<=0xfe)) && key!=VK_SHIFT && key!=VK_CONTROL &&
           key!=VK_MENU && key!=VK_ESCAPE && key!=VK_LWIN && key!=VK_RWIN &&
           !(key>=VK_LSHIFT && key<=VK_RMENU);
}
static inline void gt_hotkey_validate(GT_Hotkey *h) {
    if(!gt_valid_key(h->key))h->key=h->default_key;
    if(h->modifiers<0 || h->modifiers>GT_DISABLED)h->modifiers=h->default_modifiers;
}
static inline void gt_hotkey_save(GT_Hotkey *h) {
    if(!h->file || !h->file[0])return;
    wchar_t number[16];
    swprintf(number,16,L"%d",h->key);
    WritePrivateProfileStringW(h->section,h->key_name,number,h->file);
    swprintf(number,16,L"%d",h->modifiers);
    WritePrivateProfileStringW(h->section,h->modifier_name,number,h->file);
}
static inline void gt_hotkey_init(GT_Hotkey *h,const wchar_t *file,const wchar_t *section,
                                 const wchar_t *key_name,const wchar_t *modifier_name) {
    h->file=file;h->section=section;h->key_name=key_name;h->modifier_name=modifier_name;
    h->key=h->default_key;h->modifiers=h->default_modifiers;
    if(file && file[0]) {
        h->key=(int)GetPrivateProfileIntW(section,key_name,h->default_key,file);
        h->modifiers=(int)GetPrivateProfileIntW(section,modifier_name,h->default_modifiers,file);
    }
    gt_hotkey_validate(h);h->was_down=true;
}
static inline void gt_hotkey_reset(GT_Hotkey *h) {
    h->key=h->default_key;h->modifiers=h->default_modifiers;
    h->capturing=false;h->was_down=true;gt_hotkey_save(h);
}
static inline void gt_hotkey_changed(const DK2ML_Option *option,void *user) {
    (void)option;
    GT_Hotkey *h=user;
    gt_hotkey_validate(h);h->capturing=false;h->was_down=true;gt_hotkey_save(h);
}
typedef struct {float x,y;} GT_HotkeyVec;
static bool (*gt_button_plain)(const char*,const GT_HotkeyVec*);
static void (*gt_text)(const char*,...);
static void (*gt_same_line)(float,float);
static void (*gt_align_text)(void);
static float (*gt_calc_item_width)(void);
static inline float gt_binding_control_width(void) {
    float width=gt_calc_item_width?gt_calc_item_width():250.0f;
    return width>=100.0f&&width<=16384.0f?width:250.0f;
}
static inline bool gt_hotkey_add_options(const DK2ML_API *api,GT_Hotkey *h,
                                         const char *key_label,const char *mods_label) {
    h->ui_api=api;
    gt_button_plain=(void*)api->ResolveSymbol("ImGui::Button");
    gt_text=(void*)api->ResolveSymbol("ImGui::Text");
    gt_same_line=(void*)api->ResolveSymbol("ImGui::SameLine");
    gt_align_text=(void*)api->ResolveSymbol("ImGui::AlignTextToFramePadding");
    gt_calc_item_width=(void*)api->ResolveSymbol("ImGui::CalcItemWidth");
    if(!gt_button_plain||!gt_text||!gt_same_line)
        api->Log("Gameplay Tweaks: in-mission hotkey controls unavailable; use Modloader settings.");
    static const char *const modifiers[]={"None","Ctrl","Shift","Ctrl+Shift",
        "Alt","Ctrl+Alt","Shift+Alt","Ctrl+Shift+Alt","Disabled"};
    DK2ML_Option option={0};
    option.structSize=sizeof option;option.type=DK2ML_OPTION_KEY;
    option.label=key_label;option.tooltip=NULL;
    option.value=&h->key;option.onChange=gt_hotkey_changed;option.user=h;
    if(api->AddOption(&option)!=DK2ML_OK)return false;
    option.type=DK2ML_OPTION_CHOICE;option.label=mods_label;
    option.tooltip="Select Disabled to disable this hotkey.";
    option.value=&h->modifiers;option.choices=modifiers;option.choiceCount=9;
    if(api->AddOption(&option)!=DK2ML_OK)return false;
#ifdef GT_CAPTURE_BRIDGE
    gt_register_capture_binding(h);
#endif
    return true;
}
static inline bool gt_hotkey_edge(GT_Hotkey *h,bool down,int modifiers,bool win,bool focused,bool menu) {
    bool edge=down&&!h->was_down;h->was_down=down;
    return edge && focused && !menu && !win && h->modifiers!=GT_DISABLED && h->modifiers==modifiers;
}
static inline int gt_current_modifiers(void) {
    return ((GetAsyncKeyState(VK_CONTROL)&0x8000)?GT_CTRL:0) |
           ((GetAsyncKeyState(VK_SHIFT)&0x8000)?GT_SHIFT:0) |
           ((GetAsyncKeyState(VK_MENU)&0x8000)?GT_ALT:0);
}
static inline bool gt_win_down(void) {
    return ((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000)!=0;
}
static inline void gt_capture_check(GT_Hotkey *h,bool focused,bool menu,bool mouse_down) {
    // At most one frame of skew between provider drawing and this callback.
    if(h->capturing && (!focused || !menu || mouse_down ||
                        h->frame_serial-h->draw_serial>1))h->capturing=false;
}
static inline bool gt_hotkey_poll(GT_Hotkey *h,bool focused,bool menu) {
    ++h->frame_serial;
    gt_capture_check(h,focused,menu,(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0);
    return gt_hotkey_edge(h,(GetAsyncKeyState(h->key)&0x8000)!=0,gt_current_modifiers(),
        gt_win_down(),focused,menu);
}
static inline void gt_hotkey_label(char *out,size_t size,const char *base,const char *id,const GT_Hotkey *h) {
    if(h->modifiers==GT_DISABLED) {
        snprintf(out,size,"%s (hotkey disabled)###%s",base,id);return;
    }
    char name[48]={0};
    if(h->key==VK_MBUTTON)snprintf(name,sizeof name,"Middle Mouse");
    else if(h->key==VK_XBUTTON1)snprintf(name,sizeof name,"Mouse Back");
    else if(h->key==VK_XBUTTON2)snprintf(name,sizeof name,"Mouse Forward");
    else {
        UINT scan=MapVirtualKeyA((UINT)h->key,MAPVK_VK_TO_VSC);
        if(!GetKeyNameTextA((LONG)(scan<<16),name,sizeof name))
            snprintf(name,sizeof name,"VK %02X",(unsigned)h->key);
    }
    snprintf(out,size,"%s (%s%s%s%s)###%s",base,
        h->modifiers&GT_CTRL?"Ctrl+":"",h->modifiers&GT_SHIFT?"Shift+":"",
        h->modifiers&GT_ALT?"Alt+":"",name,id);
}

/* Like QOL's binding buttons, capture a complete chord, not separate edits.
   Only sample new key presses during the provider's visible draw callback.
   The native Esc menu and the shared settings window own game input. */
static inline void gt_capture_begin(GT_Hotkey *h) {
#ifdef GT_CAPTURE_BRIDGE
    if(gt_active_capture&&gt_active_capture!=h)gt_active_capture->capturing=false;
    gt_active_capture=h;
#endif
    h->capturing=true;h->conflict=false;h->draw_serial=h->frame_serial;
    for(int key=0;key<256;key++)h->capture_down[key]=(GetAsyncKeyState(key)&0x8000)!=0;
}
static inline bool gt_capture_key(GT_Hotkey *h,int key,int modifiers,bool win) {
    if(!h->capturing)return false;
    if(key==VK_ESCAPE){h->capturing=false;return true;}
    if(win)return false;
    if(!gt_valid_key(key)||modifiers<0||modifiers>=GT_DISABLED)return false;
#ifdef GT_CAPTURE_BRIDGE
    if(gt_capture_conflicts(h,key,modifiers)){h->conflict=true;return true;}
#endif
    h->key=key;h->modifiers=modifiers;
    gt_hotkey_changed(NULL,h);
    return true;
}
static inline void gt_hotkey_clear(GT_Hotkey *h) {
    h->modifiers=GT_DISABLED;gt_hotkey_changed(NULL,h);
}
static inline void gt_capture_scan(GT_Hotkey *h) {
    if(!h->capturing)return;
#ifdef GT_CAPTURE_BRIDGE
    const bool dispatched=h->ui_api&&h->ui_api->GetInterface&&h->ui_api->GetInterface(R5K_HOTKEY_DISPATCH_INTERFACE,1,NULL);
#endif
    for(int key=1;key<255;key++){
#ifdef GT_CAPTURE_BRIDGE
        if(dispatched&&key!=VK_MBUTTON&&key!=VK_XBUTTON1&&key!=VK_XBUTTON2)continue;
#endif
        bool down=(GetAsyncKeyState(key)&0x8000)!=0;
        bool edge=down&&!h->capture_down[key];
        h->capture_down[key]=down;
        if(edge && gt_capture_key(h,key,gt_current_modifiers(),gt_win_down()))break;
    }
}
static inline void gt_draw_binding_at(GT_Hotkey *h,const char *label,const char *id,float offset_em) {
    if(!h->ui_api||!gt_button_plain||!gt_text||!gt_same_line)return;
    gt_capture_check(h,h->ui_api->IsGameFocused()!=0,h->ui_api->IsGameMenuOpen()!=0,
        (GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0);
    h->draw_serial=h->frame_serial;
    gt_capture_scan(h);
    char chord[128],button[160];
    gt_hotkey_label(chord,sizeof chord,"","gt_chord",h);
    // Extract the human-readable chord from the common checkbox label.
    char *start=strchr(chord,'('),*end=strrchr(chord,')');
    const char *caption="Unbound";
    if(start&&end&&end>start){*end=0;caption=start+1;}
    if(h->modifiers==GT_DISABLED)caption="Unbound";
    if(h->capturing)caption="Press key...";
    const size_t n=strlen(caption);
    snprintf(button,sizeof button,"%s%s###%s",caption,n&&caption[n-1]=='#'?" ":"",id);
    /* CalcItemWidth is the same native width used by sliders and combos. */
    (void)offset_em;
    const float clear_width=60.0f,gap=6.0f;
    const GT_HotkeyVec size={gt_binding_control_width()-clear_width-gap,0},clear_size={clear_width,0};
    bool clicked=gt_button_plain(button,&size);
    gt_same_line(0,gap);
    char clear_label[160];snprintf(clear_label,sizeof clear_label,"Clear###%s_clear",id);
    bool cleared=gt_button_plain(clear_label,&clear_size);
    if(cleared)gt_hotkey_clear(h);
    gt_same_line(0,-1);
    if(gt_align_text)gt_align_text();
    gt_text("%s",label);
    if(clicked&&!cleared){
        if(h->capturing)h->capturing=false;
        else if(h->ui_api->IsGameFocused()&&h->ui_api->IsGameMenuOpen())gt_capture_begin(h);
    }
    if(h->capturing){
        if(h->conflict)gt_text("That shortcut is already assigned in RGO.");
        gt_text("Press a key with optional Ctrl/Shift/Alt. Esc cancels; Clear unbinds.");
    }
}

static inline void gt_draw_binding(GT_Hotkey *h,const char *label,const char *id) {
    gt_draw_binding_at(h,label,id,17.5f);
}
