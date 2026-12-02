/* 114-B outlined orientation and DoAction need no mid-function patches.
   FillUtilityOptions still generates its native primary-only suppression
   button inline. Replace only that final block, after its target-type gate. */
void *suppression_114_b_menu_resume,*suppression_114_b_menu_skip;
extern void suppression_114_b_menu_bridge(void);
static const unsigned char suppression_menu_original_114_b[]={
 0x4d,0x8b,0x8c,0x24,0x88,0x04,0,0, // mov r9,[r12+488]
 0x4d,0x85,0xc9,                    // test r9,r9
 0x0f,0x84,0xe5,0x01,0,0            // je native epilogue
};
static bool suppression_validate_114_b(void){
    static const struct {const char *name;uintptr_t rva;} symbols[]={
      {"g_pGameClient",0x1039c60},{"g_pGameServer",0x103bc18},
      {"g_pObjectLibrary",0x103b458},{"g_suppressiveFireSuppressionPerSecond",0x103b470},
      {"g_suppresiveFireRadius",0x103b484},{"s_actionWPResources",0x1042b10},
      {"FillUtilityOptions",0xfb210},{"GameGUI::OpenWaypointMenu",0xfde60},
      {"Human_Server::UpdateOrientationOnWaypoints",0x2a8fe0},{"Human_Server::Update",0x2a6990},
      {"ActionWP_Server::Trigger",0x294b20},{"ActionWP_Server::DoAction",0x294f60},
      {"Human_Server::OnActionWaypointCollision",0x2be4a0},
      {"ActionWP_Server::Net_ReceiveEvent",0x2940e0},{"ActionWP_Server::OnClientChangedAction",0x294790}
    };
    for(unsigned i=0;i<sizeof symbols/sizeof *symbols;i++)
        if((uintptr_t)api->ResolveSymbol(symbols[i].name)!=image+symbols[i].rva)return false;
    static const unsigned char menu_call[]={0x48,0x8d,0x44,0x24,0x64,0x48,0x89,0x44,0x24,0x30,0x48,0x8b,0xd3,0x48,0x8d,0x85,0x00,0x01,0,0,0x49,0x8b,0xcd,0x48,0x89,0x44,0x24,0x28,0x48,0x89,0x74,0x24,0x20,0xe8,0xba,0xc7,0xff,0xff};
    static const unsigned char menu_locals[]={0x4c,0x8b,0xbc,0x24,0xf0,0x01,0,0};
    static const unsigned char menu_restore[]={0x4c,0x8b,0xa4,0x24,0xc8,0x01,0,0,0x48,0x85,0xdb,0x74,0x16};
    static const unsigned char menu_tail[]={0x48,0x81,0xc4,0x78,0x01,0,0,0x41,0x5f};
    static const unsigned char orient_call[]={0xe8,0x2f,0x25,0,0};
    static const unsigned char collision_call[]={0x48,0x8b,0xcb,0xe8,0x17,0x68,0xfd,0xff,0x48,0x8b,0xcf,0xc6,0x87,0xc4,0x02,0,0,1};
    static const unsigned char trigger_call[]={0x48,0x8b,0xcb,0x41,0xb6,1,0xe8,0xee,0x63,0xfd,0xff};
    static const unsigned char edit_tail[]={0x48,0x8b,0x54,0x24,0x28,0xe9,0x8c,0x06,0,0};
    return !memcmp((void*)(image+0xfea30),menu_call,sizeof menu_call) &&
           !memcmp((void*)(image+0xfb40f),menu_locals,sizeof menu_locals) &&
           !memcmp((void*)(image+0xfb662),menu_restore,sizeof menu_restore) &&
           !memcmp((void*)(image+0xfb685),suppression_menu_original_114_b,sizeof suppression_menu_original_114_b) &&
           !memcmp((void*)(image+0xfb87b),menu_tail,sizeof menu_tail) &&
           !memcmp((void*)(image+0x2a6aac),orient_call,sizeof orient_call) &&
           !memcmp((void*)(image+0x2be727),trigger_call,sizeof trigger_call) &&
           !memcmp((void*)(image+0x2be741),collision_call,sizeof collision_call) &&
           !memcmp((void*)(image+0x2940fa),edit_tail,sizeof edit_tail);
}
static bool suppression_install_native_114_b(void){
    uintptr_t site=image+0xfb685;
    if(memcmp((void*)site,suppression_menu_original_114_b,sizeof suppression_menu_original_114_b))return false;
    DWORD protection,ignored;
    if(!VirtualProtect((void*)site,sizeof suppression_menu_original_114_b,PAGE_EXECUTE_READWRITE,&protection))return false;
    suppression_114_b_menu_resume=(void*)(image+0xfb696);
    suppression_114_b_menu_skip=(void*)(image+0xfb87b);
    unsigned char jump[sizeof suppression_menu_original_114_b];
    memset(jump,0x90,sizeof jump);jump[0]=0xff;jump[1]=0x25;memset(jump+2,0,4);
    void *bridge=(void*)suppression_114_b_menu_bridge;memcpy(jump+6,&bridge,8);
    memcpy((void*)site,jump,sizeof jump);
    VirtualProtect((void*)site,sizeof jump,protection,&ignored);
    FlushInstructionCache(GetCurrentProcess(),(void*)site,sizeof jump);
    return true;
}
