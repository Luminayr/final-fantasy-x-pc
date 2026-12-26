#ifndef FFX_V4_H
#define FFX_V4_H

/* Shapes of the menu by number, limit bars, layouts of the button marks, and functions of menu, battle and chr. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"

/* scenes at the choice of an overdrive (to_212EA8.c) */
extern char g_TOBtlLimitBreakSeqBevent[];
extern char g_TOBtlLimitBreakSeqBeventlay[];
extern char g_TOBtlLimitBreakSeqBlimit[];
extern char g_TOBtlLimitBreakSeqBlimitlay[];
extern char g_TOBtlLimitBreakSeqBtwo[];
extern char g_TOBtlLimitBreakSeqBtwolay[];

extern s8 g_TOBtlInfoWinMesOpen;
/* popup window rectangle (follows the four BattleMessagePopup records at g_TOBtlInfoWinMesPopups) */
extern s16 g_TOBtlInfoWinMesScissorX1;
extern s16 g_TOBtlInfoWinMesScissorY1;
extern s16 g_TOBtlInfoWinMesScissorX2;
extern s16 g_TOBtlInfoWinMesScissorY2;
void TODrawScissorXY2(int x0, int y0, int x1, int y1);


struct TOMsgWindow;
s32 _TOWaitMessageWaitNormal(struct TOMsgWindow *win);
void TOTextScrollTick(struct TOMsgWindow *window);

int AtelGetHyoukaMenuEnable(void);
void TOTransTextureMenu(void);
void TOSeqBuffFlashScene(int bank);
void TkMenuStart(int request);
void TOSwapInternationalMessageWindow(void);
extern s32 g_TOMenuOpenEnglish;

/* id lists filled from TOGetSaveWindow (to_21D048.c) */
extern s32 g_TOBtlAllyCount;
extern u16 g_TOBtlAllyIds[];
extern s32 g_TOBtlEnemyCount;
extern u16 g_TOBtlEnemyIds[];

/* Handlers of a message window, one record for each TOMsgWindow.type; TOInitMessageCallBack copies them into the window. */
typedef struct V4MenuDef {
    MessageHandler fn[5];
    MessageHandler draw;
    MessageHandler initText;
    MessageHandler initWindow;
    u8 pad20[4];
} V4MenuDef;
extern const V4MenuDef g_TOMessageCallbackTable[];
s32 TOGetMessageWindowMode(void);
s32 _TODrawMovieMessageWaitNamesp(struct TOMsgWindow *win);

extern s16 g_TOBtlHelpMesWH[]; /* text size (w, h) of g_TOBtlHelpMesText */
extern s16 g_TOBtlHelpMesHeight; /* height half of the pair above (passed separately to _TOGetMessageWH) */

int MsSetVoice(int id, int a, int b, Actor *c, int *d);

/* Overdrive gauge of an enemy: the drawn width grows by 6 per frame up to targetWidth (TOBtlCtrlEnemyLimit). */
typedef struct BtlLimitBar {
    s32 targetWidth;
    s32 width;
    u8 pad8[8];
} BtlLimitBar;
extern BtlLimitBar g_TOBtlEnemyLimitBars[];
extern s16 g_TOBtlGaugeFillW;
int MsGetChrLimitBarFlag(int id);

void *TODVDFileReadAuto(int group, int id);
extern struct MacroDic *g_TOMacroDicFile; /* the dictionary file MacroDic_Load read last */

typedef struct V4Rect4 {
    s16 v[4];
} V4Rect4;

/* place, width and colors of the help window and its plate, set by TOSeqInitParam from the data of the scenes */
extern s16 g_TOHelpWinX;
extern s16 g_TOHelpWinY;
extern s16 g_TOHelpWinW;
extern s32 g_TOHelpWinColor0;
extern s32 g_TOHelpWinColor1;
extern s16 g_TOHelpPlateX;
extern s16 g_TOHelpPlateY;
extern s16 g_TOHelpPlateW;

void TOTransTexture(void);

int MsGetCommandTarget2(int id, int a, int b, int c);
/* debug format strings (rodata) */
extern char g_MsCommandTargetDebugFmt[];
extern char g_MsCommandTargetIdFmt[];
extern char g_MsCommandScriptTargetNewlineStr[];

extern char g_TOFmtFixed2[]; /* number format string */

extern s32 g_TOSeqWindowColor0; /* window colours */
extern s32 g_TOSeqWindowColor1;

