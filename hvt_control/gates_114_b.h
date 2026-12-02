/* 114-B native gate contracts. Three former inline gates are replaced by
   outlined CleanupForInactive and CmdFollowToggle safe hooks. */
extern void hvt_stub_114_b_drag(void);
void *hvt_return_114_b_drag;
static const unsigned char sig_114_b_drag[]={0x83,0xb9,0x00,0x01,0x00,0x00,0x02};
extern void hvt_stub_114_b_playable(void);
void *hvt_return_114_b_playable;
static const unsigned char sig_114_b_playable[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
extern void hvt_stub_114_b_roster(void);
void *hvt_return_114_b_roster;
static const unsigned char sig_114_b_roster[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
extern void hvt_stub_114_b_circle(void);
void *hvt_return_114_b_circle;
static const unsigned char sig_114_b_circle[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
extern void hvt_stub_114_b_constructor(void);
void *hvt_return_114_b_constructor;
static const unsigned char sig_114_b_constructor[]={0x44,0x39,0xa8,0x00,0x01,0x00,0x00};
extern void hvt_stub_114_b_count1(void);
void *hvt_return_114_b_count1;
static const unsigned char sig_114_b_count1[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_114_b_count2(void);
void *hvt_return_114_b_count2;
static const unsigned char sig_114_b_count2[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_114_b_rescue1(void);
void *hvt_return_114_b_rescue1;
static const unsigned char sig_114_b_rescue1[]={0x38,0x8b,0x20,0x15,0x00,0x00};
extern void hvt_stub_114_b_rescue2(void);
void *hvt_return_114_b_rescue2;
static const unsigned char sig_114_b_rescue2[]={0x44,0x38,0xab,0x20,0x15,0x00,0x00};
extern void hvt_stub_114_b_rescue3(void);
void *hvt_return_114_b_rescue3;
static const unsigned char sig_114_b_rescue3[]={0x40,0x38,0xae,0x20,0x15,0x00,0x00};
extern void hvt_stub_114_b_arrest1(void);
void *hvt_return_114_b_arrest1;
static const unsigned char sig_114_b_arrest1[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_114_b_arrest2(void);
void *hvt_return_114_b_arrest2;
static const unsigned char sig_114_b_arrest2[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_114_b_default_cuffed(void);
void *hvt_return_114_b_default_cuffed;
static const unsigned char sig_114_b_default_cuffed[]={0x41,0x80,0xbf,0x33,0x03,0x00,0x00,0x00};
extern void hvt_stub_114_b_default_surrender(void);
void *hvt_return_114_b_default_surrender;
static const unsigned char sig_114_b_default_surrender[]={0x41,0x80,0xbf,0x32,0x03,0x00,0x00,0x00};
extern void hvt_stub_114_b_default_type(void);
void *hvt_return_114_b_default_type;
static const unsigned char sig_114_b_default_type[]={0x8b,0x88,0x00,0x01,0x00,0x00};
extern void hvt_stub_114_b_arrest_complete(void);
void *hvt_return_114_b_arrest_complete;
static const unsigned char sig_114_b_arrest_complete[]={0x41,0x83,0xbe,0x38,0x01,0x00,0x00,0x01};
extern void hvt_stub_114_b_duplicate(void);
void *hvt_return_114_b_duplicate;
static const unsigned char sig_114_b_duplicate[]={0x44,0x8b,0x82,0x3c,0x01,0x00,0x00};
extern void hvt_stub_114_b_closest(void);
void *hvt_return_114_b_closest;
static const unsigned char sig_114_b_closest[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
extern void hvt_stub_114_b_path_entry(void);
void *hvt_return_114_b_path_entry;
static const unsigned char sig_114_b_path_entry[]={0x48,0x8b,0xd9,0x4c,0x8b,0xe2};
extern void hvt_stub_114_b_menu_type(void);
void *hvt_return_114_b_menu_type;
static const unsigned char sig_114_b_menu_type[]={0x44,0x8b,0xa8,0x00,0x01,0x00,0x00};
extern void hvt_stub_114_b_menu_surrender(void);
void *hvt_return_114_b_menu_surrender;
static const unsigned char sig_114_b_menu_surrender[]={0x41,0x80,0xb9,0x32,0x03,0x00,0x00,0x00};
extern void hvt_stub_114_b_menu_cuffed(void);
void *hvt_return_114_b_menu_cuffed;
static const unsigned char sig_114_b_menu_cuffed[]={0x40,0x38,0xbb,0x33,0x03,0x00,0x00};
extern void hvt_stub_114_b_path_done(void);
void *hvt_return_114_b_path_done;
static const unsigned char sig_114_b_path_done[]={0x48,0x8b,0xb4,0x24,0x50,0x60,0x00,0x00};
extern void hvt_stub_114_b_wheel(void);
void *hvt_return_114_b_wheel;
static const unsigned char sig_114_b_wheel[]={0x41,0x8b,0x85,0x24,0x02,0x00,0x00};
extern void hvt_stub_114_b_vip(void);
void *hvt_return_114_b_vip;
static const unsigned char sig_114_b_vip[]={0xe8,0x06,0x27,0x01,0x00};
void *hvt_wheel_done_114_b,*hvt_native_vip_114_b;
static Patch gates_114_b[]={
{0x131edb,sizeof sig_114_b_drag,sig_114_b_drag,hvt_stub_114_b_drag,&hvt_return_114_b_drag,{0},false},
{0xba75d,sizeof sig_114_b_playable,sig_114_b_playable,hvt_stub_114_b_playable,&hvt_return_114_b_playable,{0},false},
{0x1025a2,sizeof sig_114_b_roster,sig_114_b_roster,hvt_stub_114_b_roster,&hvt_return_114_b_roster,{0},false},
{0x16b944,sizeof sig_114_b_circle,sig_114_b_circle,hvt_stub_114_b_circle,&hvt_return_114_b_circle,{0},false},
{0xae6a7,sizeof sig_114_b_constructor,sig_114_b_constructor,hvt_stub_114_b_constructor,&hvt_return_114_b_constructor,{0},false},
{0x2dad4f,sizeof sig_114_b_count1,sig_114_b_count1,hvt_stub_114_b_count1,&hvt_return_114_b_count1,{0},false},
{0x2dad64,sizeof sig_114_b_count2,sig_114_b_count2,hvt_stub_114_b_count2,&hvt_return_114_b_count2,{0},false},
{0x2c6711,sizeof sig_114_b_rescue1,sig_114_b_rescue1,hvt_stub_114_b_rescue1,&hvt_return_114_b_rescue1,{0},false},
{0x2c67a8,sizeof sig_114_b_rescue2,sig_114_b_rescue2,hvt_stub_114_b_rescue2,&hvt_return_114_b_rescue2,{0},false},
{0x2abe36,sizeof sig_114_b_rescue3,sig_114_b_rescue3,hvt_stub_114_b_rescue3,&hvt_return_114_b_rescue3,{0},false},
{0x297d43,sizeof sig_114_b_arrest1,sig_114_b_arrest1,hvt_stub_114_b_arrest1,&hvt_return_114_b_arrest1,{0},false},
{0x2b711f,sizeof sig_114_b_arrest2,sig_114_b_arrest2,hvt_stub_114_b_arrest2,&hvt_return_114_b_arrest2,{0},false},
{0x99b30,sizeof sig_114_b_default_cuffed,sig_114_b_default_cuffed,hvt_stub_114_b_default_cuffed,&hvt_return_114_b_default_cuffed,{0},false},
{0x99b22,sizeof sig_114_b_default_surrender,sig_114_b_default_surrender,hvt_stub_114_b_default_surrender,&hvt_return_114_b_default_surrender,{0},false},
{0x99b12,sizeof sig_114_b_default_type,sig_114_b_default_type,hvt_stub_114_b_default_type,&hvt_return_114_b_default_type,{0},false},
{0x2b7267,sizeof sig_114_b_arrest_complete,sig_114_b_arrest_complete,hvt_stub_114_b_arrest_complete,&hvt_return_114_b_arrest_complete,{0},false},
{0x2bcf2b,sizeof sig_114_b_duplicate,sig_114_b_duplicate,hvt_stub_114_b_duplicate,&hvt_return_114_b_duplicate,{0},false},
{0x9f9e0,sizeof sig_114_b_closest,sig_114_b_closest,hvt_stub_114_b_closest,&hvt_return_114_b_closest,{0},false},
{0x2bf56d,sizeof sig_114_b_path_entry,sig_114_b_path_entry,hvt_stub_114_b_path_entry,&hvt_return_114_b_path_entry,{0},false},
{0xfd3de,sizeof sig_114_b_menu_type,sig_114_b_menu_type,hvt_stub_114_b_menu_type,&hvt_return_114_b_menu_type,{0},false},
{0xfd3f1,sizeof sig_114_b_menu_surrender,sig_114_b_menu_surrender,hvt_stub_114_b_menu_surrender,&hvt_return_114_b_menu_surrender,{0},false},
{0xfd490,sizeof sig_114_b_menu_cuffed,sig_114_b_menu_cuffed,hvt_stub_114_b_menu_cuffed,&hvt_return_114_b_menu_cuffed,{0},false},
{0x2bf6ea,sizeof sig_114_b_path_done,sig_114_b_path_done,hvt_stub_114_b_path_done,&hvt_return_114_b_path_done,{0},false},
{0xfe844,sizeof sig_114_b_wheel,sig_114_b_wheel,hvt_stub_114_b_wheel,&hvt_return_114_b_wheel,{0},false},
{0x2b70d5,sizeof sig_114_b_vip,sig_114_b_vip,hvt_stub_114_b_vip,&hvt_return_114_b_vip,{0},false},
};
static const unsigned callers_114_b[]={0x13154b,0x13105f,0x12e29d,0x12ec45,0x1304e4,0x12ddb5,0x135e62};
