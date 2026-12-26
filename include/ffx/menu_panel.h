#ifndef FFX_S4_H
#define FFX_S4_H

/* Debug switches of the battle, the overdrive windows of Tidus, Auron and Lulu, the Libra window, and functions of
 * menu and battle. */


/* Debug settings of the battle, set and read by script opcodes in battle_1EA000.c; the last one is part of the save data */
extern s8 g_BtlDebugNoDamageMonster;
extern s8 g_BtlDebugNoDamageParty;
extern s8 g_BtlAutoOff;
extern s8 g_BtlDebugTrace;
extern s8 g_BtlDebugFreeMp;
extern s8 g_BtlDebugNoVariance;
extern s8 g_BtlDebugNoCrit;
extern s8 g_BtlDebugAlwaysHit;
extern s8 g_BtlDebugNoCost;
extern s8 g_BtlDebugAlwaysCrit;
extern s8 g_BtlDebugDamage1;
extern s8 g_BtlDebugDamage10000;
extern s8 g_BtlDebugDamage100000;
extern s8 g_BtlDebugRareSteal;
extern s8 g_BtlDebugApX100;
extern s8 g_BtlDebugGilX100;
extern s8 g_BtlNoOverkill;
extern s8 g_BtlMenuSkipAll;
extern u8 g_BtlFirstAttackSet;
extern u8 g_SavePartySlot0Weapon;

/* colour/alpha pairs for the four draw styles of TOAdpShapeByKind */
extern int g_TOSeqShapeKindGroup0ColorA;
extern int g_TOSeqShapeKindGroup0ColorB;
extern int g_TOSeqShapeKindGroup1ColorA;
extern int g_TOSeqShapeKindGroup1ColorB;
extern int g_TOSeqShapeKindGroup2ColorA;
extern int g_TOSeqShapeKindGroup2ColorB;
extern int g_TOSeqShapeKindGroup3ColorA;
extern int g_TOSeqShapeKindGroup3ColorB;

/* Characters that a routine of the menu names by number */
enum { PARTY_TIDUS = 0, PARTY_AURON = 2, PARTY_LULU = 5, PARTY_RIKKU = 6 };

/* BattleActionData.overdriveKind for the characters with an input window */
#define LIMIT_KIND(character, level) (((level) + 2) << 4 | (character))

/* State of the windows of Tidus and Auron */
enum {
    LIMIT_WIN_CLOSED = 0,
    LIMIT_WIN_START = 1,
    LIMIT_WIN_OPENING = 2,
    LIMIT_WIN_STANDBY = 3,
    LIMIT_WIN_INPUT = 4,
    LIMIT_WIN_SUCCESS = 5,
    LIMIT_WIN_SUCCESS_SCENE = 6,
    LIMIT_WIN_FAILURE = 7,
    LIMIT_WIN_STOP_SCENES = 8,
    LIMIT_WIN_CLOSE = 9,
    LIMIT_WIN_REPORT = 10 /* the result goes to the battle code */
};

/* State of the window of Lulu */
enum {
    LULU_WIN_CLOSED = 0,
    LULU_WIN_START = 1,
    LULU_WIN_OPENING = 2,
    LULU_WIN_START_TIMER = 3,
    LULU_WIN_INPUT = 4,
    LULU_WIN_5 = 5, /* never set */
    LULU_WIN_REPORT = 6,
    LULU_WIN_CLOSE = 7,
    LULU_WIN_STOP_SCENES = 8,
    LULU_WIN_END = 9
};

/* Work of the overdrive windows (src/game/menu/to/to_218A78.c). */
typedef struct TidusLimitWindow { /* g_TOBtlTidusLimitWin */
    s16 state; /* LIMIT_WIN_... */
    s16 x;
    s16 y;
    s16 width;
    s16 targetLeft; /* the cursor must stop between these */
    s16 targetRight;
    s16 targetWidth;
    s16 cursorX;
    s16 cursorSpeed;
    u8 pad12[2];
    s32 targetColor;
} TidusLimitWindow;

typedef struct LuluLimitWindow { /* g_TOBtlLuluLimitWin */
    s16 state; /* LULU_WIN_... */
    s16 x;
    s16 y;
    s16 width;
    s32 color0;
    s32 color1;
    s16 countX;
    s16 countY;
    s16 fill;
    u8 turns; /* full stick turns so far; begins with the first number of g_TOBtlLuluLimitThresholdTbl */
    u8 casts; /* number of spells */
    u8 pad18;
    s8 seq[16]; /* last stick directions, LULU_STICK_... */
    s8 seqCount;
    u8 pad2A[2];
} LuluLimitWindow;