sptr MovieGetMsgWorkBase(void);
int MovieGetMsgWorkSize(void);
void TOTransImageLH(void *dst, int sbp, int psm, int x, int y, int w, int h);
/* message picture over a movie (to_20D058.c) */
extern sptr g_TOMovieMsgWorkBase;
extern s32 g_TOMovieMsgWorkSize;
extern s32 g_TOMovieMsgImageBufSize;
extern sptr g_TOMovieMsgPktBuf;
extern s32 g_TOMovieMsgPktBufSize;
extern s16 g_TOMovieMessageX;
extern s16 g_TOMovieMessageY;

void TOApplyMacroCommandBaseType(int id);
void TOSetMacroCommandBaseType(int id, int index, int type);
void TOSetMacroCommandNumber(int id, int index, MenuMacroValue value);
extern u8 *g_BtlEndLegendText;

/* icon tables copied to the stack by TOBtlDrawInfoWinElementLamp */
extern V4Rect4 g_TOBtlElementLampIconShapeIds;
extern V4Rect4 g_TOBtlElementLampOffShapeIds;

extern char g_MsSePlayDebugFmt[];

void *TOAddPktShapeXYWHC2(void *list, int id, int x, int y, int w, int h, u32 leftColor, u32 rightColor);

void TOFuncPadMessageInputValue(int id);

extern V4Rgba4 g_TOFontNumberSymbolChars; /* replacement characters for '-', '.', '/' (TONumberFontString) */

/* initialisers in to_21D048.c */
void TOBtlInitTargetWork(int owner, int commandId);
int TOBtlMakeTargetListBit(void);
void TOBtlMakeTargetGroupBit(void);
void TOBtlMakeTargetChrStatusBit(void);
void TOBtlMakeTargetCommandBit(void);
int TOBtlMakeTargetTargetBit(void); /* no return value */
extern s32 g_TOBtlTwoSelectMode;

/* Shape numbers of the TOAdp... and TOMkpShape... functions. Below 0xC8 and from _A2 the shapes of g_TOShapeBank0, from _B those of
 * g_TOShapeBank1, from _C those of g_TOShapeBank2, see TOGetEasyShapeAdrs. */
enum {
    MENU_SHAPE_SHEET_A2 = 0xC8, MENU_SHAPE_SHEET_B = 0x190, MENU_SHAPE_SHEET_C = 0x258,

    /* window frame: the top left corner, and the parts that are stretched */
    MENU_SHAPE_WINDOW_TOP_LEFT = 0xC8, MENU_SHAPE_WINDOW_TOP = 0xC9,
    MENU_SHAPE_WINDOW_LEFT = 0xCA, MENU_SHAPE_WINDOW_BODY = 0xCB,

    /* window frame of the battle, in order of the columns */
    MENU_SHAPE_BTL_WINDOW_TOP_LEFT = 0x190, MENU_SHAPE_BTL_WINDOW_LEFT = 0x191, MENU_SHAPE_BTL_WINDOW_BOTTOM_LEFT = 0x192,
    MENU_SHAPE_BTL_WINDOW_TOP = 0x193, MENU_SHAPE_BTL_WINDOW_BODY = 0x194, MENU_SHAPE_BTL_WINDOW_BOTTOM = 0x195,
    MENU_SHAPE_BTL_WINDOW_TOP_RIGHT = 0x196, MENU_SHAPE_BTL_WINDOW_RIGHT = 0x197, MENU_SHAPE_BTL_WINDOW_BOTTOM_RIGHT = 0x198,

    /* Plates. TODrawMenuPlateXYWC2_Rfix stretches the first shape (_BAR) and puts the second, a torn right end (_END), behind it.
     * TOMkpShapePair draws the first as it is and stretches the second (_BAR), also where that shows a torn end (0xD3). */
    MENU_SHAPE_CHR_PLATE_BAR = 4, MENU_SHAPE_CHR_PLATE_END = 5,   /* a character: name, HP and MP, or the AP after a battle */
    MENU_SHAPE_HELP_PLATE_BAR = 6, MENU_SHAPE_HELP_PLATE_END = 7, /* g_TOHelpPlateX, behind the help text */
    MENU_SHAPE_HELP_WINDOW_BAR = 0x45, MENU_SHAPE_HELP_WINDOW_END = 0x46, /* g_TOHelpWinX */
    MENU_SHAPE_PLACE_SUB_PLATE_A2 = 0xD2, MENU_SHAPE_PLACE_SUB_PLATE_BAR_A2 = 0xD3, /* g_TkMenuMainPlateAX, named after g_TOSeqKeyRectPlaceSubPlt */
    MENU_SHAPE_PLACE_PLATE_A2 = 0xD8, MENU_SHAPE_PLACE_PLATE_BAR_A2 = 0xD9,         /* g_TkMenuMainPlateBX, after g_TOSeqKeyRectPlacePlt; also behind the row of commands, in the config menu and the weapon shop */

