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
    bool was_down;
    const wchar_t *file, *section, *key_name, *modifier_name;
} GT_Hotkey;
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
    h->was_down=true;gt_hotkey_save(h);
}
static inline void gt_hotkey_changed(const DK2ML_Option *option,void *user) {
    (void)option;
    GT_Hotkey *h=user;
    gt_hotkey_validate(h);h->was_down=true;gt_hotkey_save(h);
}
static inline bool gt_hotkey_add_options(const DK2ML_API *api,GT_Hotkey *h,
                                         const char *key_label,const char *mods_label) {
    static const char *const modifiers[]={"None","Ctrl","Shift","Ctrl+Shift",
        "Alt","Ctrl+Alt","Shift+Alt","Ctrl+Shift+Alt","Disabled"};
    DK2ML_Option option={0};
    option.structSize=sizeof option;option.type=DK2ML_OPTION_KEY;
    option.label=key_label;option.tooltip="Select the base key for this hotkey.";
    option.value=&h->key;option.onChange=gt_hotkey_changed;option.user=h;
    if(api->AddOption(&option)!=DK2ML_OK)return false;
    option.type=DK2ML_OPTION_CHOICE;option.label=mods_label;
    option.tooltip="Choose the exact modifier combination, or Disabled to turn off this hotkey.";
    option.value=&h->modifiers;option.choices=modifiers;option.choiceCount=9;
    return api->AddOption(&option)==DK2ML_OK;
}
static inline bool gt_hotkey_edge(GT_Hotkey *h,bool down,int modifiers,bool win,bool focused,bool menu) {
    bool edge=down&&!h->was_down;h->was_down=down;
    return edge && focused && !menu && !win && h->modifiers!=GT_DISABLED && h->modifiers==modifiers;
}
static inline bool gt_hotkey_poll(GT_Hotkey *h,bool focused,bool menu) {
    int mods=((GetAsyncKeyState(VK_CONTROL)&0x8000)?GT_CTRL:0) |
             ((GetAsyncKeyState(VK_SHIFT)&0x8000)?GT_SHIFT:0) |
             ((GetAsyncKeyState(VK_MENU)&0x8000)?GT_ALT:0);
    return gt_hotkey_edge(h,(GetAsyncKeyState(h->key)&0x8000)!=0,mods,
        ((GetAsyncKeyState(VK_LWIN)|GetAsyncKeyState(VK_RWIN))&0x8000)!=0,focused,menu);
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