typedef struct AuronLimitWindow { /* g_TOBtlAuronLimitWin */
    s16 state; /* LIMIT_WIN_... */
    s16 x;
    s16 y;
    s16 h6;
    s16 position; /* next button to press */
    u8 padA[2];
    s32 buttonCount;
    u16 *buttons; /* ends with 0xFFFF */
} AuronLimitWindow;

extern AuronLimitWindow g_TOBtlAuronLimitWin;
extern TidusLimitWindow g_TOBtlTidusLimitWin;
extern LuluLimitWindow g_TOBtlLuluLimitWin;

void TOMkpShapeThreePartBar(int x, int y, int w);
void TOMkpBtlLimitLuluMidareCounter(int value, int x, int y, u32 rgba);
void TODrawBoxXYWHC2FW(int x, int y, int w, int h, u32 leftColor, u32 fullColor, int maxw);

u16 *MsGetSaveWindow(int id, int mode, s32 *count);
void TOMkpPadButtonData(int buttons, int x, int y);

/* LibraState.phase */
enum {
    LIBRA_CLOSED = 0,
    LIBRA_START = 1,
    LIBRA_OPENING = 2,
    LIBRA_OPEN = 3,
    LIBRA_WAIT = 4, /* for the circle button */
    LIBRA_DONE = 5, /* stays open until TOBtlLibraSetState6 */
    LIBRA_CLOSE = 6,
    LIBRA_STOP_SCENE = 7,
    LIBRA_END = 8
};

extern s16 g_TOBtlLibraWinRectX;
extern s16 g_TOBtlLibraWinRectY;
extern char g_TOBtlLibraSeqBlib[]; /* string in rodata */

void TOPlaceMessageWindow(int id, int x, int y, int w, int h);
void _TOBtlDrawLibraLeft(int x, int y);
void _TOBtlDrawLibraRight(int x, int y);

extern u8 g_TOFont0PixelBuf[];
extern u8 g_TOFontPixelBuf[];
extern s8 g_TOFont0Widths[];
extern s8 g_TOFont1Widths[];
extern s8 g_TOFont2Widths[];
extern s8 g_TOFont3Widths[];
extern s8 g_TOFont4Widths[];

extern s8 g_TOBtlAuronLimitSuccess;
extern s8 g_TOBtlTidusLimitSuccess;
extern char g_TOBtlAuronLimitSeqBauro[];
extern char g_TOBtlAuronLimitSeqBauro2[];
extern char g_TOBtlTidusLimitSeqBtidu[];
int MsMenuLimitSetRequest(int a, int b, float x, float y);
/* Sounds of SndPlayClick, the numbers of menu_sound.h without the highest bit */
enum {
    BTL_SE_CURSOR = 1, /* also the choice of an entry */
    BTL_SE_OPEN = 2,   /* the first command window of a turn */
    BTL_SE_ERROR = 3,
    BTL_SE_CANCEL = 4,
    BTL_SE_LIMIT_SUCCESS = 0x68,
    BTL_SE_LIMIT_MISS = 0x69
};
void SndPlayClick(u32 a);

void TOBtlLoadTargetLists(void);
void TOBtlCtrlStatusWin(void);
void TOBtlCtrlEnemyLimit(void);
void TOBtlCtrlLibraWindow(void);
void TOBtlCtrlLimitTimer(void);
void TOBtlCtrlAuronLimitWindow(void);
void TOBtlCtrlTidusLimitWindow(void);
void TOBtlCtrlLuluLimitWindow(void);
void TOBtlCtrlActiveChrCursor(void);
void TOBtlResetCursorQueue(void);
void TOBtlCtrlHelpWin(void);
void TOBtlCtrlInfoWin(void);
void TOBtlCtrlInfoWinMes(void);
void TOControlMsSetMenuCommand(void);

/* The right half of the Libra window, _TOBtlDrawLibraRight: the character (the address of g_TOBtlLibraState.info.character), and where
 * its description stands. */
extern s16 g_TOBtlLibraChr;
extern s16 g_TOBtlLibraRightRectX, g_TOBtlLibraRightRectY, g_TOBtlLibraRightRectW, g_TOBtlLibraRightRectH;

#endif
