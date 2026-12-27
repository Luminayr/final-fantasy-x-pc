/* tu_231 0x209460-0x20cc98: low; ~TOSetExeWindowArea (config/tu_map.tsv) */
/* Core of the TO message and window system. It loads the fonts, textures, tables and layout data at boot and sets the
 * language. Eight message windows, each a frame with a text and a choice or number input, are updated and drawn from
 * the main loop and, by separate functions, from the menu; the main loop version also draws the battle windows. There
 * are two sets of eight, one for the field and one for battle and menu (TOSetExeMessageWindowArea). The
 * last part reloads the language files from disc when the text switches between Japanese and English. */
#include "common.h"
#include "ffx/menu_work_addr.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_track.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/globals.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_files.h"
#include "ffx/language.h"
#include "ffx/message_codes.h"
#include "ffx/message_text.h"
#include "ffx/menu_vram.h"

/* Number and priority of an unused entry while the windows are sorted */
enum { NO_WINDOW = 0x7FFF };

/* Limits of the windows on the screen, and in the picture of the subtitles of a movie */
enum { WINDOW_MARGIN_Y = 4, MOVIE_PICTURE_H = 128 };

/* Steps of TOSwapInternationalEnvExecNonBlock: each file is started in one frame and waited for in the next ones. */
enum {
    SWAP_START = 0, SWAP_START_2 = 1,
    SWAP_MENU_TEX = 2, SWAP_MENU_TEX_WAIT = 3,
    SWAP_BTL_MENU_TEX = 4, SWAP_BTL_MENU_TEX_WAIT = 5,
    SWAP_STR_TEX = 6, SWAP_STR_TEX_WAIT = 7,
    SWAP_ICON_TEX = 8, SWAP_ICON_TEX_WAIT = 9,
    SWAP_CLUT_PACK = 10, SWAP_CLUT_PACK_WAIT = 11,
    SWAP_CHANGE_MACRO = 12, SWAP_CHANGE_MACRO_WAIT = 13,
    SWAP_ALBHED_TABLE = 14, SWAP_ALBHED_TABLE_WAIT = 15,
    SWAP_SJIS_TABLE = 16, SWAP_SJIS_TABLE_WAIT = 17,
    SWAP_STOP_SCENES = 18,
    SWAP_SEQ_BATTLE = 19, SWAP_SEQ_BATTLE_WAIT = 20,
    SWAP_SET_SCENE_DATA = 21,
    SWAP_BATTLE_DATA = 22, SWAP_BATTLE_DATA_READ = 23, SWAP_BATTLE_DATA_WAIT = 24, SWAP_BATTLE_DATA_NEXT = 25,
    SWAP_END = 26, SWAP_END_2 = 27,
    SWAP_DONE = 28
};

/* Steps of TOSwapInternationalEnvExecMenu */
enum { SWAP_MENU_START = 0, SWAP_MENU_START_2 = 1, SWAP_MENU_TEXT = 2, SWAP_MENU_TEXT_WAIT = 3, SWAP_MENU_DONE = 6 };

void TOSortMessageWindowPriority(s16 *order);

void TOClearWindowSlot(s32 id)
{
    memset(g_TOWindows[id], 0, sizeof(MenuSlot));
}

void TOSetExeWindowArea(int area)
{
    int i;

    if (area == MESSAGE_AREA_MAIN) {
        for (i = MESSAGE_WINDOW_COUNT - 1; i >= 0; i--) {
            g_TOWindows[i] = &g_TOWindowBufA[i];
        }
    } else {
        for (i = MESSAGE_WINDOW_COUNT - 1; i >= 0; i--) {
            g_TOWindows[i] = &g_TOWindowBufB[i];
        }
    }
}

void TOSnapWindowRect(MenuSlot *window)
{
    window->progress = MENU_RATIO_ONE;
    window->cur[0] = window->target[0];
    window->cur[1] = window->target[1];
    window->cur[2] = window->target[2];
    window->cur[3] = window->target[3];
}

MenuSlot *TOGetWindowStructAdrs(s32 id)
{
    return g_TOWindows[id];
}

void TOOpenWindow(int id)
{
    MenuSlot *window = g_TOWindows[id];

    window->active = 1;
    window->state = WINDOW_STATE_NONE;
    window->init(window);
    window = g_TOWindows[id];
    window->state = WINDOW_STATE_OPENING;
    window->update = window->opening;
}

int TOControlWindow(int id)
{
    MenuSlot *window = g_TOWindows[id];

    if (window->active == 0) {
        return 0;
    }
    return window->update(window);
}

void TOCloseWindow(int id)
{
    MenuSlot *window = g_TOWindows[id];

    if (window->active != 0) {
        window->state = WINDOW_STATE_CLOSING;
        window->update = window->closing;
    }
}

s16 TOGetWindowType(s32 id)
{
    return g_TOWindows[id]->style;
}

void TODrawWindow(int id)
{
    MenuSlot *window = g_TOWindows[id];

    if (window->active != 0) {
        window->draw(window);
    }
}

s32 TOSetWindowStatus(s32 id, s16 status)
{
    g_TOWindows[id]->state = status;
    return 0;
}

int TOGetWindowStatus(int id)
{
    return g_TOWindows[id]->state;
}

void TOSetWindowKind(int id, int kind)
{
    MenuSlot *window = g_TOWindows[id];

    window->style = kind;
    TOInitWindowCallBack(window);
}

void TOSetWindowRect(int id, int x, int y, int w, int h)
{
    MenuSlot *window = g_TOWindows[id];

    window->width = w;
    window->height = h;
    window->target[0] = x;
    window->target[1] = y;
    window->target[2] = x + w;
    window->target[3] = y + h;
}

void _TOGetWindowRect(s32 id, s32 *x, s32 *y, s32 *w, s32 *h)
{
    MenuSlot *window = g_TOWindows[id];

    *x = window->target[0];
    *y = window->target[1];
    *w = window->width;
    *h = window->height;
}

void TOSetWindowRGBA(s32 id, u8 r, u8 g, u8 b, u8 a)
{
    g_TOWindows[id]->color.c[0] = r;
    g_TOWindows[id]->color.c[1] = g;
    g_TOWindows[id]->color.c[2] = b;
    g_TOWindows[id]->color.c[3] = a;
}

void TOInitLanguage(void);

