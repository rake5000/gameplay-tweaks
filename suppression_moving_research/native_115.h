/* DK2 116, independently guarded inlined menu and collision paths.
 * Evidence: dk2-symbol-checks 459a5a6, gameplay/sites.tsv and instructions.tsv. */
uintptr_t *suppression_collision_server_slot;
void *suppression_115_menu_resume,*suppression_115_menu_skip;
void *suppression_115_collision_resume,*suppression_115_collision_skip;
void *suppression_115_highlight_resume;
extern void suppression_115_highlight_bridge(void);
extern void suppression_115_menu_bridge(void),suppression_115_collision_bridge(void);
static const unsigned char suppression_menu_original_115[]={0x4d,0x8b,0x97,0x88,4,0,0,0x4d,0x85,0xd2,0x0f,0x84,0x49,2,0,0};
static const unsigned char suppression_collision_original_115[]={0x8b,0x8f,0x6c,1,0,0,0x48,0x8b,0x05,0x3e,0x40,0xe0,0,0x48,0x8b,0x9c,0xc8,0xe8,2,0,0};
static const unsigned char suppression_highlight_original_115[]={
    0x45,0x8b,0xbe,0x50,2,0,0, 0xf3,0x45,0x0f,0x10,0x9e,0x58,2,0,0
};
static const unsigned char suppression_shot_flag_115[]={0x80,0x4d,0x93,0x02};
static const unsigned char suppression_shot_call_115[]={0x48,0x8d,0x54,0x24,0x40,0x48,0x8b,0xcb,0xe8,0xde,0x73,0xfc,0xff};
static bool suppression_validate_115(void){
    static const struct {const char *name;uintptr_t rva;} symbols[]={
        {"g_pGameClient",0x10f1df0},{"g_pGameServer",0x10f3e08},
        {"g_pObjectLibrary",0x10f3600},{"g_suppressiveFireSuppressionPerSecond",0x10f361c},
        {"s_actionWPResources",0x10fa2a0},
        {"ActionWP_Client::UpdateGrenadeHighlight",0xa5280},
        {"FillUtilityOptions",0x10baf0},{"GameGUI::OpenWaypointMenu",0x10d830},
        {"Human_Server::UpdateOrientationOnWaypoints",0x2da2d0},{"Human_Server::Update",0x2d6fa0},
        {"ActionWP_Server::Trigger",0x2c0220},{"ActionWP_Server::DoAction",0x2c0740},
        {"Human_Server::OnActionWaypointCollision",0x2ef4e0},{"ActionWP_Server::Net_ReceiveEvent",0x2bf670}
    };
    for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)
        if((uintptr_t)api->ResolveSymbol(symbols[i].name)!=image+symbols[i].rva)return false;
    static const unsigned char local[]={0x4c,0x8b,0xa5,0xf0,0,0,0};
    static const unsigned char restore[]={0x4c,0x8b,0xbd,0xc8,0,0,0};
    static const unsigned char tail[]={0x48,0x81,0xc4,0x78,1,0,0};
    static const unsigned char orient[]={0xe8,0xba,0x2e,0,0};
    static const unsigned char trigger[]={0x48,0x8b,0xcf,0xe8,0x7b,4,0xfd,0xff};
    static const unsigned char join[]={0x49,0x8b,0xcd,0x41,0xc6,0x85,0xc4,2,0,0,1};
    static const unsigned char event[]={0x41,0x83,0xe8,0x15,0x0f,0x84,0xa5,0,0,0};
    return !memcmp((void*)(image+0x2e46a6),suppression_shot_flag_115,sizeof suppression_shot_flag_115)&&
        !memcmp((void*)(image+0x2e4885),suppression_shot_call_115,sizeof suppression_shot_call_115)&&
        !memcmp((void*)(image+0xa542b),suppression_highlight_original_115,sizeof suppression_highlight_original_115)&&
        !memcmp((void*)(image+0x10bcc8),local,sizeof local)&&
        !memcmp((void*)(image+0x10bf2a),restore,sizeof restore)&&
        !memcmp((void*)(image+0x10bf31),suppression_menu_original_115,sizeof suppression_menu_original_115)&&
        !memcmp((void*)(image+0x10c18a),tail,sizeof tail)&&
        !memcmp((void*)(image+0x2d7411),orient,sizeof orient)&&
        !memcmp((void*)(image+0x2efd9d),trigger,sizeof trigger)&&
        !memcmp((void*)(image+0x2efdbd),suppression_collision_original_115,sizeof suppression_collision_original_115)&&
        !memcmp((void*)(image+0x2eff8f),join,sizeof join)&&
        !memcmp((void*)(image+0x2bf683),event,sizeof event);
}
static bool suppression_install_native_115(void){
    struct Site {uintptr_t address;const unsigned char *original;size_t length;void (*bridge)(void);DWORD protection;};
    struct Site sites[]={
        {image+0x10bf31,suppression_menu_original_115,sizeof suppression_menu_original_115,suppression_115_menu_bridge,0},
        {image+0x2efdbd,suppression_collision_original_115,sizeof suppression_collision_original_115,suppression_115_collision_bridge,0},
        {image+0xa542b,suppression_highlight_original_115,sizeof suppression_highlight_original_115,suppression_115_highlight_bridge,0}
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
    suppression_115_menu_resume=(void*)(image+0x10bf41);
    suppression_115_menu_skip=(void*)(image+0x10c18a);
    suppression_115_collision_resume=(void*)(image+0x2efdd2);
    suppression_115_collision_skip=(void*)(image+0x2eff8f);
    suppression_115_highlight_resume=(void*)(image+0xa543b);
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
