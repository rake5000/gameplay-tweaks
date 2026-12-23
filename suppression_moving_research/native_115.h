/* DK2 116, independently guarded inlined menu and collision paths.
 * Evidence: dk2-symbol-checks 459a5a6, gameplay/sites.tsv and instructions.tsv. */
uintptr_t *suppression_collision_server_slot;
void *suppression_115_menu_resume,*suppression_115_menu_skip;
void *suppression_115_collision_resume,*suppression_115_collision_skip;
void *suppression_115_highlight_resume;
extern void suppression_115_highlight_bridge(void);
extern void suppression_115_menu_bridge(void),suppression_115_collision_bridge(void);
static const unsigned char suppression_menu_original_115[]={0x4d,0x8b,0x94,0x24,0x88,0x04,0x00,0x00,0x4d,0x85,0xd2,0x0f,0x84,0x28,0x02,0x00,0x00};
static const unsigned char suppression_collision_original_115[]={0x8b,0x8f,0x6c,0x01,0x00,0x00,0x48,0x8b,0x05,0xcb,0x61,0xe1,0x00,0x48,0x8b,0x9c,0xc8,0xe8,0x02,0x00,0x00};
static const unsigned char suppression_highlight_original_115[]={0x45,0x8b,0xbe,0x50,0x02,0x00,0x00,0xf3,0x45,0x0f,0x10,0x9e,0x58,0x02,0x00,0x00};
static const unsigned char suppression_shot_flag_115[]={0x80,0x4d,0xa3,0x02};
static const unsigned char suppression_shot_call_115[]={0x48,0x8d,0x54,0x24,0x50,0x48,0x8b,0xcb,0xe8,0x99,0x68,0xfc,0xff};
static bool suppression_validate_115(void){
    static const struct {const char *name;uintptr_t rva;} symbols[]={
        {"g_pGameClient",0x110ede0},{"g_pGameServer",0x1110df8},
        {"g_pObjectLibrary",0x11105f0},{"g_suppressiveFireSuppressionPerSecond",0x111060c},
        {"s_actionWPResources",0x1117290},
        {"ActionWP_Client::UpdateGrenadeHighlight",0xa6070},
        {"FillUtilityOptions",0x10ece0},{"GameGUI::OpenWaypointMenu",0x110bf0},
        {"Human_Server::UpdateOrientationOnWaypoints",0x2e4f20},{"Human_Server::Update",0x2e1b20},
        {"ActionWP_Server::Trigger",0x2cab10},{"ActionWP_Server::DoAction",0x2cb050},
        {"Human_Server::OnActionWaypointCollision",0x2fa380},{"ActionWP_Server::Net_ReceiveEvent",0x2c9f60}
    };
    for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)
        if((uintptr_t)api->ResolveSymbol(symbols[i].name)!=image+symbols[i].rva)return false;
    static const unsigned char local[]={0x48,0x89,0x44,0x24,0x50};
    static const unsigned char restore[]={0x4c,0x8b,0x64,0x24,0x30};
    static const unsigned char tail[]={0x48,0x8b,0x8d,0x80,0x00,0x00,0x00};
    static const unsigned char orient[]={0xe8,0x3a,0x2f,0x00,0x00};
    static const unsigned char trigger[]={0x48,0x8b,0xcf,0xe8,0x08,0xff,0xfc,0xff};
    static const unsigned char join[]={0x49,0x8b,0xcd,0x41,0xc6,0x85,0xc4,0x02,0x00,0x00,0x01};
    static const unsigned char event[]={0x41,0x83,0xe8,0x15,0x0f,0x84,0xad,0x00,0x00,0x00};
    return !memcmp((void*)(image+0x2ef4c9),suppression_shot_flag_115,sizeof suppression_shot_flag_115)&&
        !memcmp((void*)(image+0x2ef6aa),suppression_shot_call_115,sizeof suppression_shot_call_115)&&
        !memcmp((void*)(image+0xa6222),suppression_highlight_original_115,sizeof suppression_highlight_original_115)&&
        !memcmp((void*)(image+0x10ed32),local,sizeof local)&&
        !memcmp((void*)(image+0x10f29c),restore,sizeof restore)&&
        !memcmp((void*)(image+0x10f2a1),suppression_menu_original_115,sizeof suppression_menu_original_115)&&
        !memcmp((void*)(image+0x10f4da),tail,sizeof tail)&&
        !memcmp((void*)(image+0x2e1fe1),orient,sizeof orient)&&
        !memcmp((void*)(image+0x2fac00),trigger,sizeof trigger)&&
        !memcmp((void*)(image+0x2fac20),suppression_collision_original_115,sizeof suppression_collision_original_115)&&
        !memcmp((void*)(image+0x2faddf),join,sizeof join)&&
        !memcmp((void*)(image+0x2c9f69),event,sizeof event);
}
static bool suppression_install_native_115(void){
    struct Site {uintptr_t address;const unsigned char *original;size_t length;void (*bridge)(void);DWORD protection;};
    struct Site sites[]={
        {image+0x10f2a1,suppression_menu_original_115,sizeof suppression_menu_original_115,suppression_115_menu_bridge,0},
        {image+0x2fac20,suppression_collision_original_115,sizeof suppression_collision_original_115,suppression_115_collision_bridge,0},
        {image+0xa6222,suppression_highlight_original_115,sizeof suppression_highlight_original_115,suppression_115_highlight_bridge,0}
    };
    const unsigned count=sizeof sites/sizeof *sites;
    unsigned protected=0;DWORD ignored;
    for(unsigned i=0;i<count;i++)if(memcmp((void*)sites[i].address,sites[i].original,sites[i].length))return false;
    for(;protected<count;protected++)
        if(!VirtualProtect((void*)sites[protected].address,sites[protected].length,PAGE_EXECUTE_READWRITE,&sites[protected].protection))break;
    if(protected!=count){
        while(protected){--protected;VirtualProtect((void*)sites[protected].address,sites[protected].length,sites[protected].protection,&ignored);}
        return false;
    }
    suppression_115_menu_resume=(void*)(image+0x10f2b2);
    suppression_115_menu_skip=(void*)(image+0x10f4da);
    suppression_115_collision_resume=(void*)(image+0x2fac35);
    suppression_115_collision_skip=(void*)(image+0x2faddf);
    suppression_115_highlight_resume=(void*)(image+0xa6232);
    suppression_collision_server_slot=(uintptr_t*)(image+globals->server);
    for(unsigned i=0;i<count;i++){
        unsigned char jump[sizeof suppression_collision_original_115];memset(jump,0x90,sizeof jump);
        jump[0]=0xff;jump[1]=0x25;memset(jump+2,0,4);memcpy(jump+6,&sites[i].bridge,8);
        memcpy((void*)sites[i].address,jump,sites[i].length);
    }
    for(unsigned i=0;i<count;i++){
        VirtualProtect((void*)sites[i].address,sites[i].length,sites[i].protection,&ignored);
        FlushInstructionCache(GetCurrentProcess(),(void*)sites[i].address,sites[i].length);
    }
    return true;
}