void TOInit(void)
{
    void *file;
    int group;
    int i;

    TOInitLanguage();
    TOMenuMakeSaveFileName();
    TOInitPadData();
    TOInitScreen();
    g_TOExeMessageWindowArea = MESSAGE_AREA_MAIN;
    g_TOMessageWindowMode = MESSAGE_WINDOW_MODE_NORMAL;
    file = TODVDFileReadAuto(MENU_FILES_MAIN, MENU_FILE_FONT);
    TOFTCTransfer(file);
    user_free(file, 2);
    if (TOGetFFXLangSwapFlag() == 1) {
        file = TODVDFileReadAuto(MENU_FILES_ENGLISH, MENU_FILE_FONT);
        TOFTCTransfer(file);
        user_free(file, 2);
    }
    if (TOGetFFXLang() == TO_LANG_ASIA_1 || TOGetFFXLang() == TO_LANG_ASIA_2) {
        group = MENU_FILES_ENGLISH;
    } else {
        group = MENU_FILES_MAIN;
    }
    g_TOMenuTexAdrs = TODVDFileReadAuto(group, MENU_FILE_MENU_TEX);
    g_TOBtlMenuTexAdrs = TODVDFileReadAuto(group, MENU_FILE_BTL_MENU_TEX);
    g_TOStrTexAdrs = TODVDFileReadAuto(group, MENU_FILE_STR_TEX);
    g_TOIconTexAdrs = TODVDFileReadAuto(group, MENU_FILE_ICON_TEX);
    g_TOClutPackAdrs = TODVDFileReadAuto(group, MENU_FILE_CLUT_PACK);
    TODVDFileRead(group, MENU_FILE_CHANGE_MACRO, g_TOChangeMacroBuf);
    g_TOChangeMacroTablePtr = g_TOChangeMacroBuf;
    TODVDFileRead(group, MENU_FILE_ALBHED_TABLE, TOGetFFXToAlbhedTblAdrs());
    TODVDFileRead(group, MENU_FILE_SJIS_TABLE, g_TOSjisConvTable);
    TODVDFileRead(group, MENU_FILE_SEQ_BATTLE, g_TOSeqBattleData);
    g_TOTextureImage = TODVDFileReadAuto(MENU_FILES_MAIN, MENU_FILE_ASCII_FONT_TEX);
    TODVDFileRead(MENU_FILES_MAIN, MENU_FILE_SEQ_SYSTEM, g_TOSeqSysData);
    TODVDFileRead(MENU_FILES_MAIN, MENU_FILE_SEQ_MENU, g_TOSeqMenuData);
    TOSeqClearSlots();
    TkMenuInitSeq();
    TkMenuSetSceneDataAdrs(SEQ_BANK_SYSTEM, g_TOSeqSysData);
    TkMenuSetSceneDataAdrs(SEQ_BANK_MENU, g_TOSeqMenuData);
    TkMenuSetSceneDataAdrs(SEQ_BANK_BATTLE, g_TOSeqBattleData);
    TOSeqInitParam();
    MacroDic_Load();
    g_TONameSeparatorMacro[0] = MESSAGE_MACRO_COMMAND;
    g_TONameSeparatorMacro[1] = MESSAGE_MACRO_TEXT;
    g_TONameSeparatorMacro[2] = MESSAGE_END;
    TOSetExeMessageWindowArea(MESSAGE_AREA_BATTLE);
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMessageWindow(i);
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMacroCmd(i);
    }
    TOSetExeMessageWindowArea(MESSAGE_AREA_MAIN);
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMessageWindow(i);
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMacroCmd(i);
    }
    TODapsInit();
    TOMenuInit();
    TOBtlInit();
    g_TODebugPrintFlag = 0;
}

void TOReset1(void)
{
    int i;

    TOInitPadData();
    g_TOExeMessageWindowArea = MESSAGE_AREA_MAIN;
    g_TOMessageWindowMode = MESSAGE_WINDOW_MODE_NORMAL;
    TOSetExeMessageWindowArea(MESSAGE_AREA_BATTLE);
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMessageWindow(i);
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMacroCmd(i);
    }
    TOSetExeMessageWindowArea(MESSAGE_AREA_MAIN);
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMessageWindow(i);
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOInitMacroCmd(i);
    }
    TOMenuInit();
    TOBtlInit();
    TODapsInit();
}

void TOReset2(void)
{
    TOSeqClearSlots();
    TkMenuInitSeq();
    TkMenuSetSceneDataAdrs(SEQ_BANK_SYSTEM, g_TOSeqSysData);
    TkMenuSetSceneDataAdrs(SEQ_BANK_MENU, g_TOSeqMenuData);
    TkMenuSetSceneDataAdrs(SEQ_BANK_BATTLE, g_TOSeqBattleData);
    TOSeqInitParam();
}

