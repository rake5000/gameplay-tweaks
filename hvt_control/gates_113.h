// Evidence: 1.13 GameInput::Button2_Drag, after native owner-mask bit test.
#define RVA_113_HOSTAGE_DRAG 0x13ab23
static const unsigned char sig_113_hostage_drag[]={0x83,0xb9,0x00,0x01,0x00,0x00,0x02};
extern void hvt_stub_113_30(void);
void *hvt_return_113_30;
// Partial port only. Do not install these sites until the entire layout is verified.
extern void hvt_stub_113_playable(void);
void *hvt_return_113_playable;
static const unsigned char sig_113_playable[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
extern void hvt_stub_113_18(void);
void *hvt_return_113_18;
static const unsigned char sig_113_18[]={0x83,0xb8,0x00,0x01,0x00,0x00,0x00};
extern void hvt_stub_113_6(void);
void *hvt_return_113_6;
static const unsigned char sig_113_6[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_113_7(void);
void *hvt_return_113_7;
static const unsigned char sig_113_7[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_113_8(void);
void *hvt_return_113_8;
static const unsigned char sig_113_8[]={0x38,0x9f,0x20,0x15,0x00,0x00};
extern void hvt_stub_113_9(void);
void *hvt_return_113_9;
static const unsigned char sig_113_9[]={0x80,0xbf,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_113_10(void);
void *hvt_return_113_10;
static const unsigned char sig_113_10[]={0x80,0xbf,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_113_11(void);
void *hvt_return_113_11;
static const unsigned char sig_113_11[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_113_12(void);
void *hvt_return_113_12;
static const unsigned char sig_113_12[]={0x80,0xbb,0x20,0x15,0x00,0x00,0x00};
extern void hvt_stub_113_13(void);
void *hvt_return_113_13;
static const unsigned char sig_113_13[]={0x41,0x80,0xbe,0x33,0x03,0x00,0x00,0x00};
extern void hvt_stub_113_21(void);
void *hvt_return_113_21;
static const unsigned char sig_113_21[]={0x83,0xbd,0x38,0x01,0x00,0x00,0x01};
extern void hvt_stub_113_22(void);
void *hvt_return_113_22;
static const unsigned char sig_113_22[]={0x41,0x80,0xbe,0x32,0x03,0x00,0x00,0x00};
extern void hvt_stub_113_23(void);
void *hvt_return_113_23;
static const unsigned char sig_113_23[]={0x8b,0x88,0x00,0x01,0x00,0x00};
extern void hvt_stub_113_27(void);
void *hvt_return_113_27;
static const unsigned char sig_113_27[]={0x8b,0x80,0x3c,0x01,0x00,0x00};

// Verified instruction boundaries only; no partial table is installed.
static Patch gates_113[]={
{RVA_113_HOSTAGE_DRAG,sizeof(sig_113_hostage_drag),sig_113_hostage_drag,hvt_stub_113_30,&hvt_return_113_30,{0},false},
{0xbc78d,sizeof(sig_113_playable),sig_113_playable,hvt_stub_113_playable,&hvt_return_113_playable,{0},false},
{0xf5969,sizeof(sig_113_18),sig_113_18,hvt_stub_113_18,&hvt_return_113_18,{0},false},
{0x2f432a,sizeof(sig_113_6),sig_113_6,hvt_stub_113_6,&hvt_return_113_6,{0},false},
{0x2f433e,sizeof(sig_113_7),sig_113_7,hvt_stub_113_7,&hvt_return_113_7,{0},false},
{0x2dd590,sizeof(sig_113_8),sig_113_8,hvt_stub_113_8,&hvt_return_113_8,{0},false},
{0x2dd61b,sizeof(sig_113_9),sig_113_9,hvt_stub_113_9,&hvt_return_113_9,{0},false},
{0x2dd729,sizeof(sig_113_10),sig_113_10,hvt_stub_113_10,&hvt_return_113_10,{0},false},
{0x2ab203,sizeof(sig_113_11),sig_113_11,hvt_stub_113_11,&hvt_return_113_11,{0},false},
{0x2ceeaf,sizeof(sig_113_12),sig_113_12,hvt_stub_113_12,&hvt_return_113_12,{0},false},
{0x95b06,sizeof(sig_113_13),sig_113_13,hvt_stub_113_13,&hvt_return_113_13,{0},false},
{0x2cefe1,sizeof(sig_113_21),sig_113_21,hvt_stub_113_21,&hvt_return_113_21,{0},false},
{0x95af8,sizeof(sig_113_22),sig_113_22,hvt_stub_113_22,&hvt_return_113_22,{0},false},
{0x95ae8,sizeof(sig_113_23),sig_113_23,hvt_stub_113_23,&hvt_return_113_23,{0},false},
{0x2d42e3,sizeof(sig_113_27),sig_113_27,hvt_stub_113_27,&hvt_return_113_27,{0},false},
};