    MENU_SHAPE_ROW_LINE_A2 = 0xD7,                                /* a thin black line under a row (MENU_SHAPE_ROW_PLATE) of equipment, abilities or items */
    MENU_SHAPE_ROW_LINE_VALUE_A2 = 0x10A, MENU_SHAPE_ROW_LINE_COUNT_A2 = 0x10B, /* the same with a large and a small round spot at its end, for a value and for a number of items */
    MENU_SHAPE_ROW_LINE_PRICE_A2 = 0xD4,                          /* the same on the rows of a shop, with a light box for the price */
    MENU_SHAPE_TARGET_PLATE_BAR_A2 = 0xE5, MENU_SHAPE_TARGET_PLATE_END_A2 = 0xE6, MENU_SHAPE_TARGET_LINE = 0x52, /* whom an item or ability is used on */
    MENU_SHAPE_GIL_PLATE_A2 = 0xD5, MENU_SHAPE_GIL_A2 = 0xD6,     /* behind an amount of gil, the second at g_TkBtlEndSeqPosGilshape2 */

    /* bars of three parts, the middle one is stretched */
    MENU_SHAPE_CHOICE_BAR_LEFT_A2 = 0xE2, MENU_SHAPE_CHOICE_BAR_A2 = 0xE3, MENU_SHAPE_CHOICE_BAR_RIGHT_A2 = 0xE4, /* a chosen menu entry */
    MENU_SHAPE_LIMIT_BAR_LEFT = 0x1F4, MENU_SHAPE_LIMIT_BAR = 0x1F5, MENU_SHAPE_LIMIT_BAR_RIGHT = 0x1F6, /* overdrives of Tidus and Lulu */

    /* Labels: each stands beside the numbers it names */
    MENU_SHAPE_HP = 0x21, MENU_SHAPE_MP = 0x22, MENU_SHAPE_SPHERE_LEVEL = 0x3F,
    MENU_SHAPE_AP = 0x23,                                         /* at the AP that a character still gets after a battle */
    MENU_SHAPE_LEVEL_FLASH_0_A2 = 0xFA,                           /* three pictures over a sphere level that has gone up */
    MENU_SHAPE_HELP_LABEL = 0x3E,                                 /* on the help window */
    MENU_SHAPE_CHR_PLATE_LINE = 0x1F,                             /* over the whole width at the plate of a character */
    MENU_SHAPE_PLACE = 0x27,                                      /* on the plate with the name of the place */
    MENU_SHAPE_NOTICE_A2 = 0xF3,                                  /* in front of a notice (PROMPT_ICON) or of a hint at the top of a screen */
    MENU_SHAPE_OWNED_A2 = 0xFD, MENU_SHAPE_COUNT_A2 = 0xFF,       /* one round spot, for how many of an item are owned; two with an arrow, before and after */
    MENU_SHAPE_LIMIT_GAUGE_A2 = 0x108,                            /* on the overdrive page of the status screen, at the gauge */
    MENU_SHAPE_PAUSE = 0x1FD,                                     /* in the middle of the screen, TkMenuPause */

    /* battle */
    MENU_SHAPE_STATUS_MARK = 0x199, MENU_SHAPE_STATUS_MARK_BAR = 0x19A, /* row of the status window on turn or aimed at */
    MENU_SHAPE_CTB_CURSOR = 0x1AD, MENU_SHAPE_CTB_CURSOR_TOP = 0x1AE,   /* target in the turn list; the first in the cursor color */
    MENU_SHAPE_CTB_MORE_ABOVE = 0x1B6, MENU_SHAPE_CTB_MORE_BELOW = 0x1B7,
    MENU_SHAPE_FACE_0 = 0x1B8,                                    /* and the character number, up to 7 */
    MENU_SHAPE_FACE_SUMMON = 0x1C0, MENU_SHAPE_FACE_ENEMY_SUMMON = 0x1C1, /* S, blue for all aeons, red for those of an opponent */
    MENU_SHAPE_FACE_6_EARLY = 0x1D4,                              /* character 6 before scenario 0x434 */
    MENU_SHAPE_FACE_BOSS = 0x1C2, MENU_SHAPE_FACE_BOSS_0 = 0x1C3, MENU_SHAPE_FACE_LETTER_0 = 0x1CB, /* ..._0: and the icon number */
    MENU_SHAPE_FACE_CID = 0x1D3,
    MENU_SHAPE_CTB_FIRST_ARROW = 0x1D8,                           /* points at the first face of the turn list */
    MENU_SHAPE_CTB_TARGET = 0x1D6,                                /* empty picture, drawn for each chosen target beside the screen, see TOBtlDrawCtbWindow */
    MENU_SHAPE_CHANGE_TITLE = 0x1AC,                             /* Switch: over the list of characters to change to */
    MENU_SHAPE_LIBRA_STRENGTH = 0x1F8, MENU_SHAPE_LIBRA_MAGIC = 0x1F9,