extern int g_TOCursorColorHand;
extern int g_TOCursorColorMode4;
extern int g_TOCursorColorMode5;
extern u8 g_TOSeqColor0R;
extern u8 g_TOSeqColor0B;
extern u8 g_TOSeqColor0G;
extern u8 g_TOSeqColor0A;
extern u8 g_TkMenuColor0R;
extern u8 g_TkMenuColor0B;
extern u8 g_TkMenuColor0G;
extern u8 g_TkMenuColor0A;
extern u8 g_TkMenuColor1R;
extern u8 g_TkMenuColor1B;
extern u8 g_TkMenuColor1G;
extern u8 g_TkMenuColor1A;
extern s16 g_TOSeqComStrX;
extern s16 g_TOSeqComStrY;
extern int g_TkMenuMainPlateAColor0;
extern int g_TkMenuMainPlateAColor1;
extern int g_TkMenuMainPlateBColor0;
extern int g_TkMenuMainPlateBColor1;
extern int g_MenuItemTargetShadowColor0;
extern int g_MenuItemTargetShadowColor1;
extern int g_MenuItemTargetBackColor0;
extern int g_MenuItemTargetBackColor1;
extern int g_TOSeqInmLineColor0;
extern int g_TOSeqInmLineColor1;
extern int g_MenuItemTargetFrameColor0;
extern int g_MenuItemTargetFrameColor1;
extern int g_TOSeqCNamePltColor0;
extern int g_TOSeqCNamePltColor1;
extern s16 g_TOSeqCNameX;
extern s16 g_TOSeqCNameY;
extern s16 g_TOSeqCScrollX;
extern s16 g_TOSeqCScrollY;
extern s16 g_TOSeqCScrollW;
extern s16 g_TOSeqCScrollH;
extern int g_TOChrPlateAltColor0;
extern int g_TOChrPlateAltColor1;
extern s16 g_TOSeqSnoPltX;
extern s16 g_TOSeqSnoPltY;
extern s16 g_TOSeqSnoPltW;
extern s16 g_TOSeqSnoPltH;
extern int g_TOSeqSnoPltColor0;
extern int g_TOSeqSnoPltColor1;
extern s16 g_TOSeqSnoPltPosX;
extern s16 g_TOSeqSnoPltPosY;
extern int g_TOBtlStatusWinColorA0;
extern int g_TOBtlStatusWinColorA1;
extern int g_TOBtlStatusWinColorB0;
extern int g_TOBtlStatusWinColorB1;
extern int g_TOSeqColorDum54;
extern s16 g_TOSeqNumDum60;
extern const char g_TOSeqKeyColMssgWind0[];
extern const char g_TOSeqKeyColMssgWind1[];
extern const char g_TOSeqKeyCursorColorMode5[];
extern const char g_TOSeqKeyCursorColorMode4[];
extern const char g_TOSeqKeyCursorColorHand[];
extern const char g_TOSeqKeyColBsoPlt0[];
extern const char g_TOSeqKeyColBsoPlt1[];
extern const char g_TOSeqKeyColBitemPlt0[];
extern const char g_TOSeqKeyColBitemPlt1[];
extern const char g_TOSeqKeyColBabPlt0[];
extern const char g_TOSeqKeyColBabPlt1[];
extern const char g_TOSeqKeyColLmtPlt0[];
extern const char g_TOSeqKeyColLmtPlt1[];
extern const char g_TOSeqKeyColMenuBg[];
extern const char g_TOSeqKeyColMenuBg0[];
extern const char g_TOSeqKeyColMenuBg1[];
extern const char g_TOSeqKeyRectNamePlt[];
extern const char g_TOSeqKeyNumNamePltSpc[];
extern const char g_TOSeqKeyColNamePlt0[];
extern const char g_TOSeqKeyColNamePlt1[];
extern const char g_TOSeqKeyPosNameStr[];
extern const char g_TOSeqKeyPosHpTex[];
extern const char g_TOSeqKeyPosHpStr[];
extern const char g_TOSeqKeyPosMpTex[];
extern const char g_TOSeqKeyPosMpStr[];
extern const char g_TOSeqKeyPosSlvShape[];
extern const char g_TOSeqKeyPosSpStr[];
extern const char g_TOSeqKeyRectComPlt[];
extern const char g_TOSeqKeyColComPlt0[];
extern const char g_TOSeqKeyColComPlt1[];
extern const char g_TOSeqKeyNumComPltSpc[];
extern const char g_TOSeqKeyPosComStr[];
extern const char g_TOSeqKeyRectHelpSubPlt[];
extern const char g_TOSeqKeyColHelpSubPlt0[];
extern const char g_TOSeqKeyColHelpSubPlt1[];
extern const char g_TOSeqKeyRectHelpPlt[];
extern const char g_TOSeqKeyColHelpPlt0[];
extern const char g_TOSeqKeyColHelpPlt1[];
extern const char g_TOSeqKeyPosHelpStr[];
extern const char g_TOSeqKeyRectPlaceSubPlt[];
extern const char g_TOSeqKeyColPlaceSubPlt0[];
extern const char g_TOSeqKeyColPlaceSubPlt1[];
extern const char g_TOSeqKeyRectPlacePlt[];
extern const char g_TOSeqKeyColPlacePlt0[];
extern const char g_TOSeqKeyColPlacePlt1[];
extern const char g_TOSeqKeyPosPlaceShape[];
extern const char g_TOSeqKeyPosPlaceStr[];
extern const char g_TOSeqKeyColIsnmPlt[];
extern const char g_TOSeqKeyColIbnmPlt0[];
extern const char g_TOSeqKeyColIbnmPlt1[];
extern const char g_TOSeqKeyColInmLine[];
extern const char g_TOSeqKeyColInmPlt0[];
extern const char g_TOSeqKeyColInmPlt1[];
extern const char g_TOSeqKeyColCnamePlt0[];
extern const char g_TOSeqKeyColCnamePlt1[];
extern const char g_TOSeqKeyPosCname[];
extern const char g_TOSeqKeyRectCscroll[];
extern const char g_TOSeqKeyCol5NamePlt0[];
extern const char g_TOSeqKeyCol5NamePlt1[];
extern const char g_TOSeqKeyRectSnoPlt[];
extern const char g_TOSeqKeyColSnoPlt0[];
extern const char g_TOSeqKeyColSnoPlt1[];
extern const char g_TOSeqKeyPosSnoPlt[];
extern const char g_TOSeqKeyBtlWindowLayoutPos[];
extern const char g_TOSeqKeyBtlWinFrameColor0[];
extern const char g_TOSeqKeyBtlWinFrameColor1[];
extern const char g_TOSeqKeyBtlStatusWinPos[];
extern const char g_TOSeqKeyBtlStatusWinWidth[];
extern const char g_TOSeqKeyBtlStatusWinRowStep[];
extern const char g_TOSeqKeyBtlStatusWinColorA0[];
extern const char g_TOSeqKeyBtlStatusWinColorA1[];
extern const char g_TOSeqKeyBtlStatusWinColorB0[];
extern const char g_TOSeqKeyBtlStatusWinColorB1[];
extern const char g_TOSeqKeyBtlStatusWinPartOfs[];
extern const char g_TOSeqKeyBtlParamPlateRect[];
extern const char g_TOSeqKeyBtlParamPlateColor[];
extern const char g_TOSeqKeyBtlParamHpIconOfs[];
extern const char g_TOSeqKeyBtlParamHpValueOfs[];
extern const char g_TOSeqKeyBtlParamMpIconOfs[];
extern const char g_TOSeqKeyBtlParamMpValueOfs[];
extern const char g_TOSeqKeyBtlGaugeFrameRect[];
extern const char g_TOSeqKeyDum54[];
extern const char g_TOSeqKeyBtlGaugeFillRect[];
extern const char g_TOSeqKeyBtlSummonListRect[];
extern const char g_TOSeqKeyBtlSummonListRowPitch[];
extern const char g_TOSeqKeyBtlSummonPrimNameOfs[];
extern const char g_TOSeqKeyBtlChangePrimShapeOfs[];
extern const char g_TOSeqKeyBtlSummonPrimPlateOfs[];
extern const char g_TOSeqKeyBtlCtbWindowPos[];
extern const char g_TOSeqKeyDum60[];

extern s16 g_TOChrPlateWidth;
extern int g_TOChrPlateColor0;
extern int g_TOChrPlateColor1;
extern s16 g_TOChrPlateNameX;
extern s16 g_TOChrPlateNameY;
extern s16 g_TOChrPlateApBaseX;
extern s16 g_TOChrPlateApBaseY;
extern s16 g_TOChrPlateSLvValueDX;
extern s16 g_TOChrPlateSLvValueDY;
extern int g_TOHelpPlateColor0;
extern int g_TOHelpPlateColor1;
extern s16 g_TOHelpTextOfsX;
extern s16 g_TOHelpTextOfsY;

