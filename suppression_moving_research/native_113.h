/* Native hook sites from the matching 1.13 EXE/PDB. These are independent of
   the existing shared movement bridge, whose final replay ends at 0x2be837.
   Author: Rake5000. */
void *suppression_113_orientation_resume,*suppression_113_orientation_skip;
void *suppression_113_menu_resume,*suppression_113_menu_skip;
extern void suppression_113_orientation_bridge(void);
extern void suppression_113_menu_bridge(void);
void *suppression_113_collision_resume,*suppression_113_collision_skip;
uintptr_t *suppression_113_collision_server_slot;
extern void suppression_113_collision_bridge(void);
static bool suppression_install_native_113(void) {
    static const unsigned char orient[]={
        0x39,0x87,0x5c,0x01,0,0,                 /* cmp [rdi+15c],eax */
        0x0f,0x8d,0x53,0x06,0,0,                 /* jge 2bee96 */
        0x85,0xc0,                               /* test eax,eax */
        0x0f,0x84,0x4b,0x06,0,0                  /* je 2bee96 */
    };
    static const unsigned char menu[]={
        0x4d,0x8b,0x95,0x88,0x04,0,0,            /* mov r10,[r13+488] */
        0x41,0xbc,0xc5,0x9d,0x1c,0x81,           /* mov r12d,811c9dc5 */
        0x4d,0x85,0xd2                           /* test r10,r10 */
    };
    static const unsigned char collision[]={
        0x8b,0x8f,0x6c,0x01,0,0,               /* mov ecx,[rdi+16c] */
        0x48,0x8b,0x05,0xab,0x97,0xd8,0,       /* mov rax,[g_pGameServer] */
        0x48,0x8b,0x9c,0xc8,0xe8,0x02,0,0     /* mov rbx,[rax+rcx*8+2e8] */
    };
    static const unsigned char collision_114[]={
        0x8b,0x8f,0x6c,0x01,0,0,0x48,0x8b,0x05,0x1b,0x90,0xd8,0,
        0x48,0x8b,0x9c,0xc8,0xe8,0x02,0,0
    };
    if((uintptr_t)api->ResolveSymbol("Human_Server::OnActionWaypointCollision")!=image+(game_114?0x2d5a80:0x2d52d0) ||
       (uintptr_t)api->ResolveSymbol("Human_Server::Update")!=image+(game_114?0x2be2e0:0x2bdb40) ||
       (uintptr_t)api->ResolveSymbol("GameGUI::OpenWaypointMenu")!=image+(game_114?0x10a740:0x10a210))return false;
    IMAGE_DOS_HEADER *dos=(void *)image;
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<=0 || dos->e_lfanew>0x1000)return false;
    IMAGE_NT_HEADERS64 *nt=(void *)(image+dos->e_lfanew);
    if(nt->Signature!=IMAGE_NT_SIGNATURE || nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       nt->FileHeader.TimeDateStamp!=(game_114?0x6b0f18c3:0x6b0b39d0) || nt->OptionalHeader.SizeOfImage!=0x14c6000)return false;
    struct Site {uintptr_t address;const unsigned char *original;size_t length;void (*bridge)(void);DWORD protection;};
    struct Site sites[]={
        {image+(game_114?0x2befd7:0x2be837),orient,sizeof orient,suppression_113_orientation_bridge,0},
        {image+(game_114?0x10cc21:0x10c6f1),menu,sizeof menu,suppression_113_menu_bridge,0},
        {image+(game_114?0x2d6390:0x2d5be0),game_114?collision_114:collision,sizeof collision,suppression_113_collision_bridge,0}
    };
    const unsigned site_count=sizeof sites/sizeof *sites;
    for(unsigned i=0;i<site_count;++i)
        if(memcmp((const void *)sites[i].address,sites[i].original,sites[i].length))return false;
    unsigned protected=0;DWORD ignored;
    for(;protected<site_count;++protected)
        if(!VirtualProtect((void *)sites[protected].address,sites[protected].length,PAGE_EXECUTE_READWRITE,&sites[protected].protection))break;
    if(protected!=site_count) {
        while(protected){--protected;VirtualProtect((void *)sites[protected].address,sites[protected].length,sites[protected].protection,&ignored);}
        return false;
    }
    suppression_113_orientation_resume=(void *)(image+(game_114?0x2befeb:0x2be84b));
    suppression_113_orientation_skip=(void *)(image+(game_114?0x2bf636:0x2bee96));
    suppression_113_menu_resume=(void *)(image+(game_114?0x10cc31:0x10c701));
    suppression_113_menu_skip=(void *)(image+(game_114?0x10bf1a:0x10b9ea));
    suppression_113_collision_resume=(void *)(image+(game_114?0x2d63a5:0x2d5bf5));
    suppression_113_collision_skip=(void *)(image+(game_114?0x2d6566:0x2d5db6));
    suppression_113_collision_server_slot=(uintptr_t *)(image+globals->server);
    for(unsigned i=0;i<site_count;++i) {
        unsigned char bytes[sizeof collision];memset(bytes,0x90,sizeof bytes);
        bytes[0]=0xff;bytes[1]=0x25;memset(bytes+2,0,4);
        memcpy(bytes+6,&sites[i].bridge,sizeof sites[i].bridge);
        memcpy((void *)sites[i].address,bytes,sites[i].length);
    }
    for(unsigned i=site_count;i>0;--i) {
        struct Site *site=&sites[i-1];
        VirtualProtect((void *)site->address,site->length,site->protection,&ignored);
        FlushInstructionCache(GetCurrentProcess(),(void *)site->address,site->length);
    }
    return true;
}
