#ifndef FFX_T4_H
#define FFX_T4_H

/* The primitives and keys of a menu track, the sequences of the overdrive windows, and functions of menu and abm. */

void TOBtlStartLimitTimer(void);
void TOBtlStopLimitTimer(void);
void TOBtlStandbyLimitTimer(void);
float TOBtlGetLimitTimerNowTime(void);
float TOBtlGetLimitTimerStartTime(void);

int memcmp(const void *a, const void *b, LIBC_SIZE(int) n);
void *memmove(void *dst, const void *source, LIBC_SIZE(int) count);

/* stick-rotation patterns (to_218A78.c): copied from the rodata object; the original was likely a local
   initialiser */
typedef struct DirSeq8 {
    s8 d[8];
} DirSeq8;
extern DirSeq8 g_TOBtlLuluLimitClockwiseSeq;
extern DirSeq8 g_TOBtlLuluLimitCounterClockwiseSeq;
extern char g_TOBtlLimitWinSeqDum225[];
extern char g_TOBtlAuronLimitSeqDum217[];
extern char g_TOBtlLuluLimitSeqDum209[];
extern char g_TOBtlLuluLimitSeqDum210[];
extern char g_TOBtlLuluLimitSeqDum211[];
extern char g_TOBtlLuluLimitSeqDum212[];
extern char g_TOBtlLuluLimitSeqBlulu[];
extern char g_TOBtlLuluLimitSeqBlulu2[];
extern char g_TOBtlLuluLimitSeqBgoodl[];

float NkzGetAuronLimitTime(int i);
float NkzGetTidusLimitTime(int i);
float NkzGetLuluLimitTime(int i);
void NkzSetLuluLimitTbl(int kind);
int NkzGetTidusLimitCursorSpeed(int i);
int NkzGetTidusLimitTargetWidth(int i);
extern char g_TOBtlTidusLimitSeqDum202[];
extern char g_TOBtlTidusLimitSeqDum2021[];
extern char g_TOBtlTidusLimitSeqDum203[];

extern s16 g_TOBtlWindowLayoutPosX; /* default list position */
extern s16 g_TOBtlWindowLayoutPosY;
extern s16 g_TOBtlWindowMinWidth; /* minimum frame right edge */
void TOBtlScanCommandWH(BattleMenuWindow *window);

extern int g_TOBtlWinFrameColor0;
extern int g_TOBtlWinFrameColor1;
void TOMkpMenuIcon(int x, int y, int icon);
void TOMkpMesValueType(int digits, int value, int x, int y, int clut);
void TOMkpScrollBar(int x, int y, int w, int h, int total, int page, int pos);
int MsGetCommandMP(int owner, BattleActionData *ent);
int TOCheckBtlCommandUse(int owner, int item);

/* The change of the language: the files that depend on it are read again, one step in each call. */
extern s32 g_TOSwapEnvNBState; /* step */
extern s32 g_TOSwapEnvLanguage;
extern s32 g_TOSwapEnvDone; /* done flag */
extern s32 g_TOSwapEnvBattleReadIdx;
extern u8 g_TOChangeMacroBuf[];
extern u8 g_TOSjisConvTable[];
extern char g_TOSwapEnvReadStateFmt[];
extern char g_TOSwapEnvCountFmt[];
void *TOGetFFXToAlbhedTblAdrs(void);
void TOSeqInitAllScene(int bank);

/* 2D draw primitives of a track. They stand in the command stream one behind the other; the length of each kind comes from
   g_TkMenuSceneOpLengthTable: rectangle and line 20 bytes, layout and message 24, function 32. All begin like UiPrim. */
#define UI_PRIM_HEAD \
    /* 0x00 */ u16 flags; /* the low 11 bits are the command (TRACK_RECT to TRACK_FUNCTION) */ \
    /* 0x02 */ u16 duration; /* frames */ \
    /* 0x04 */ u32 col0; /* RGBA, one byte per channel */ \
    /* 0x08 */ u32 col1; \
    /* 0x0C */ s16 x; \
    /* 0x0E */ s16 y;

typedef struct UiPrim {
    UI_PRIM_HEAD
} UiPrim;

typedef struct UiRectPrim { /* TOSeqDrawRect */
    UI_PRIM_HEAD
    /* 0x10 */ s16 w;
    /* 0x12 */ s16 h;
} UiRectPrim;

typedef struct UiLinePrim { /* TOMkpUiPrimLine */
    UI_PRIM_HEAD
    /* 0x10 */ s16 x2; /* end point */
    /* 0x12 */ s16 y2;
} UiLinePrim;

typedef struct UiLayoutPrim { /* TOMakePktSeqPrimLayout */
    UI_PRIM_HEAD
    /* 0x10 */ s16 scaleX; /* percent */
    /* 0x12 */ s16 scaleY;
    /* 0x14 */ u16 layout; /* window layout, from 0xC8 with other banks */
    /* 0x16 */ u16 pad16;
} UiLayoutPrim;

/* The members that are only blended and never read are named after their offset. */
typedef struct UiMessagePrim { /* TOMakePktSeqPrimMes, draws a test string */
    UI_PRIM_HEAD
    /* 0x10 */ s16 p10;
    /* 0x12 */ s16 p12;
    /* 0x14 */ s16 p14;
    /* 0x16 */ s16 pad16;
} UiMessagePrim;