void TOSeqInitParam(void)
{
    s16 unusedH;

    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColMssgWind0, &g_TOSeqWindowColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColMssgWind1, &g_TOSeqWindowColor1);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyCursorColorMode5, &g_TOCursorColorMode5);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyCursorColorMode4, &g_TOCursorColorMode4);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyCursorColorHand, &g_TOCursorColorHand);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColBsoPlt0, &g_TOSeqShapeKindGroup0ColorA);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColBsoPlt1, &g_TOSeqShapeKindGroup0ColorB);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColBitemPlt0, &g_TOSeqShapeKindGroup1ColorA);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColBitemPlt1, &g_TOSeqShapeKindGroup1ColorB);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColBabPlt0, &g_TOSeqShapeKindGroup2ColorA);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColBabPlt1, &g_TOSeqShapeKindGroup2ColorB);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColLmtPlt0, &g_TOSeqShapeKindGroup3ColorA);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColLmtPlt1, &g_TOSeqShapeKindGroup3ColorB);
    TOSeqGetColorRGBA(SEQ_BANK_MENU, g_TOSeqKeyColMenuBg, &g_TOSeqColor0R, &g_TOSeqColor0G, &g_TOSeqColor0B, &g_TOSeqColor0A);
    TOSeqGetColorRGBA(SEQ_BANK_MENU, g_TOSeqKeyColMenuBg0, &g_TkMenuColor0R, &g_TkMenuColor0G, &g_TkMenuColor0B, &g_TkMenuColor0A);
    TOSeqGetColorRGBA(SEQ_BANK_MENU, g_TOSeqKeyColMenuBg1, &g_TkMenuColor1R, &g_TkMenuColor1G, &g_TkMenuColor1B, &g_TkMenuColor1A);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectNamePlt, &g_TkMenuMainBaseX, &g_TkMenuMainBaseY, &g_TOChrPlateWidth, &unusedH);
    TOSeqGetNum(SEQ_BANK_MENU, g_TOSeqKeyNumNamePltSpc, &g_TkMenuMainRowStep);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColNamePlt0, &g_TOChrPlateColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColNamePlt1, &g_TOChrPlateColor1);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosNameStr, &g_TOChrPlateNameX, &g_TOChrPlateNameY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosHpTex, &g_TOChrPlateHpIconX, &g_TOChrPlateHpIconY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosHpStr, &g_TOChrPlateHpX, &g_TOChrPlateHpY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosMpTex, &g_TOChrPlateMpIconX, &g_TOChrPlateMpIconY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosMpStr, &g_TOChrPlateMpX, &g_TOChrPlateMpY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosSlvShape, &g_TOChrPlateApBaseX, &g_TOChrPlateApBaseY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosSpStr, &g_TOChrPlateSLvValueDX, &g_TOChrPlateSLvValueDY);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectComPlt, &g_MenuMainCmdWindowX, &g_MenuMainCmdWindowY, &g_TOMesBoxW, &g_TOMesBoxH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColComPlt0, &g_TOMesBoxColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColComPlt1, &g_TOMesBoxColor1);
    TOSeqGetNum(SEQ_BANK_MENU, g_TOSeqKeyNumComPltSpc, &g_MenuMainOptionRowStep);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosComStr, &g_TOSeqComStrX, &g_TOSeqComStrY);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectHelpSubPlt, &g_TOHelpWinX, &g_TOHelpWinY, &g_TOHelpWinW, &unusedH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColHelpSubPlt0, &g_TOHelpWinColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColHelpSubPlt1, &g_TOHelpWinColor1);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectHelpPlt, &g_TOHelpPlateX, &g_TOHelpPlateY, &g_TOHelpPlateW, &unusedH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColHelpPlt0, &g_TOHelpPlateColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColHelpPlt1, &g_TOHelpPlateColor1);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosHelpStr, &g_TOHelpTextOfsX, &g_TOHelpTextOfsY);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectPlaceSubPlt, &g_TkMenuMainPlateAX, &g_TkMenuMainPlateAY, &g_TkMenuMainPlateAW, &unusedH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColPlaceSubPlt0, &g_TkMenuMainPlateAColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColPlaceSubPlt1, &g_TkMenuMainPlateAColor1);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectPlacePlt, &g_TkMenuMainPlateBX, &g_TkMenuMainPlateBY, &g_TkMenuMainPlateBW, &unusedH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColPlacePlt0, &g_TkMenuMainPlateBColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColPlacePlt1, &g_TkMenuMainPlateBColor1);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosPlaceShape, &g_TkMenuMainPlateBIconOfsX, &g_TkMenuMainPlateBIconOfsY);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosPlaceStr, &g_TkMenuMainPlateBTextOfsX, &g_TkMenuMainPlateBTextOfsY);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColIsnmPlt, &g_MenuItemTargetShadowColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColIsnmPlt, &g_MenuItemTargetShadowColor1);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColIbnmPlt0, &g_MenuItemTargetBackColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColIbnmPlt1, &g_MenuItemTargetBackColor1);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColInmLine, &g_TOSeqInmLineColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColInmLine, &g_TOSeqInmLineColor1);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColInmPlt0, &g_MenuItemTargetFrameColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColInmPlt1, &g_MenuItemTargetFrameColor1);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColCnamePlt0, &g_TOSeqCNamePltColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColCnamePlt1, &g_TOSeqCNamePltColor1);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosCname, &g_TOSeqCNameX, &g_TOSeqCNameY);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectCscroll, &g_TOSeqCScrollX, &g_TOSeqCScrollY, &g_TOSeqCScrollW, &g_TOSeqCScrollH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyCol5NamePlt0, &g_TOChrPlateAltColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyCol5NamePlt1, &g_TOChrPlateAltColor1);
    TOSeqGetRect(SEQ_BANK_MENU, g_TOSeqKeyRectSnoPlt, &g_TOSeqSnoPltX, &g_TOSeqSnoPltY, &g_TOSeqSnoPltW, &g_TOSeqSnoPltH);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColSnoPlt0, &g_TOSeqSnoPltColor0);
    TOSeqGetColor(SEQ_BANK_MENU, g_TOSeqKeyColSnoPlt1, &g_TOSeqSnoPltColor1);
    TOSeqGetPoint(SEQ_BANK_MENU, g_TOSeqKeyPosSnoPlt, &g_TOSeqSnoPltPosX, &g_TOSeqSnoPltPosY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlWindowLayoutPos, &g_TOBtlWindowLayoutPosX, &g_TOBtlWindowLayoutPosY);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyBtlWinFrameColor0, &g_TOBtlWinFrameColor0);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyBtlWinFrameColor1, &g_TOBtlWinFrameColor1);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinPos, &g_TOBtlStatusWinX, &g_TOBtlStatusWinY);
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinWidth, &g_TOBtlStatusWinWidth);
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinRowStep, &g_TOBtlStatusWinRowStep);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinColorA0, &g_TOBtlStatusWinColorA0);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinColorA1, &g_TOBtlStatusWinColorA1);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinColorB0, &g_TOBtlStatusWinColorB0);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinColorB1, &g_TOBtlStatusWinColorB1);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlStatusWinPartOfs, &g_TOBtlStatusWinPartOfsX, &g_TOBtlStatusWinPartOfsY);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOSeqKeyBtlParamPlateRect, &g_TOBtlStatusWinParamOfsX, &g_TOBtlStatusWinParamOfsY, &g_TOBtlParamPlateW, &g_TOBtlParamPlateH);
    TOSeqGetColorRGBA(SEQ_BANK_BATTLE, g_TOSeqKeyBtlParamPlateColor, &g_TOBtlParamPlateColorR, &g_TOBtlParamPlateColorG, &g_TOBtlParamPlateColorB, &g_TOBtlParamPlateColorA);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlParamHpIconOfs, &g_TOBtlParamPlateHpIconOfsX, &g_TOBtlParamPlateHpIconOfsY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlParamHpValueOfs, &g_TOBtlParamPlateHpValueOfsX, &g_TOBtlParamPlateHpValueOfsY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlParamMpIconOfs, &g_TOBtlParamPlateMpIconOfsX, &g_TOBtlParamPlateMpIconOfsY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlParamMpValueOfs, &g_TOBtlParamPlateMpValueOfsX, &g_TOBtlParamPlateMpValueOfsY);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOSeqKeyBtlGaugeFrameRect, &g_TOBtlGaugeFrameX, &g_TOBtlGaugeFrameY, &g_TOBtlGaugeFrameW, &g_TOBtlGaugeFrameH);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOSeqKeyDum54, &g_TOSeqColorDum54);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOSeqKeyBtlGaugeFillRect, &g_TOBtlGaugeFillOfsX, &g_TOBtlGaugeFillOfsY, &g_TOBtlGaugeFillW, &g_TOBtlGaugeFillH);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOSeqKeyBtlSummonListRect, &g_TOBtlSummonListX, &g_TOBtlChangeListY, &g_TOBtlSummonPrimW, &g_TOBtlSummonPrimH);
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOSeqKeyBtlSummonListRowPitch, &g_TOBtlSummonListRowPitch);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlSummonPrimNameOfs, &g_TOBtlChangePrimNameOfsX, &g_TOBtlSummonPrimNameOfsY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlChangePrimShapeOfs, &g_TOBtlChangePrimShapeOfsX, &g_TOBtlChangePrimShapeOfsY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlSummonPrimPlateOfs, &g_TOBtlSummonPrimPlateOfsX, &g_TOBtlSummonPrimPlateOfsY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOSeqKeyBtlCtbWindowPos, &g_TOBtlCtbWindowX, &g_TOBtlCtbWindowY);
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOSeqKeyDum60, &g_TOSeqNumDum60);
}