    /* digits, ten in a row: TOMkpBtlRatioNumber, where the colon stands for the decimal point, and TOMkpBtlLimitLuluMidareCounter */
    MENU_SHAPE_RATIO_COLON = 0x1DF, MENU_SHAPE_RATIO_0 = 0x1E0, MENU_SHAPE_COUNTER_0 = 0x1EA
};
/* The same shape by its other number: n and n + 0xC8 have the same parts and the same texture (TOAdpEasyShapeXYWHC2). */
#define MENU_SHAPE_A2(shape) (MENU_SHAPE_SHEET_A2 + (shape))

/* Cells of the texture with the headings (TOAdpMenuSheetCell, the ...DrawSheetCellPlate functions), named after the lists they stand
 * over. The words in the comments are those of the English sheet. */
enum {
    MENU_HEAD_EQUIP = 6, MENU_HEAD_ABILITY = 7,
    MENU_HEAD_KAIZOU_ITEM = 8, /* Items Needed */
    MENU_HEAD_STOCK = 9,       /* Stock, over a number of items: in the item shop those at hand, also at the needed item for customizing */
    MENU_HEAD_BTLEND_AP = 10, MENU_HEAD_BTLEND_ITEM = 11, MENU_HEAD_BTLEND_GIL = 12,
    MENU_HEAD_BTLEND_KEEP = 13, MENU_HEAD_BTLEND_DISCARD = 14, /* Keep and Discard, the two sides of the swap page */
    MENU_HEAD_SUMMON_LEARN = 15, MENU_HEAD_SUMMON_RAISE = 17, /* Ability to Learn, Attribute to Raise: of an aeon */
    MENU_HEAD_NEEDED_ITEM = 16,                               /* Item Cost: for the ability or value */
    MENU_HEAD_SHOP_EQUIPPED = 18, MENU_HEAD_SHOP_CHOSEN = 19, /* Abilities Equipped, Abilities: of the two pieces that are compared */
    MENU_HEAD_SHOP_TOTAL = 20  /* Total, over the gil */
};

/* Shapes of the pad buttons for the TOMkpShape... functions. Where the directions are shown all four are drawn, ..._ON those that
 * are pressed. _CONFIRM and _CANCEL are named after what the buttons do: on the European sheet they show the blue cross and the red
 * circle. */
enum {
    MENU_SHAPE_PAD_UP = 0x258, MENU_SHAPE_PAD_UP_ON = 0x259,
    MENU_SHAPE_PAD_RIGHT = 0x25A, MENU_SHAPE_PAD_RIGHT_ON = 0x25B,
    MENU_SHAPE_PAD_DOWN = 0x25C, MENU_SHAPE_PAD_DOWN_ON = 0x25D,
    MENU_SHAPE_PAD_LEFT = 0x25E, MENU_SHAPE_PAD_LEFT_ON = 0x25F,
    MENU_SHAPE_PAD_TRIANGLE = 0x260, MENU_SHAPE_PAD_CONFIRM = 0x261,
    MENU_SHAPE_PAD_CANCEL = 0x262, MENU_SHAPE_PAD_SQUARE = 0x263,
    MENU_SHAPE_PAD_L1 = 0x264, MENU_SHAPE_PAD_R1 = 0x265,
    MENU_SHAPE_PAD_L2 = 0x266, MENU_SHAPE_PAD_R2 = 0x267,
    MENU_SHAPE_PAD_START = 0x268, MENU_SHAPE_PAD_SELECT = 0x269
};

/* Icons of TOAddPktMenuIcon beside those in the data. A piece of equipment has 1 + 2 * owner, armor one more. */
enum { MENU_ICON_CHARACTER = 0x13, MENU_ICON_EQUIPPED = 0x31 };

/* icon id tables copied to the stack by TOMkpPadShapeByIndex */
typedef struct PadDpadShapeIds {
    s16 id[9][4];
} PadDpadShapeIds;
typedef struct PadButtonShapeIds {
    s16 id[10];
} PadButtonShapeIds;
extern PadDpadShapeIds g_TOPadDpadShapeIds;
extern PadButtonShapeIds g_TOPadButtonShapeIds;

int TOSwapRenewMessage(TOMsgWindow *window);
void TOMkpBaseMesFontLClut(int id, void *text, int x, int y, int clut);
void TOSeqSetScenePosByName(int bank, const char *name, int x, int y);
void TOMkpUIPicture(int x, int y, int leftColor, int rightColor);
void TOBtlSetInfoWinParam(int chr);

#endif