typedef struct UiFunctionPrim { /* TOMakePktSeqPrimFunc */
    UI_PRIM_HEAD
    /* 0x10 */ s16 p10;
    /* 0x12 */ s16 p12;
    /* 0x14 */ s16 p14;
    /* 0x16 */ s16 p16;
    /* 0x18 */ s16 p18;
    /* 0x1A */ s16 pad1A;
    /* 0x1C */ s16 chr; /* for TOBtlDrawChangeSeqAnm0 */
    /* 0x1E */ s16 p1E;
} UiFunctionPrim;

/* A primitive in the stream, read as the kind that its command says. */
typedef union UiKey {
    UiPrim prim;
    UiRectPrim rect;
    UiLinePrim line;
    UiLayoutPrim layout;
    UiMessagePrim message;
    UiFunctionPrim function;
} UiKey;

#define UI_PRIM_KIND 0x7FF
#define UI_PRIM_EASE 0x7000 /* easing of the blend, see MenuScene_KeyEase */
enum { UI_EASE_LINEAR = 0x1000, UI_EASE_LATE = 0x2000 /* fast at the end */, UI_EASE_EARLY = 0x3000 /* slow at the end */, UI_EASE_COSINE = 0x4000 };
#define UI_PRIM_SCREEN 0x8000 /* add the screen offset g_TkMenuSceneOffsetX/g_TkMenuSceneOffsetY */

/* blend between key values v and w: t == 1 gives v */
#define UI_LERP(v, w, t) ((w) == (v) ? (v) : (int)((w) * (1.0f - (t)) + (v) * (t)))

extern s32 g_TkMenuSceneOffsetX; /* screen offset x */
extern s32 g_TkMenuSceneOffsetY; /* screen offset y */
void TOSeqDrawRect(UiRectPrim *prim);
void TOMkpUiPrimLine(UiLinePrim *prim);
void TOMakePktSeqPrimLayout(UiLayoutPrim *prim);
void TOMakePktSeqPrimMes(UiMessagePrim *prim);
void TOMakePktSeqPrimFunc(UiFunctionPrim *prim);

/* group of animation tracks: count, then the tracks */
typedef struct MenuTrackGroup {
    s32 count;
    MenuTrack tracks[0];
} MenuTrackGroup;

void MenuScene_KeyLerp(u16 flags, UiKey *from, UiKey *to, float ratio);
float cosf(float x);
float MenuScene_KeyEase(u16 mode, int remaining, int duration);

/* Width of the frame on the four sides of a message window, indexed by MenuSlot.style */
typedef struct R4Frame {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} R4Frame;
extern R4Frame g_TOMessageWindowFrameTable[];

/* Limit of a window position; the upper bound is tested first. */
#define MENU_CLAMP(v, lo, hi) ((v) > (hi) ? (hi) : (v) < (lo) ? (lo) : (v))

/* Functions that TOBtlSetCallback puts into a BattleMenuWindow, except the first two */
int MsCheckLeftWindow(int id);
void TOInitGilInput(int limit);
int TOOpenBtlWinMain(BattleMenuWindow *window);
int TODrawWaitBtlWinMain(BattleMenuWindow *window);
int TOOpenBtlWinRight(BattleMenuWindow *window);
int TODrawWaitBtlWinRight(BattleMenuWindow *window);
int TOOpenBtlWinLeft(BattleMenuWindow *window);
int TODrawWaitBtlWinLeft(BattleMenuWindow *window);
int TOOpenBtlWinSub(BattleMenuWindow *window);
int TODrawWaitBtlWinSub(BattleMenuWindow *window);
int TOOpenBtlWinWeapon(BattleMenuWindow *window);
int TODrawWaitBtlWinWeapon(BattleMenuWindow *window);
int TOOpenBtlWinSummon(BattleMenuWindow *window);
int TODrawWaitBtlWinSummon(BattleMenuWindow *window);
int TOInitBtlWinChange(BattleMenuWindow *window);
int TODrawWaitBtlWinChange(BattleMenuWindow *window);
int TOOpenBtlWinPrepare(BattleMenuWindow *window);
int TODrawWaitBtlWinPrepare(BattleMenuWindow *window);
int TOOpenBtlWinInputGil(BattleMenuWindow *window);
int TOWaitBtlWinInputGil(BattleMenuWindow *window);
int TODrawWaitBtlWinInputGil(BattleMenuWindow *window);
int TOOpenBtlLimitBreak(BattleMenuWindow *window);


void TODrawPlainTextStyle(u8 *text, int x, int y, u8 clut);
void TOBtlAddCursorQueue(int kind, s16 x, s16 y);

void TOMkpButtonIcon(int id, int x, int y);

/* Packet of an image transfer: GIF tag, BITBLTBUF, TRXPOS, TRXREG, TRXDIR (A+D); for an upload also the IMAGE tag */
extern u64 g_TOGsCopyPacket[24];

extern char g_TOMeswinSrcFileName[];
void TODVDFileRead(int group, int id, void *buf);

extern s8 g_TOMovieMessageEnable;
extern s8 g_TOMovieMessageFlagB;
extern s8 g_TOMovieMessageFlagC;
extern void *g_TOMovieMsgImageBuf;
void TOClearMessageSlot(int id);
void TOSetMessageWindowMode(s32 mode);

extern char g_TONumberQueueFmt[];

int TOMkpPlainDrawRegs(void); /* no return value */

void MsGetChrTargetPos(int id, s32 *x, s32 *y);
void TOMkpSetEnvWindowSheet(void);

void TOMkpSetEnvSubFont(void);

int MenuScene_TrackStep(u8 *root, MenuTrackGroup *group, MenuTrack *track, s32 *commands);
int TkMenuExecScene(int bank, int handle);
int TkMenuGetSceneHandle(int bank, const char *name);
int strcmp(const void *a, const void *b);

#endif