void TOSetExeMessageWindowArea(int area)
{
    int i;

    if (area == MESSAGE_AREA_MAIN) {
        for (i = MESSAGE_WINDOW_COUNT - 1; i >= 0; i--) {
            g_TOMessageWindows[i] = &g_TOMessageWindowBufA[i];
        }
    } else {
        for (i = MESSAGE_WINDOW_COUNT - 1; i >= 0; i--) {
            g_TOMessageWindows[i] = &g_TOMessageWindowBufB[i];
        }
    }
    TOStoreExeMessageWindowArea(area);
    TOSetExeWindowArea(area);
    TOSetExeMessageArea(area);
}

void func_0020A758(void)
{
}

s32 TOGetInternationalBaseDicType(void)
{
    s32 type;

    if (TOGetFFXLang() == TO_LANG_JP) {
        if (MsGetSaveConfigEnglish() == 0) {
            type = TO_FONT_MAIN;
        } else {
            type = TO_FONT_ENGLISH;
        }
    } else {
        type = TO_FONT_ENGLISH;
    }
    return type;
}

s32 TOGetExeMessageWindowArea(void)
{
    return g_TOExeMessageWindowArea;
}

void TOStoreExeMessageWindowArea(s32 area)
{
    g_TOExeMessageWindowArea = area;
}

void TOInitSceneMessageWindow(void)
{
    int i;

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        R4PT(i)->window->active = 0;
        R4PT(i)->message->open = 0;
        R4PT(i)->input->b0 = 0;
        R4PT(i)->window->state = WINDOW_STATE_NONE;
        R4PT(i)->message->state = MESSAGE_STATE_NONE;
        R4PT(i)->input->state = MESSAGE_CHOICE_NONE;
    }
}

void TOTermNop(void)
{
}

void TOInitMessageWindow(int id)
{
    memset(g_TOMessageWindows[id], 0, sizeof(MessageWindowSet));
    R4PT(id)->window = TOGetWindowStructAdrs(id);
    R4PT(id)->message = _TOGetMessageStructAdrs(id);
    R4PT(id)->input = _TOGetSelectStructAdrs(id);
    memset(R4PT(id)->window, 0, sizeof(MenuSlot));
    TOInitMessage(id);
    R4PT(id)->window->id = id;
    R4PT(id)->message->id = id;
    g_TOMessageWindows[id]->priority = -1;
    R4PT(id)->message->handlePad = TOFuncPadMessageNewPage;
}

void TOOpenMessageWindow(int id)
{
    g_TOMessageWindows[id]->active = 1;
    TOOpenWindow(id);
    TOOpenMessage(id);
}

void TOCloseMessageWindow(int id)
{
    TOCloseWindow(id);
    TOCloseMessage(id);
}

void TOClearMessageSlot(int id)
{
    R4PT(id)->window->active = 0;
    R4PT(id)->message->open = 0;
    R4PT(id)->input->b0 = 0;
    R4PT(id)->window->state = WINDOW_STATE_NONE;
    R4PT(id)->message->state = MESSAGE_STATE_NONE;
    R4PT(id)->input->state = MESSAGE_CHOICE_NONE;
}

void TOControlMessageWindow(void)
{
    int i;
    int changed;

    TOGetPadStatus();
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if (g_TOMessageWindows[i]->active != 0) {
            changed = TOControlWindow(i);
            TOControlMessage(i);
            if (changed != 0) {
                TOSetMessageFunc(i, R4PT(i)->window->state);
            }
            if (g_TOMessageWindows[i]->hasFocus == 1) {
                TOGetControlPadStatus(i);
            }
        }
    }
}

/* Subtitles (their type, and a font with an edge) are left out if the option is off. Al Bhed, windows with alwaysDraw
 * and those of the battle and the menu are drawn in any case. */
void TODrawMessageWindow(void)
{
    s16 order[MESSAGE_WINDOW_COUNT];
    int i;

    TOSetAddPkt();
    TOTransTexture();
    TOSetPktBuffAdrs((sptr)EE_ADDR(TO_BUF_CMD_REC_ADDR), TO_BUF_CMD_REC_SIZE, CMD_REC_KICK_LIMIT);
    TOOpenPktbuff();
    TOSortMessageWindowPriority(order);
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOBtlInitGS();
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_SUBTITLE & 1) || g_TOMessageWindows[i]->message->type != MESSAGE_TYPE_SUBTITLE
            || (g_TOMessageWindows[i]->message->fontMode != FONT_MODE_EDGE && g_TOMessageWindows[i]->message->fontMode != FONT_MODE_ITALIC)
            || g_TOMessageWindows[i]->message->albhed == MESSAGE_ALBHED
            || g_TOMessageWindows[i]->message->alwaysDraw != 0 || g_TOExeMessageWindowArea != MESSAGE_AREA_MAIN) {
            TODrawWindow(i);
            TODrawMessage(i);
        }
    }
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TODrawBtlWindow();
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TODrawNumberQueue();
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    if (g_TODebugPrintFlag != 0) {
        TOMkpPadButtonState(0xA, 0x172);
    }
    TOClosePktbuff();
    TODrawKick();
    toPad.scanRequest = 1;
    TOInitAddPkt();
    TODapsDraw();
}

void TOControlMessageWindowForMenu(void)
{
    int i;
    int changed;

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if (g_TOMessageWindows[i]->active != 0) {
            changed = TOControlWindow(i);
            TOControlMessage(i);
            if (changed != 0) {
                TOSetMessageFunc(i, R4PT(i)->window->state);
            }
            if (g_TOMessageWindows[i]->hasFocus == 1) {
                TOGetControlPadStatus(i);
            }
        }
    }
}

/* The same choice of windows, but without the textures, the battle windows, the number queue and the debug output. */
void TODrawMessageWindowForMenu(void)
{
    s16 order[MESSAGE_WINDOW_COUNT];
    int i;

    TOSetPktBuffAdrs((sptr)EE_ADDR(TO_BUF_CMD_REC_ADDR), TO_BUF_CMD_REC_SIZE, CMD_REC_KICK_LIMIT);
    TOOpenPktbuff();
    TOSortMessageWindowPriority(order);
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOBtlInitGS();
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_SUBTITLE & 1) || g_TOMessageWindows[i]->message->type != MESSAGE_TYPE_SUBTITLE
            || (g_TOMessageWindows[i]->message->fontMode != FONT_MODE_EDGE && g_TOMessageWindows[i]->message->fontMode != FONT_MODE_ITALIC)
            || g_TOMessageWindows[i]->message->albhed == MESSAGE_ALBHED
            || g_TOMessageWindows[i]->message->alwaysDraw != 0 || g_TOExeMessageWindowArea != MESSAGE_AREA_MAIN) {
            TODrawWindow(i);
            TODrawMessage(i);
        }
    }
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOClosePktbuff();
    TODrawKick();
    toPad.scanRequest = 1;
}

void TOAllCloseMessageWindow(void)
{
    int i;

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        TOCloseWindow(i);
        TOCloseMessage(i);
    }
}

void TOAllClearMessageWindow(void)
{
    int i;

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        R4PT(i)->window->active = 0;
        R4PT(i)->message->open = 0;
        R4PT(i)->input->b0 = 0;
        R4PT(i)->window->state = WINDOW_STATE_NONE;
        R4PT(i)->message->state = MESSAGE_STATE_NONE;
        R4PT(i)->input->state = MESSAGE_CHOICE_NONE;
    }
}

void TOSetMessageWindowType(int id, int kind, int flags)
{
    TOSetWindowKind(id, kind);
    TOSetMessageType(id, flags);
}

void TOSetMessageWindowPosition(int id, int align, int x, int y)
{
    int style;
    s16 w;
    s16 h;
    int textW;
    int textH;

    R4PT(id)->align = align;
    R4PT(id)->x = x;
    R4PT(id)->y = y;
#ifndef FFX_MSG_EARLY
    R4PT(id)->message->align = align;
    R4PT(id)->message->posX = x;
    R4PT(id)->message->posY = y;
#endif

    style = R4PT(id)->window->style;
    textW = R4PT(id)->message->w;
    textH = R4PT(id)->message->h;
    w = g_TOMessageWindowFrameTable[style].x + g_TOMessageWindowFrameTable[style].w;
    h = g_TOMessageWindowFrameTable[style].y + g_TOMessageWindowFrameTable[style].h;
    w += textW;
    h += textH;

    switch (align) {
    case MESSAGE_ALIGN_TOP_LEFT:
        break;
    case MESSAGE_ALIGN_CENTER:
        x -= w / 2;
        y -= h / 2;
        break;
    case MESSAGE_ALIGN_TOP_RIGHT:
        x -= w;
        break;
    case MESSAGE_ALIGN_BOTTOM_RIGHT:
        x -= w;
        /* fallthrough */
    case MESSAGE_ALIGN_BOTTOM_LEFT:
        y -= h;
        break;
    }

    w = MENU_CLAMP(w, 0, MENU_SCREEN_W - 1);
    x = MENU_CLAMP(x, 0, MENU_SCREEN_W - 1 - w);
    if (TOGetMessageWindowMode() == MESSAGE_WINDOW_MODE_MOVIE) {
        h = MENU_CLAMP(h, WINDOW_MARGIN_Y, MOVIE_PICTURE_H - 1);
        y = MENU_CLAMP(y, WINDOW_MARGIN_Y, MOVIE_PICTURE_H - 1 - WINDOW_MARGIN_Y - h);
    } else {
        h = MENU_CLAMP(h, WINDOW_MARGIN_Y, MENU_SCREEN_H - 1);
        y = MENU_CLAMP(y, WINDOW_MARGIN_Y, MENU_SCREEN_H - 1 - WINDOW_MARGIN_Y - h);
    }
    TOPlaceMessageWindow(id, x, y, w, h);
}

void TOSetMessageWindowPositionRect(int id, int align, int x, int y, int w, int h)
{
    switch (align) {
    case MESSAGE_ALIGN_TOP_LEFT:
        break;
    case MESSAGE_ALIGN_CENTER:
        x -= w / 2;
        y -= h / 2;
        break;
    case MESSAGE_ALIGN_TOP_RIGHT:
        x -= w;
        break;
    case MESSAGE_ALIGN_BOTTOM_RIGHT:
        x -= w;
        /* fallthrough */
    case MESSAGE_ALIGN_BOTTOM_LEFT:
        y -= h;
        break;
    }
    w = MENU_CLAMP(w, 0, MENU_SCREEN_W - 1);
    h = MENU_CLAMP(h, WINDOW_MARGIN_Y, MENU_SCREEN_H - 1 - WINDOW_MARGIN_Y);
    x = MENU_CLAMP(x, 0, MENU_SCREEN_W - 1 - w);
    y = MENU_CLAMP(y, WINDOW_MARGIN_Y, MENU_SCREEN_H - 1 - WINDOW_MARGIN_Y - h);
    TOPlaceMessageWindow(id, x, y, w, h);
}

int TOGetMessageWindowWH(int id, u8 *text)
{
    s16 size[2];
    int style = R4PT(id)->window->style;
    s16 w = g_TOMessageWindowFrameTable[style].x + g_TOMessageWindowFrameTable[style].w;
    s16 h = g_TOMessageWindowFrameTable[style].y + g_TOMessageWindowFrameTable[style].h;

    _TOGetMessageWH(id, text, &size[0], &size[1], R4PT(id)->message->fontMode, MESSAGE_SCAN_TEXT);
    w += R4PT(id)->message->textW;
    h += R4PT(id)->message->textH;
    return (h << 16) | w;
}

void TOPlaceMessageWindow(int id, int x, int y, int w, int h)
{
    TOSetWindowRect(id, x, y, w, h);
    if (TOGetMessageWindowMode() == MESSAGE_WINDOW_MODE_MOVIE) {
        TOSetMessageArea(id, x, y, w, h);
    } else {
        int style = R4PT(id)->window->style;
        int dx = g_TOMessageWindowFrameTable[style].x;
        int dy = g_TOMessageWindowFrameTable[style].y;

        TOSetMessageArea(id, x + dx, y + dy, w - (dx + g_TOMessageWindowFrameTable[style].w), h - (dy + g_TOMessageWindowFrameTable[style].h));
    }
}

void TOSetSelectMessageWindow(int id, int cursor, int cancelCursor, int requiredChoices)
{
    R4PT(id)->message->inputMode = MESSAGE_INPUT_CHOICE;
    R4PT(id)->input->state = MESSAGE_CHOICE_NONE;
    R4PT(id)->input->cursor = cursor;
    R4PT(id)->input->cancelCursor = cancelCursor;
    R4PT(id)->input->choiceCount = 0;
    R4PT(id)->input->requiredChoices = requiredChoices;
    R4PT(id)->message->handlePad = TOFuncPadMessageSelect;
}

void TOSetInputValueMessageWindow(int id, int cursor, int cancelCursor, int value)
{
    cursor = MENU_CLAMP(cursor, 0, 7);
    cancelCursor = MENU_CLAMP(cancelCursor, 0, 7);
    R4PT(id)->input->cursor = cursor;
    R4PT(id)->input->cancelCursor = cancelCursor;
    R4PT(id)->input->initialValue = value;
    R4PT(id)->message->handlePad = TOFuncPadMessageInputValue;
    R4PT(id)->input->value = value;
}

void TOSetMessageWindowPriority(int id, int priority)
{
    g_TOMessageWindows[id]->priority = priority;
}

/* Gives the numbers of the open windows by priority, and -1 for the rest. The sort goes from high to low, so an unused
 * window comes first and ends the list at once; the callers do not read it and draw the windows by number. */
void TOSortMessageWindowPriority(s16 *order)
{
    struct {
        s16 id;
        s16 pri;
    } arr[MESSAGE_WINDOW_COUNT], tmp;
    int i, j;

    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        arr[i].id = NO_WINDOW;
        arr[i].pri = NO_WINDOW;
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        MessageWindowSet *window = g_TOMessageWindows[i];

        if (window->active == 1) {
            arr[i].id = i;
            arr[i].pri = window->priority;
        }
    }
    for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
        for (j = 0; j < MESSAGE_WINDOW_COUNT; j++) {
            if (arr[j].pri < arr[i].pri) {
                tmp.id = arr[i].id;
                tmp.pri = arr[i].pri;
                arr[i].id = arr[j].id;
                arr[i].pri = arr[j].pri;
                arr[j].id = tmp.id;
                arr[j].pri = tmp.pri;
            }
        }
    }
    memset(order, -1, MESSAGE_WINDOW_COUNT * sizeof(s16));
    for (i = 0; i < MESSAGE_WINDOW_COUNT && arr[i].id != NO_WINDOW; i++) {
        *order++ = arr[i].id;
    }
}

void TOSetMessageWindowFocus(int id)
{
    int j;

    for (j = 0; j < MESSAGE_WINDOW_COUNT; j++) {
        g_TOMessageWindows[j]->hasFocus = 0;
    }
    g_TOMessageWindows[id]->hasFocus = 1;
}

void TOSetMessageWindowMode(s32 mode)
{
    g_TOMessageWindowMode = mode;
}

s32 TOGetMessageWindowMode(void)
{
    return g_TOMessageWindowMode;
}

void TOInitLanguage(void)
{
    switch (FFXGetLang()) {
    case FFX_LANG_JP:
        switch (FFXGetAsiaMode()) {
        case 0:
            g_TOLang = TO_LANG_JP;
            g_TOLangSwapFlag = 1;
            g_TOVideoMode = TO_VIDEO_30_FPS;
            break;
        case 1:
            g_TOLang = TO_LANG_ASIA_1;
            g_TOLangSwapFlag = 1;
            g_TOVideoMode = TO_VIDEO_30_FPS;
            break;
        case 2:
            g_TOLang = TO_LANG_ASIA_2;
            g_TOLangSwapFlag = 1;
            g_TOVideoMode = TO_VIDEO_30_FPS;
            break;
        }
        break;
    case FFX_LANG_US:
        g_TOLang = TO_LANG_US;
        g_TOLangSwapFlag = 0;
        g_TOVideoMode = TO_VIDEO_30_FPS;
        break;
    case FFX_LANG_UK:
        g_TOLang = TO_LANG_UK;
        g_TOLangSwapFlag = 0;
        g_TOVideoMode = TO_VIDEO_25_FPS;
        break;
    case FFX_LANG_DE:
        g_TOLang = TO_LANG_DE;
        g_TOLangSwapFlag = 0;
        g_TOVideoMode = TO_VIDEO_25_FPS;
        break;
    case FFX_LANG_FR:
        g_TOLang = TO_LANG_FR;
        g_TOLangSwapFlag = 0;
        g_TOVideoMode = TO_VIDEO_25_FPS;
        break;
    case FFX_LANG_IT:
        g_TOLang = TO_LANG_IT;
        g_TOLangSwapFlag = 0;
        g_TOVideoMode = TO_VIDEO_25_FPS;
        break;
    case FFX_LANG_ES:
        g_TOLang = TO_LANG_ES;
        g_TOLangSwapFlag = 0;
        g_TOVideoMode = TO_VIDEO_25_FPS;
        break;
    }
}

s32 TOGetFFXLang(void)
{
    return g_TOLang;
}

s32 TOGetFFXLangSwapFlag(void)
{
    return g_TOLangSwapFlag;
}

s32 TOGetFFXVideoMode(void)
{
    return g_TOVideoMode;
}

u8 *TOGetFontImageAdrs(int font)
{
    return g_TOFonts[font].pixels;
}

s8 *TOGetFontWidthTblAdrs(int font)
{
#ifdef FFX_MSG_EARLY
    (void)font;
    return 0;
#else
    return g_TOFonts[font].widths;
#endif
}

void *TOGetMenuTexAdrs(void)
{
    return g_TOMenuTexAdrs;
}

void *TOGetBtlMenuTexAdrs(void)
{
    return g_TOBtlMenuTexAdrs;
}

void *TOGetStrTexAdrs(void)
{
    return g_TOStrTexAdrs;
}

void *TOGetIconTexAdrs(void)
{
    return g_TOIconTexAdrs;
}

void *TOGetClutPackAdrs(void)
{
    return g_TOClutPackAdrs;
}

void *TOGetSeqSysAdrs(void)
{
    return &g_TOSeqSysData;
}

void *TOGetSeqMenuAdrs(void)
{
    return &g_TOSeqMenuData;
}

void *TOGetSeqBattleAdrs(void)
{
    return &g_TOSeqBattleData;
}

void TOSwapInternationalEnvInit(int english)
{
    MsSetSaveConfigEnglish(english);
    g_TOSwapEnvNBState = SWAP_START;
    switch (english) {
    case 1:
        g_TOSwapEnvLanguage = MENU_FILES_ENGLISH;
        break;
    default:
        g_TOSwapEnvLanguage = MENU_FILES_MAIN;
        break;
    }
    g_TOSwapEnvDone = 0;
    g_TOSwapEnvExecFlag = 0;
    g_TOSwapEnvBattleReadIdx = 0;
}

/* Reads everything that depends on the language and returns when it is done. */
s32 TOSwapInternationalEnvExec(void)
{
    g_TOSwapEnvExecFlag = 1;
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_MENU_TEX, TOGetMenuTexAdrs());
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_BTL_MENU_TEX, TOGetBtlMenuTexAdrs());
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_STR_TEX, TOGetStrTexAdrs());
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_ICON_TEX, TOGetIconTexAdrs());
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_CLUT_PACK, TOGetClutPackAdrs());
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_CHANGE_MACRO, g_TOChangeMacroBuf);
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_ALBHED_TABLE, TOGetFFXToAlbhedTblAdrs());
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_SJIS_TABLE, g_TOSjisConvTable);
    TOSeqInitAllScene(SEQ_BANK_BATTLE);
    TODVDFileRead(g_TOSwapEnvLanguage, MENU_FILE_SEQ_BATTLE, g_TOSeqBattleData);
    TkMenuSetSceneDataAdrs(SEQ_BANK_BATTLE, g_TOSeqBattleData);
    TOSeqInitParam();
    MsBattleReadData();
    g_TOSwapEnvExecFlag = 0;
    g_TOSwapEnvDone = 1;
    return 1;
}

/* The same, one step in each call. Returns 1 when all is read. */
s32 TOSwapInternationalEnvExecNonBlock(void)
{
    s32 *state = &g_TOSwapEnvNBState;

    switch (*state) {
    case SWAP_START:
        g_TOSwapEnvExecFlag = 1;
        *state = SWAP_START_2;
        break;
    case SWAP_START_2:
        *state = SWAP_MENU_TEX;
        break;
    case SWAP_MENU_TEX:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_MENU_TEX, TOGetMenuTexAdrs());
        *state = SWAP_MENU_TEX_WAIT;
        break;
    case SWAP_MENU_TEX_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_BTL_MENU_TEX;
        }
        break;
    case SWAP_BTL_MENU_TEX:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_BTL_MENU_TEX, TOGetBtlMenuTexAdrs());
        *state = SWAP_BTL_MENU_TEX_WAIT;
        break;
    case SWAP_BTL_MENU_TEX_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_STR_TEX;
        }
        break;
    case SWAP_STR_TEX:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_STR_TEX, TOGetStrTexAdrs());
        *state = SWAP_STR_TEX_WAIT;
        break;
    case SWAP_STR_TEX_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_ICON_TEX;
        }
        break;
    case SWAP_ICON_TEX:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_ICON_TEX, TOGetIconTexAdrs());
        *state = SWAP_ICON_TEX_WAIT;
        break;
    case SWAP_ICON_TEX_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_CLUT_PACK;
        }
        break;
    case SWAP_CLUT_PACK:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_CLUT_PACK, TOGetClutPackAdrs());
        *state = SWAP_CLUT_PACK_WAIT;
        break;
    case SWAP_CLUT_PACK_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_CHANGE_MACRO;
        }
        break;
    case SWAP_CHANGE_MACRO:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_CHANGE_MACRO, g_TOChangeMacroBuf);
        *state = SWAP_CHANGE_MACRO_WAIT;
        break;
    case SWAP_CHANGE_MACRO_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_ALBHED_TABLE;
        }
        break;
    case SWAP_ALBHED_TABLE:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_ALBHED_TABLE, TOGetFFXToAlbhedTblAdrs());
        *state = SWAP_ALBHED_TABLE_WAIT;
        break;
    case SWAP_ALBHED_TABLE_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_SJIS_TABLE;
        }
        break;
    case SWAP_SJIS_TABLE:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_SJIS_TABLE, g_TOSjisConvTable);
        *state = SWAP_SJIS_TABLE_WAIT;
        break;
    case SWAP_SJIS_TABLE_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_STOP_SCENES;
        }
        break;
    case SWAP_STOP_SCENES:
        TOSeqInitAllScene(SEQ_BANK_BATTLE);
        *state = SWAP_SEQ_BATTLE;
        /* fallthrough */
    case SWAP_SEQ_BATTLE:
        TODVDFileStartRead(g_TOSwapEnvLanguage, MENU_FILE_SEQ_BATTLE, g_TOSeqBattleData);
        *state = SWAP_SEQ_BATTLE_WAIT;
        break;
    case SWAP_SEQ_BATTLE_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_SET_SCENE_DATA;
        }
        break;
    case SWAP_SET_SCENE_DATA:
        TkMenuSetSceneDataAdrs(SEQ_BANK_BATTLE, g_TOSeqBattleData);
        TOSeqInitParam();
        *state = SWAP_BATTLE_DATA;
        break;
    case SWAP_BATTLE_DATA:
        *state = SWAP_BATTLE_DATA_READ;
        g_TOSwapEnvBattleReadIdx = 0;
        break;
    case SWAP_BATTLE_DATA_READ:
        if (MsBattleReadDataNB(g_TOSwapEnvBattleReadIdx) != 0) {
            *state = SWAP_BATTLE_DATA_WAIT;
        } else {
            *state = SWAP_END;
        }
        break;
    case SWAP_BATTLE_DATA_WAIT:
        if (GetCD()->f8(1) == 0) {
            *state = SWAP_BATTLE_DATA_NEXT;
        }
        break;
    case SWAP_BATTLE_DATA_NEXT:
        *state = SWAP_BATTLE_DATA_READ;
        g_TOSwapEnvBattleReadIdx++;
        break;
    case SWAP_END:
        *state = SWAP_END_2;
        break;
    case SWAP_END_2:
        *state = SWAP_DONE;
        break;
    case SWAP_DONE:
        g_TOSwapEnvDone = 1;
        g_TOSwapEnvExecFlag = 0;
        break;
    }
    if (g_TODebugPrintFlag) {
        TODapsSetPos(0x1E, 0x1E);
        TODapsPrintf(g_TOSwapEnvReadStateFmt, g_TOSwapEnvNBState);
        TODapsPrintf(g_TOSwapEnvCountFmt, g_TOSwapEnvBattleReadIdx);
    }
    return g_TOSwapEnvDone;
}

s32 TOGetSwapEnvExecFlag(void)
{
    return g_TOSwapEnvExecFlag;
}

int TOGetMenuLangFileGroup(void)
{
    int swapFlag = TOGetFFXLangSwapFlag();

    if (swapFlag == 1 && MsGetSaveConfigEnglish() == swapFlag) {
        return MENU_FILES_ENGLISH;
    }
    return MENU_FILES_MAIN;
}

void TOSwapInternationalEnvInitMenu(int english)
{
    MsSetSaveConfigEnglish(english);
    g_TOSwapEnvMenuState = SWAP_MENU_START;
    switch (english) {
    case 1:
        g_TOSwapEnvMenuLanguage = MENU_FILES_ENGLISH;
        break;
    default:
        g_TOSwapEnvMenuLanguage = MENU_FILES_MAIN;
        break;
    }
    g_TOSwapEnvMenuDone = 0;
}

/* The menu itself needs only the text of its Atel script in the new language. */
int TOSwapInternationalEnvExecMenu(void)
{
    s32 *state = &g_TOSwapEnvMenuState;

    switch (*state) {
    case SWAP_MENU_START:
        *state = SWAP_MENU_START_2;
        break;
    case SWAP_MENU_START_2:
        *state = SWAP_MENU_TEXT;
        break;
    case SWAP_MENU_TEXT:
        TODVDFileStartRead(g_TOSwapEnvMenuLanguage, MENU_FILE_ATEL_TEXT, MENU_ATEL_TEXT);
        *state = SWAP_MENU_TEXT_WAIT;
        break;
    case SWAP_MENU_TEXT_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = SWAP_MENU_DONE;
        }
        break;
    case SWAP_MENU_DONE:
        g_TOSwapEnvMenuDone = 1;
        break;
    }
    return g_TOSwapEnvMenuDone;
}
