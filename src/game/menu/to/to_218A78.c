/* tu_243 0x218a78-0x21d048: low; ~TOBtlDrawInfoWin (config/tu_map.tsv) */
/* The information and Overdrive windows of the battle screen, updated and drawn every frame by the battle window code
 * in to_214650.c. They are the target info window with its scrolling text, the Libra window, the limit timer, and the
 * button, timing and stick input for the Overdrives of Auron, Tidus and Lulu, whose result goes to the battle code.
 * The Wakka window is driven by overlay 09609. The end draws HP, MP and Overdrive of the party. */
#include "common.h"
#include "ffx_features.h"
#include "ffx/menu_work_addr.h"
#include "ffx/battle_codes.h"
#include "ffx/battle_menu_ext.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/text.h"
#include "ffx/menu_track.h"
#include "ffx/globals.h"
#include "ffx/gs_psm.h"
#include "ffx/menu_vram.h"
#include "ffx/op_pad.h"
#include "ffx/menu_screens.h"
#include "ffx/btl_menu_window.h"
#include "ffx/language.h"

/* Rows of the target info window, argument kind of TOBtlElementLampFlags, and the colors of its bars */
enum { ELEMENT_WEAK = 0, ELEMENT_ABSORB = 1, ELEMENT_IMMUNE = 2, ELEMENT_HALVE = 3, ELEMENT_KIND_COUNT = 4 };
enum { BAR_STATUS = 5, BAR_LINE = 6 /* one pixel high, above a row */ };
enum {
    INFO_WIN_W = 0xA9,
    INFO_ROW_W = 0xA3, INFO_ROW_H = 0x10,
    BAR_END_W = 0x28 /* the left and right part of a bar */
};
enum { STATUS_TEXT_FRAMES = 20 }; /* a name of a state stays for this many frames after its first one, then comes the next */

/* LimitTimerState.state */
enum { LIMIT_TIMER_OFF = 0, LIMIT_TIMER_STANDBY = 1, LIMIT_TIMER_RUN = 2 };
#define LIMIT_TIMER_SE 0x8000004E

/* Lulu: a full turn of the stick is the four directions one after the other and the first one again. */
enum {
    LULU_STICK_UP_RIGHT = 4, LULU_STICK_DOWN_RIGHT = 5, LULU_STICK_DOWN_LEFT = 6, LULU_STICK_UP_LEFT = 7,
    LULU_STICK_NONE = 0xFF,
    LULU_STICK_LOW = 0x60, LULU_STICK_HIGH = 0xA0, /* the stick has to be past these */
    LULU_TURN_LENGTH = 5,
    LULU_MAX_CASTS = 16,
    LULU_FIRST_COMMAND = 0x3078
};

enum { SHAPE_INFO_WINDOW_TOP = 0x1AA, SHAPE_TIDUS_CURSOR = 0x1DD };

/* What a row of the status window shows, g_TOBtlStatusWinMode. 0 to 2 come from the command whose list or choice of a target is open. */
enum { STATUS_WIN_HP = 0, STATUS_WIN_MP = 1, STATUS_WIN_STATUS = 2, STATUS_WIN_NORMAL = 3 };
enum { STATUS_WIN_ROWS = 3, STATUS_WIN_STEPS = 10 /* frames in which a new HP or MP value is approached; the next one shows it exactly */ };

/* TODrawCommandValue */
enum { COMMAND_VALUE_MP = 0x100, COMMAND_VALUE_ITEMS = 0x200 };

void TOMkpBtlRatioNumber(float value, int x, int y, u32 color);
void TOBtlSetInfoWinMes(int chr);

extern u16 g_TOBtlInfoWinMesLastTarget;

extern char g_TOBtlValueSlashStr[];
void TOBtlDrawGradientBarThreePart(int x, int y, int w, int h, int bar);
void TOBtlDrawInfoWinElementLamp(int chr, int kind, int x, int y);
void TOBtlDrawInfoWinStatus(int unusedChr, int x, int y);

/* HP of the target, a row for each kind of element it has, and the names of its states in turn. */
void TOBtlDrawInfoWin(int chr, int x, int y)
{
    s16 h;
    s16 rowY;
    s16 rowX;
    int hpY;
    int weak;
    int absorbed;
    int immune;
    int halved;

    if (g_TOBtlInfoWinOpen != 0) {
        weak = TOBtlElementLampFlags(chr, ELEMENT_WEAK);
        absorbed = TOBtlElementLampFlags(chr, ELEMENT_ABSORB);
        immune = TOBtlElementLampFlags(chr, ELEMENT_IMMUNE);
        halved = TOBtlElementLampFlags(chr, ELEMENT_HALVE);
        h = 0x16;
        if (weak != 0) {
            h = 0x26;
        }
        if (absorbed != 0) {
            h += INFO_ROW_H;
        }
        if (immune != 0) {
            h += INFO_ROW_H;
        }
        if (halved != 0) {
            h += INFO_ROW_H;
        }
        if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
            if (g_TOBtlInfoWinParam.statusCount > 0) {
                h += 0x12;
            }
        } else {
            if (g_TOBtlInfoWinParam.statusCount > 0) {
                h += 0x18;
            }
        }
        TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
        TOMkpBtlWindowFrame(x, y, INFO_WIN_W, h);
        TOMkpShapeXY(SHAPE_INFO_WINDOW_TOP, x + 0x24, y);
        rowY = y + 3;
        rowX = x + 3;
        hpY = rowY + 2;
        TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_HP), rowX + 2, hpY);
        TOMkpValueFont3d80(MsGetRamChrHP(chr), rowX + 0x54, hpY, 0);
        TOMkpFont3d80String(g_TOBtlValueSlashStr, rowX + 0x5A, hpY);
        TOMkpValueFont3d80(MsGetRamChrHPmax(chr), rowX + 0xA0, hpY, 0);
        rowY += INFO_ROW_H;
        if (weak != 0) {
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, INFO_ROW_H, ELEMENT_WEAK);
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, 1, BAR_LINE);
            TOBtlDrawInfoWinElementLamp(chr, ELEMENT_WEAK, rowX, rowY);
            rowY += INFO_ROW_H;
        }
        if (absorbed != 0) {
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, INFO_ROW_H, ELEMENT_ABSORB);
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, 1, BAR_LINE);
            TOBtlDrawInfoWinElementLamp(chr, ELEMENT_ABSORB, rowX, rowY);
            rowY += INFO_ROW_H;
        }
        if (immune != 0) {
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, INFO_ROW_H, ELEMENT_IMMUNE);
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, 1, BAR_LINE);
            TOBtlDrawInfoWinElementLamp(chr, ELEMENT_IMMUNE, rowX, rowY);
            rowY += INFO_ROW_H;
        }
        if (halved != 0) {
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, INFO_ROW_H, ELEMENT_HALVE);
            TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, 1, BAR_LINE);
            TOBtlDrawInfoWinElementLamp(chr, ELEMENT_HALVE, rowX, rowY);
            rowY += INFO_ROW_H;
        }
        if (g_TOBtlInfoWinParam.statusCount > 0) {
            rowY += 2;
            if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
                TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, INFO_ROW_H, BAR_STATUS);
            } else {
                TOBtlDrawGradientBarThreePart(rowX, rowY, INFO_ROW_W, 0x16, BAR_STATUS);
            }
            TOBtlDrawInfoWinStatus(chr, rowX, rowY + 2);
            rowY += INFO_ROW_H; /* DEBT(FAKE): as after each part, but not read again; without it the call becomes a jump, 13 off */
        }
    }
}

void TOBtlInitInfoWinMes(void)
{
    int i;

    g_TOBtlInfoWinMesOpen = 0;
    g_TOBtlInfoWinMesLastTarget = BTL_CHR_NONE;
    g_TOBtlInfoWinMesOriginX = g_TOBtlHelpMesWH[0] + 0x50;
    g_TOBtlInfoWinMesOriginY = 0xC;
    g_TOBtlInfoWinMesScissorX1 = g_TOBtlHelpMesWH[0] + 0x50;
    g_TOBtlInfoWinMesScissorY1 = 0xC;
    g_TOBtlInfoWinMesScissorX2 = 0x1AE;
    g_TOBtlInfoWinMesScissorY2 = 0x24;
    g_TOBtlInfoWinMesCount = 0;
    for (i = 0; i < 4; i++) {
        g_TOBtlInfoWinMesPopups[i].state = INFO_MES_FREE;
        g_TOBtlInfoWinMesPopups[i].originX = g_TOBtlInfoWinMesOriginX;
        g_TOBtlInfoWinMesPopups[i].originY = g_TOBtlInfoWinMesOriginY;
        g_TOBtlInfoWinMesPopups[i].windowWidth = g_TOBtlInfoWinMesScissorX2 - g_TOBtlInfoWinMesScissorX1;
        g_TOBtlInfoWinMesPopups[i].x = g_TOBtlInfoWinMesScissorX1;
        g_TOBtlInfoWinMesPopups[i].y = g_TOBtlInfoWinMesScissorY1;
        g_TOBtlInfoWinMesPopups[i].textWidth = 0;
        g_TOBtlInfoWinMesPopups[i].text = 0;
    }
}

/* Moves the info text while an enemy is chosen as target. */
void TOBtlCtrlInfoWinMes(void)
{
    BattleMessagePopup popups[4];
    int i;
    int count;

    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget != 1) {
        g_TOBtlInfoWinMesOpen = 0;
        return;
    }
    if (MsMenuCheckLook() == -1 && (toTarget.selectedId >= BTL_MON_TOP && toTarget.selectedId < BTL_MON_END)) {
        if (g_TOBtlInfoWinMesLastTarget != toTarget.selectedId) {
            TOBtlSetInfoWinMes(toTarget.selectedId);
            g_TOBtlInfoWinMesLastTarget = toTarget.selectedId;
        }
        g_TOBtlInfoWinMesOpen = 1;
    } else {
        g_TOBtlInfoWinMesOpen = 0;
    }
    if (MsMenuCheckChrLive(toTarget.selectedId) == 1 && (toTarget.selectedId >= BTL_MON_TOP && toTarget.selectedId < BTL_MON_END)) {
        if (g_TOBtlInfoWinMesLastTarget != toTarget.selectedId) {
            TOBtlSetInfoWinMes(toTarget.selectedId);
            g_TOBtlInfoWinMesLastTarget = toTarget.selectedId;
        }
        g_TOBtlInfoWinMesOpen = 1;
    }
    if (g_TOBtlInfoWinMesPopups[0].state == INFO_MES_STILL) {
        return;
    }
    memset(popups, 0, sizeof(popups));
    for (i = 0; i < 4; i++) {
        if (g_TOBtlInfoWinMesPopups[i].state != INFO_MES_FREE) {
            g_TOBtlInfoWinMesPopups[i].x -= 2;
        }
    }
    for (i = 0; i < 3; i++) {
        if (g_TOBtlInfoWinMesPopups[i].state == INFO_MES_SCROLL
            && g_TOBtlInfoWinMesPopups[i].x + g_TOBtlInfoWinMesPopups[i].textWidth < g_TOBtlInfoWinMesScissorX2 - 0x14) {
            g_TOBtlInfoWinMesPopups[i + 1].state = INFO_MES_SCROLL;
            g_TOBtlInfoWinMesPopups[i + 1].x = g_TOBtlInfoWinMesScissorX2;
            g_TOBtlInfoWinMesPopups[i + 1].text = g_TOBtlInfoWinMesPopups[i].text;
            g_TOBtlInfoWinMesPopups[i + 1].y = g_TOBtlInfoWinMesPopups[i].y;
            g_TOBtlInfoWinMesPopups[i + 1].textWidth = g_TOBtlInfoWinMesPopups[i].textWidth;
            g_TOBtlInfoWinMesPopups[i].state = INFO_MES_LEAVE;
        }
    }
    for (i = 0; i < 4; i++) {
        if (g_TOBtlInfoWinMesPopups[i].state == INFO_MES_LEAVE
            && g_TOBtlInfoWinMesPopups[i].x + g_TOBtlInfoWinMesPopups[i].textWidth < g_TOBtlInfoWinMesScissorX1) {
            g_TOBtlInfoWinMesPopups[i].state = INFO_MES_FREE;
        }
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        if (g_TOBtlInfoWinMesPopups[i].state != INFO_MES_FREE) {
            popups[count] = g_TOBtlInfoWinMesPopups[i];
            count++;
        }
    }
    memcpy(g_TOBtlInfoWinMesPopups, popups, sizeof(popups));
    g_TOBtlInfoWinMesCount = count;
}


void TOBtlDrawInfoWinMes(int unusedChr)
{
    int i;

    if (g_TOBtlInfoWinMesOpen != 0 && (MsGetSaveMenu()->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) {
        TODrawScissorXY2(g_TOBtlInfoWinMesScissorX1, g_TOBtlInfoWinMesScissorY1, g_TOBtlInfoWinMesScissorX2, g_TOBtlInfoWinMesScissorY2);
        for (i = 0; i < 4; i++) {
            if (g_TOBtlInfoWinMesPopups[i].state != INFO_MES_FREE) {
                TOMkpBaseMesFontPlain(g_TOBtlInfoWinMesPopups[i].text, g_TOBtlInfoWinMesPopups[i].x, g_TOBtlInfoWinMesPopups[i].y);
            }
        }
        TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    }
}

void TOBtlSetInfoWinParam(int chr)
{
    s16 w;
    s16 h;
    int bits;
    int i;
    u8 *turns;
    u8 *text;

    memset(&g_TOBtlInfoWinParam, 0, sizeof(InfoWinParam));
    g_TOBtlInfoWinParam.character = chr;
    g_TOBtlInfoWinParam.framesLeft = STATUS_TEXT_FRAMES;
    g_TOBtlInfoWinParam.statusIndex = 0;
    g_TOBtlInfoWinParam.statusCount = 0;
    g_TOBtlInfoWinParam.hp = MsGetRamChrHP(chr);
    g_TOBtlInfoWinParam.maxHp = MsGetRamChrHPmax(chr);
    bits = MsMenuBitStatus(g_TOBtlInfoWinParam.character);
    for (i = 0; i <= BTL_ST_THREATEN; i++) {
        if ((bits >> i) & 1) {
            g_TOBtlInfoWinParam.statusText[g_TOBtlInfoWinParam.statusCount++] = i + BTL_TEXT_STATUS;
        }
    }
    turns = MsMenuCountStatus(g_TOBtlInfoWinParam.character);
    for (i = 0; i < BTL_TIMED_COUNT; i++) {
        if (turns[i] != 0) {
            g_TOBtlInfoWinParam.statusText[g_TOBtlInfoWinParam.statusCount++] = i + BTL_TEXT_TIMED_STATUS;
        }
    }
    bits = MsMenuBitStatus2(g_TOBtlInfoWinParam.character);
    for (i = 0; i <= BTL_ST2_DOOM; i++) {
        if ((bits >> i) & 1) {
            g_TOBtlInfoWinParam.statusText[g_TOBtlInfoWinParam.statusCount++] = i + BTL_TEXT_STATUS2;
        }
    }
    text = MsGetMenuChrInfo(chr, 1);
    _TOGetMessageWH(0, text, &w, &h, 0, 0);
    g_TOBtlInfoWinMesPopups[0].state = INFO_MES_SCROLL;
    g_TOBtlInfoWinMesPopups[0].textWidth = w;
    g_TOBtlInfoWinMesPopups[0].text = text;
    g_TOBtlInfoWinMesCount = 1;
}

void TOBtlSetInfoWinMes(int chr)
{
    s16 size[2];
    u8 *text;

    TOBtlInitInfoWinMes();
    text = MsGetMenuChrInfo(chr, 1);
    _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
    if (size[0] < g_TOBtlInfoWinMesPopups[0].windowWidth) {
        g_TOBtlInfoWinMesPopups[0].state = INFO_MES_STILL;
    } else {
        g_TOBtlInfoWinMesPopups[0].state = INFO_MES_SCROLL;
    }
    g_TOBtlInfoWinMesCount = 1;
    g_TOBtlInfoWinMesPopups[0].x = g_TOBtlInfoWinMesOriginX;
    g_TOBtlInfoWinMesPopups[0].y = g_TOBtlInfoWinMesOriginY;
    g_TOBtlInfoWinMesPopups[0].textWidth = size[0];
    g_TOBtlInfoWinMesPopups[0].text = text;
}

int TOBtlElementLampFlags(int chr, int kind)
{
    int elements; /* not set for any other kind; the callers have only these four */

    switch (kind) {
    case ELEMENT_WEAK:
        elements = MsMenuWeakElement(chr);
        break;
    case ELEMENT_ABSORB:
        elements = MsMenuAbsElement(chr);
        break;
    case ELEMENT_IMMUNE:
        elements = MsMenuInvElement(chr);
        break;
    case ELEMENT_HALVE:
        elements = MsMenuHalfElement(chr);
        break;
    }
    return elements;
}

void TOBtlDrawInfoWinElementLamp(int chr, int kind, int x, int y)
{
    V4Rect4 icon = g_TOBtlElementLampIconShapeIds;
    V4Rect4 off = g_TOBtlElementLampOffShapeIds; /* fire, thunder, water, ice; drawn over the lamp */
    u32 elements = TOBtlElementLampFlags(chr, kind);

    TOMkpShapeXY(icon.v[kind], x + 0x18, y);
    if (!(elements & BTL_ELEM_FIRE)) {
        TOMkpShapeXY(off.v[0], x + 0x18, y);
    }
    if (!((elements >> 2) & 1)) {
        TOMkpShapeXY(off.v[1], x + 0x18, y);
    }
    if (!((elements >> 3) & 1)) {
        TOMkpShapeXY(off.v[2], x + 0x18, y);
    }
    if (!((elements >> 1) & 1)) {
        TOMkpShapeXY(off.v[3], x + 0x18, y);
    }
}

void TOBtlDrawInfoWinStatus(int unusedChr, int x, int y)
{
    int size[2];
    u8 *text;

    if (--g_TOBtlInfoWinParam.framesLeft == -1) {
        g_TOBtlInfoWinParam.framesLeft = STATUS_TEXT_FRAMES;
        if (++g_TOBtlInfoWinParam.statusIndex == g_TOBtlInfoWinParam.statusCount) {
            g_TOBtlInfoWinParam.statusIndex = 0;
        }
    }
    text = MsMenuGetText(MENU_TEXT_MENU1, g_TOBtlInfoWinParam.statusText[g_TOBtlInfoWinParam.statusIndex], 1);
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
        TOTextWidth12Out(text, &size[0]);
        TOMkpStrFontMCode(text, x + (INFO_WIN_W - size[0]) / 2, y);
    } else {
        _TOGetMessageWH(0, text, (s16 *)&size[0], (s16 *)&size[1], 0, 0);
        TOMkpBaseMesFontPlain(text, x + (INFO_WIN_W - size[0]) / 2, y);
    }
}

/* Seven bars, four colors from left to right */
typedef struct {
    u8 c[7][4][4];
} LibraBarPal;

extern LibraBarPal g_TOBtlThreePartBarPal;

void TOBtlDrawGradientBarThreePart(int x, int y, int w, int h, int bar)
{
    R4Quad quad;
    LibraBarPal palette = g_TOBtlThreePartBarPal;
    s16 middleW = w - 2 * BAR_END_W;
    int middleX;

    TOSetPolyG4A_XYWH(&quad, x, y, BAR_END_W, h);
    TOSetPolyG4A_RGBA(&quad, 0, palette.c[bar][0][0], palette.c[bar][0][1], palette.c[bar][0][2], palette.c[bar][0][3]);
    TOSetPolyG4A_RGBA(&quad, 1, palette.c[bar][1][0], palette.c[bar][1][1], palette.c[bar][1][2], palette.c[bar][1][3]);
    TOSetPolyG4A_RGBA(&quad, 2, palette.c[bar][0][0], palette.c[bar][0][1], palette.c[bar][0][2], palette.c[bar][0][3]);
    TOSetPolyG4A_RGBA(&quad, 3, palette.c[bar][1][0], palette.c[bar][1][1], palette.c[bar][1][2], palette.c[bar][1][3]);
    TODrawPolyG4A(&quad);

    middleX = x + BAR_END_W;
    TOSetPolyG4A_XYWH(&quad, middleX, y, middleW, h);
    TOSetPolyG4A_RGBA(&quad, 0, palette.c[bar][1][0], palette.c[bar][1][1], palette.c[bar][1][2], palette.c[bar][1][3]);
    TOSetPolyG4A_RGBA(&quad, 1, palette.c[bar][2][0], palette.c[bar][2][1], palette.c[bar][2][2], palette.c[bar][2][3]);
    TOSetPolyG4A_RGBA(&quad, 2, palette.c[bar][1][0], palette.c[bar][1][1], palette.c[bar][1][2], palette.c[bar][1][3]);
    TOSetPolyG4A_RGBA(&quad, 3, palette.c[bar][2][0], palette.c[bar][2][1], palette.c[bar][2][2], palette.c[bar][2][3]);
    TODrawPolyG4A(&quad);

    TOSetPolyG4A_XYWH(&quad, middleX + middleW, y, BAR_END_W, h);
    TOSetPolyG4A_RGBA(&quad, 0, palette.c[bar][2][0], palette.c[bar][2][1], palette.c[bar][2][2], palette.c[bar][2][3]);
    TOSetPolyG4A_RGBA(&quad, 1, palette.c[bar][3][0], palette.c[bar][3][1], palette.c[bar][3][2], palette.c[bar][3][3]);
    TOSetPolyG4A_RGBA(&quad, 2, palette.c[bar][2][0], palette.c[bar][2][1], palette.c[bar][2][2], palette.c[bar][2][3]);
    TOSetPolyG4A_RGBA(&quad, 3, palette.c[bar][3][0], palette.c[bar][3][1], palette.c[bar][3][2], palette.c[bar][3][3]);
    TODrawPolyG4A(&quad);
}

/* The states that the target cannot get: a resistance of 0xFF, for Threaten the value 0, in the third group a set bit */
void TOBtlSetLibraWindowParam(int chr)
{
    int i;
    u8 *resist;
    u16 flags;

    g_TOBtlLibraState.info.framesLeft = STATUS_TEXT_FRAMES;
    g_TOBtlLibraState.info.character = chr;
    g_TOBtlLibraState.info.statusIndex = 0;
    g_TOBtlLibraState.info.statusCount = 0;
    g_TOBtlLibraState.info.hp = MsGetRamChrHP(chr);
    g_TOBtlLibraState.info.maxHp = MsGetRamChrHPmax(chr);
    resist = MsMenuDefBitStatus(chr);
    for (i = 0; i <= BTL_ST_THREATEN; i++) {
        if (i == BTL_ST_THREATEN) {
            if (resist[BTL_ST_THREATEN] == 0) {
                g_TOBtlLibraState.info.statusText[g_TOBtlLibraState.info.statusCount++] = BTL_ST_THREATEN + BTL_TEXT_STATUS;
            }
        } else {
            if (resist[i] == 0xFF) {
                g_TOBtlLibraState.info.statusText[g_TOBtlLibraState.info.statusCount++] = i + BTL_TEXT_STATUS;
            }
        }
    }
    resist = MsMenuDefCountStatus(chr);
    for (i = 0; i < BTL_TIMED_COUNT; i++) {
        if (resist[i] == 0xFF) {
            g_TOBtlLibraState.info.statusText[g_TOBtlLibraState.info.statusCount++] = i + BTL_TEXT_TIMED_STATUS;
        }
    }
    flags = MsMenuDefBitStatus2(chr);
    for (i = 0; i <= BTL_ST2_DOOM; i++) {
        if (i != BTL_ST2_AUTO_LIFE && ((flags >> i) & 1)) {
            g_TOBtlLibraState.info.statusText[g_TOBtlLibraState.info.statusCount++] = i + BTL_TEXT_STATUS2;
        }
    }
}

s16 TOBtlLibraGetState(void)
{
    return g_TOBtlLibraState.phase;
}

extern char g_TOBtlLibraSeqDum28[];
extern char g_TOBtlLibraSeqDum29[];
extern char g_TOBtlLibraSeqDumm2[];
extern char g_TOBtlLibraSeqDum37[];
extern char g_TOBtlLibraSeqDumm37[];
extern char g_TOBtlLibraSeqDum38[];
extern char g_TOBtlLibraSeqDumm38[];
extern char g_TOBtlLibraSeqDumm3[];
extern char g_TOBtlLibraSeqDumm1[];
extern char g_TOBtlLibraSeqDum39[];
extern char g_TOBtlLibraSeqDum30[];
extern s16 g_TOBtlLibraWinRectW __asm__(PORT_SYMBOL("g_TOBtlLibraWinRectY+2"));
extern s16 g_TOBtlLibraWinRectH;
extern s16 g_TOBtlLibraNameRectX;
extern s16 g_TOBtlLibraNameRectY;
extern s16 g_TOBtlLibraNameRectW;
extern s16 g_TOBtlLibraNameRectH;
extern s16 g_TOBtlLibraHpX;
extern s16 g_TOBtlLibraHpY;
extern s16 g_TOBtlLibraShape1F8X;
extern s16 g_TOBtlLibraShape1F8Y;
extern s16 g_TOBtlLibraStrValueX;
extern s16 g_TOBtlLibraStrValueY;
extern s16 g_TOBtlLibraShape1F9X;
extern s16 g_TOBtlLibraShape1F9Y;
extern s16 g_TOBtlLibraMagValueX;
extern s16 g_TOBtlLibraMagValueY;
extern s16 g_TOBtlLibraElementX;
extern s16 g_TOBtlLibraElementY;
extern s16 g_TOBtlLibraShape1FAX;
extern s16 g_TOBtlLibraShape1FAY;
extern s16 g_TOBtlLibraTextRectX;
extern s16 g_TOBtlLibraTextRectY;
extern s16 g_TOBtlLibraTextRectW;
extern s16 g_TOBtlLibraTextRectH;
extern s16 g_TOBtlLibraRightRectX;
extern s16 g_TOBtlLibraRightRectY;
extern s16 g_TOBtlLibraRightRectW;

void TOBtlInitLibraWindow(void)
{
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDum28, &g_TOBtlLibraWinRectX, &g_TOBtlLibraWinRectY, &g_TOBtlLibraWinRectW, &g_TOBtlLibraWinRectH);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDum29, &g_TOBtlLibraNameRectX, &g_TOBtlLibraNameRectY, &g_TOBtlLibraNameRectW, &g_TOBtlLibraNameRectH);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDumm2, &g_TOBtlLibraHpX, &g_TOBtlLibraHpY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDum37, &g_TOBtlLibraShape1F8X, &g_TOBtlLibraShape1F8Y);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDumm37, &g_TOBtlLibraStrValueX, &g_TOBtlLibraStrValueY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDum38, &g_TOBtlLibraShape1F9X, &g_TOBtlLibraShape1F9Y);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDumm38, &g_TOBtlLibraMagValueX, &g_TOBtlLibraMagValueY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDumm3, &g_TOBtlLibraElementX, &g_TOBtlLibraElementY);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDumm1, &g_TOBtlLibraShape1FAX, &g_TOBtlLibraShape1FAY);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDum39, &g_TOBtlLibraTextRectX, &g_TOBtlLibraTextRectY, &g_TOBtlLibraTextRectW, &g_TOBtlLibraTextRectH);
    TOSeqGetRect(SEQ_BANK_BATTLE, g_TOBtlLibraSeqDum30, &g_TOBtlLibraRightRectX, &g_TOBtlLibraRightRectY, &g_TOBtlLibraRightRectW, &g_TOBtlLibraRightRectH);
    memset(&g_TOBtlLibraState, 0, sizeof(LibraState));
    g_TOBtlLibraState.phase = LIBRA_CLOSED;
}

void TOBtlCtrlLibraWindow(void)
{
    switch (g_TOBtlLibraState.phase) {
    case LIBRA_CLOSED:
        break;
    case LIBRA_START:
        TOSeqStartSceneDrawContinue(SEQ_BANK_BATTLE, g_TOBtlLibraSeqBlib);
        g_TOBtlLibraState.phase++;
        break;
    case LIBRA_OPENING:
        if (TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlLibraSeqBlib) == 1) {
            g_TOBtlLibraState.phase++;
        }
        break;
    case LIBRA_WAIT:
        if (!(g_TOMenuPadTrigger & OP_PAD_CIRCLE)) {
            break;
        }
        SndPlayClick(BTL_SE_CURSOR);
        /* fallthrough */
    case LIBRA_OPEN:
    case LIBRA_CLOSE:
        g_TOBtlLibraState.phase++;
        break;
    case LIBRA_STOP_SCENE:
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlLibraSeqBlib);
        g_TOBtlLibraState.phase++;
        break;
    case LIBRA_END:
        g_TOBtlLibraState.phase = LIBRA_CLOSED;
        break;
    }
}

void TOBtlDrawLibraWindow(void)
{
    switch (g_TOBtlLibraState.phase) {
    case LIBRA_CLOSED:
    case LIBRA_START:
    case LIBRA_OPENING:
        break;
    case LIBRA_OPEN:
    case LIBRA_WAIT:
    case LIBRA_DONE:
    case LIBRA_CLOSE:
        _TOBtlDrawLibraLeft(g_TOBtlLibraWinRectX, g_TOBtlLibraWinRectY);
        _TOBtlDrawLibraRight(g_TOBtlLibraWinRectX, g_TOBtlLibraWinRectY);
        break;
    case LIBRA_STOP_SCENE:
    case LIBRA_END:
        break;
    }
}

void TOBtlOpenLibraWindow(int chr)
{
    g_TOBtlLibraState.phase = LIBRA_START;
    g_TOBtlLibraState.info.character = chr;
    TOBtlSetLibraWindowParam(chr);
}

void TOBtlLibraSetState6(void)
{
    g_TOBtlLibraState.phase = LIBRA_CLOSE;
}

void _TOBtlDrawLibraLeft(s32 x, s32 y)
{
    s16 size[2];
    int partX;
    int partY;
    int valueY;
    int i;

    _TOGetMessageWH(0, MsGetRamChrName(g_TOBtlLibraState.info.character), &size[0], &size[1], 0, 0);
    TOMkpBaseMesFont(MsGetRamChrName(g_TOBtlLibraState.info.character), x + g_TOBtlLibraNameRectX + (g_TOBtlLibraNameRectW - size[0]) / 2, y + g_TOBtlLibraNameRectY, 0);
    partX = x + g_TOBtlLibraHpX;
    partY = y + g_TOBtlLibraHpY;
    TODrawBoxXYWHC2(partX, partY, 0x9D, 0xE, 0x42000000, 0x42000000);
    TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_HP), partX, partY);
    valueY = partY + 1;
    TOMkpValueFont3d80(MsGetRamChrHP(g_TOBtlLibraState.info.character), partX + 0x50, valueY, 0);
    TOMkpFont3d80String(g_TOBtlValueSlashStr, partX + 0x55, valueY);
    TOMkpValueFont3d80(MsGetRamChrHPmax(g_TOBtlLibraState.info.character), partX + 0x9B, valueY, 0);
    TOMkpShapeXY(MENU_SHAPE_LIBRA_STRENGTH, g_TOBtlLibraWinRectX + g_TOBtlLibraShape1F8X, g_TOBtlLibraWinRectY + g_TOBtlLibraShape1F8Y);
    TOMkpValueFontMClutRight(MsGetRamChrStr(g_TOBtlLibraState.info.character), x + g_TOBtlLibraStrValueX, y + g_TOBtlLibraStrValueY, 0);
    TOMkpShapeXY(MENU_SHAPE_LIBRA_MAGIC, g_TOBtlLibraWinRectX + g_TOBtlLibraShape1F9X, g_TOBtlLibraWinRectY + g_TOBtlLibraShape1F9Y);
    TOMkpValueFontMClutRight(MsGetRamChrMag(g_TOBtlLibraState.info.character), x + g_TOBtlLibraMagValueX, y + g_TOBtlLibraMagValueY, 0);
    partX = x + g_TOBtlLibraElementX;
    partY = y + g_TOBtlLibraElementY;
    for (i = 0; i < ELEMENT_KIND_COUNT; i++) {
        TOBtlDrawGradientBarThreePart(partX, partY, INFO_ROW_W, INFO_ROW_H, i);
        TOBtlDrawGradientBarThreePart(partX, partY, INFO_ROW_W, 1, BAR_LINE);
        TOBtlDrawInfoWinElementLamp(g_TOBtlLibraState.info.character, i, partX, partY);
        partY += INFO_ROW_H;
    }
    TOBtlDrawGradientBarThreePart(partX, partY, INFO_ROW_W, 1, BAR_LINE);
    TOMkpShapeXY(0x1FA, x + g_TOBtlLibraShape1FAX, y + g_TOBtlLibraShape1FAY);
    if (g_TOBtlLibraState.info.statusCount > 0) {
        u8 *text;
        g_TOBtlLibraState.info.framesLeft--;
        if (g_TOBtlLibraState.info.framesLeft == -1) {
            g_TOBtlLibraState.info.framesLeft = STATUS_TEXT_FRAMES;
            g_TOBtlLibraState.info.statusIndex++;
            if (g_TOBtlLibraState.info.statusIndex == g_TOBtlLibraState.info.statusCount) {
                g_TOBtlLibraState.info.statusIndex = 0;
            }
        }
        text = MsMenuGetText(MENU_TEXT_MENU1, g_TOBtlLibraState.info.statusText[g_TOBtlLibraState.info.statusIndex], 1);
        _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
        TOMkpBaseMesFont(text, x + g_TOBtlLibraTextRectX + (g_TOBtlLibraTextRectW - size[0]) / 2, y + g_TOBtlLibraTextRectY, 0);
    }
}

void _TOBtlDrawLibraRight(s32 x, s32 y)
{
    s16 size[2];
    s32 widthDiff;
    s32 heightDiff;
    u8 *text;

    text = MsGetMenuChrInfo(g_TOBtlLibraChr, 2);
    _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
    widthDiff = g_TOBtlLibraRightRectW - size[0];
    heightDiff = g_TOBtlLibraRightRectH - size[1];
    TOMkpBaseMesFontPlain(text, x + g_TOBtlLibraRightRectX + widthDiff / 2, y + g_TOBtlLibraRightRectY + heightDiff / 2);
}

void TOBtlInitLimitTimer(void)
{
    g_TOBtlLimitTimer.unk08 = 0;
    g_TOBtlLimitTimer.elapsedFrames = 0;
    g_TOBtlLimitTimer.duration = 0;
    g_TOBtlLimitTimer.remaining = 0;
    g_TOBtlLimitTimer.displayed = 0;
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLimitTimerSeqDum201, &g_TOBtlLimitTimer.x, &g_TOBtlLimitTimer.y);
    g_TOBtlLimitTimer.state = LIMIT_TIMER_OFF;
    if (SndIsSepPlay(LIMIT_TIMER_SE) != 0) {
        SndSepStop(LIMIT_TIMER_SE);
    }
}

void TOBtlSetLimitTimerPos(s16 x, s16 y)
{
    g_TOBtlLimitTimer.x = x;
    g_TOBtlLimitTimer.y = y;
}

void TOBtlSetLimitTimerDuration(float seconds)
{
    g_TOBtlLimitTimer.duration = seconds;
    g_TOBtlLimitTimer.remaining = seconds;
    g_TOBtlLimitTimer.displayed = seconds;
    g_TOBtlLimitTimer.state = LIMIT_TIMER_STANDBY;
}

void TOBtlCtrlLimitTimer(void)
{
    int hundredths;

    if (g_TOBtlLimitTimer.state == LIMIT_TIMER_RUN) {
        g_TOBtlLimitTimer.elapsedFrames += 1.0f;
        if (TOGetFFXVideoMode() == TO_VIDEO_30_FPS) {
            g_TOBtlLimitTimer.remaining = g_TOBtlLimitTimer.duration - g_TOBtlLimitTimer.elapsedFrames / 30.0f;
        } else {
            g_TOBtlLimitTimer.remaining = g_TOBtlLimitTimer.duration - g_TOBtlLimitTimer.elapsedFrames / 25.0f;
        }
        if (g_TOBtlLimitTimer.remaining <= 0.0) {
            g_TOBtlLimitTimer.remaining = 0.0f;
            g_TOBtlLimitTimer.displayed = 0.0f;
        } else {
            /* only the tenths are true, the last digit is a random one */
            hundredths = MsRnd() % 10;
            g_TOBtlLimitTimer.displayed = (float)((int)(g_TOBtlLimitTimer.remaining * 10.0f) * 10 + hundredths) / 100.0f;
        }
    }
}

void TOBtlDrawLimitTimer(void)
{
    if (g_TOBtlLimitTimer.state == LIMIT_TIMER_OFF) {
        return;
    }
    if (g_TOBtlLimitTimer.displayed < 1.0) {
        TOMkpBtlRatioNumber(g_TOBtlLimitTimer.displayed, g_TOBtlLimitTimer.x, g_TOBtlLimitTimer.y, 0x80008080);
    } else {
        TOMkpBtlRatioNumber(g_TOBtlLimitTimer.displayed, g_TOBtlLimitTimer.x, g_TOBtlLimitTimer.y, 0x80808080);
    }
}

void TOBtlStartLimitTimer(void)
{
    if (g_TOBtlLimitTimer.state != LIMIT_TIMER_RUN) {
        g_TOBtlLimitTimer.state = LIMIT_TIMER_RUN;
        if (SndIsSepPlay(LIMIT_TIMER_SE) != 0) {
            return;
        }
        SndSepPlaySimple(LIMIT_TIMER_SE);
    }
}

void TOBtlStopLimitTimer(void)
{
    g_TOBtlLimitTimer.state = LIMIT_TIMER_STANDBY;
    if (SndIsSepPlay(LIMIT_TIMER_SE)) {
        SndSepStop(LIMIT_TIMER_SE);
    }
}

void TOBtlStandbyLimitTimer(void)
{
    g_TOBtlLimitTimer.state = LIMIT_TIMER_STANDBY;
    if (SndIsSepPlay(LIMIT_TIMER_SE)) {
        SndSepStop(LIMIT_TIMER_SE);
    }
}

void TOBtlClearLimitTimer(void)
{
    g_TOBtlLimitTimer.state = LIMIT_TIMER_OFF;
    if (SndIsSepPlay(LIMIT_TIMER_SE)) {
        SndSepStop(LIMIT_TIMER_SE);
    }
}

float TOBtlGetLimitTimerNowTime(void)
{
    return g_TOBtlLimitTimerNowTime;
}

float TOBtlGetLimitTimerStartTime(void)
{
    return g_TOBtlLimitTimerStartTime;
}

s16 TOBtlGetAuronLimitWindowStatus(void)
{
    return g_TOBtlAuronLimitWin.state;
}

void TOBtlInitAuronLimitWindow(void)
{
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOBtlLimitWinSeqDum225, &g_TOBtlLimitWinTextY);
    TOInitPadData();
    TOBtlInitLimitTimer();
    memset(&g_TOBtlAuronLimitWin, 0, sizeof(g_TOBtlAuronLimitWin));
    g_TOBtlAuronLimitWin.state = LIMIT_WIN_CLOSED;
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqDum217, &g_TOBtlAuronLimitWin.x, &g_TOBtlAuronLimitWin.y);
    g_TOBtlAuronLimitWin.position = 0;
    g_TOBtlAuronLimitWin.h6 = 4;
}

/* Auron: a row of buttons to press in order. A wrong one begins again. */
void TOBtlCtrlAuronLimitWindow(void)
{
    switch (g_TOBtlAuronLimitWin.state) {
    case LIMIT_WIN_CLOSED:
        break;
    case LIMIT_WIN_START:
        g_TOBtlAuronLimitSuccess = 0;
        TOSeqStartSceneDrawContinue(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro);
        g_TOBtlAuronLimitWin.state++;
        break;
    case LIMIT_WIN_OPENING:
        if (TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro) == 1) {
            TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro2);
            g_TOBtlAuronLimitWin.state++;
        }
        break;
    case LIMIT_WIN_STANDBY:
        TOBtlStandbyLimitTimer();
        g_TOBtlAuronLimitWin.state++;
        break;
    case LIMIT_WIN_INPUT:
        TOBtlStartLimitTimer();
        if (TOBtlGetLimitTimerNowTime() <= 0.0f) {
            g_TOBtlAuronLimitWin.state = LIMIT_WIN_FAILURE;
            break;
        }
        if (g_TOMenuPadTrigger != 0) {
            if (g_TOMenuPadTrigger == g_TOBtlAuronLimitWin.buttons[g_TOBtlAuronLimitWin.position]) {
                g_TOBtlAuronLimitWin.position++;
            } else {
                SndPlayClick(BTL_SE_LIMIT_MISS);
                g_TOBtlAuronLimitWin.position = 0;
            }
            if (g_TOBtlAuronLimitWin.position >= g_TOBtlAuronLimitWin.buttonCount) {
                g_TOBtlAuronLimitWin.state = LIMIT_WIN_SUCCESS;
            }
        }
        break;
    case LIMIT_WIN_SUCCESS:
        TOBtlStopLimitTimer();
        g_TOBtlAuronLimitSuccess = 1;
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBgood);
        SndPlayClick(BTL_SE_LIMIT_SUCCESS);
        g_TOBtlAuronLimitWin.state = LIMIT_WIN_SUCCESS_SCENE;
        break;
    case LIMIT_WIN_SUCCESS_SCENE:
        if (TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBgood) == 1) {
            TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro);
            TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro2);
            g_TOBtlAuronLimitWin.state = LIMIT_WIN_CLOSE;
        }
        break;
    case LIMIT_WIN_FAILURE:
        TOBtlStopLimitTimer();
        g_TOBtlAuronLimitSuccess = 0;
        g_TOBtlAuronLimitWin.state = LIMIT_WIN_STOP_SCENES;
        break;
    case LIMIT_WIN_STOP_SCENES:
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro);
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBauro2);
        g_TOBtlAuronLimitWin.state = LIMIT_WIN_CLOSE;
        break;
    case LIMIT_WIN_CLOSE:
        g_TOBtlAuronLimitWin.state++;
        break;
    case LIMIT_WIN_REPORT:
        MsMenuLimitSetRequest(PARTY_AURON, g_TOBtlAuronLimitSuccess, TOBtlGetLimitTimerNowTime(), TOBtlGetLimitTimerStartTime());
        TOBtlInitLimitTimer();
        g_TOBtlAuronLimitWin.state = LIMIT_WIN_CLOSED;
        break;
    }
}

void TOBtlDrawAuronLimitWindow(void)
{
    s16 size[2];
    u8 *text;
    int i;

    switch (g_TOBtlAuronLimitWin.state) {
    case LIMIT_WIN_CLOSED:
    case LIMIT_WIN_START:
    case LIMIT_WIN_OPENING:
    case LIMIT_WIN_SUCCESS:
    case LIMIT_WIN_SUCCESS_SCENE:
    case LIMIT_WIN_FAILURE:
    case LIMIT_WIN_STOP_SCENES:
    case LIMIT_WIN_CLOSE:
    case LIMIT_WIN_REPORT:
        break;
    case LIMIT_WIN_STANDBY:
    case LIMIT_WIN_INPUT:
        for (i = g_TOBtlAuronLimitWin.position; i < g_TOBtlAuronLimitWin.buttonCount; i++) {
            TOMkpPadButtonData(g_TOBtlAuronLimitWin.buttons[i], g_TOBtlAuronLimitWin.x + i * 30, g_TOBtlAuronLimitWin.y);
        }
        text = MsGetRomBtlText(BTL_TEXT_AURON_LIMIT, 0);
        _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
        TOMkpBaseMesFont(text, (MENU_SCREEN_W - size[0]) / 2, g_TOBtlLimitWinTextY, 0);
        break;
    }
}

void TOBtlOpenAuronLimitWindow(int kind)
{
    int level = 0;

    switch (kind) {
    case LIMIT_KIND(PARTY_AURON, 0):
        level = 0;
        break;
    case LIMIT_KIND(PARTY_AURON, 1):
        level = 1;
        break;
    case LIMIT_KIND(PARTY_AURON, 2):
        level = 2;
        break;
    case LIMIT_KIND(PARTY_AURON, 3):
        level = 3;
        break;
    }
    TOBtlSetLimitTimerDuration(NkzGetAuronLimitTime(level));
    g_TOBtlAuronLimitWin.buttons = (u16 *)NkzGetAuronLimitButtonData(level);
    for (g_TOBtlAuronLimitWin.buttonCount = 0; g_TOBtlAuronLimitWin.buttons[g_TOBtlAuronLimitWin.buttonCount] != 0xFFFF; g_TOBtlAuronLimitWin.buttonCount++) {
    }
    g_TOBtlAuronLimitWin.state = LIMIT_WIN_START;
}

void TOBtlCloseAuronLimitWindow(void)
{
    g_TOBtlAuronLimitWin.state = LIMIT_WIN_CLOSE;
}

s16 TOBtlGetTidusLimitWindowStatus(void)
{
    return g_TOBtlTidusLimitWin.state;
}

void TOBtlInitTidusLimitWindow(void)
{
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOBtlLimitWinSeqDum225, &g_TOBtlLimitWinTextY);
    TOInitPadData();
    TOBtlInitLimitTimer();
    memset(&g_TOBtlTidusLimitWin, 0, sizeof(g_TOBtlTidusLimitWin));
    g_TOBtlTidusLimitWin.state = LIMIT_WIN_CLOSED;
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqDum202, &g_TOBtlTidusLimitWin.x, &g_TOBtlTidusLimitWin.y);
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqDum2021, &g_TOBtlTidusLimitWin.width);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqDum203, &g_TOBtlTidusLimitWin.targetColor);
}

/* Tidus: a cursor runs to and fro, circle has to be pressed inside the target. */
void TOBtlCtrlTidusLimitWindow(void)
{
    switch (g_TOBtlTidusLimitWin.state) {
    case LIMIT_WIN_CLOSED:
        break;
    case LIMIT_WIN_START:
        g_TOBtlTidusLimitSuccess = 0;
        TOSeqStartSceneDrawContinue(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqBtidu);
        g_TOBtlTidusLimitWin.state++;
        break;
    case LIMIT_WIN_OPENING:
        if (TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqBtidu) == 1) {
            g_TOBtlTidusLimitWin.state++;
        }
        break;
    case LIMIT_WIN_STANDBY:
        TOBtlStandbyLimitTimer();
        g_TOBtlTidusLimitWin.state++;
        break;
    case LIMIT_WIN_INPUT: {
        int previousTrigger;
        int trigger;
        int cursorX;

        TOBtlStartLimitTimer();
        previousTrigger = TkGetControlerTrigHist(0, 0, -1);
        trigger = TkGetControlerTrigHist(0, 0, 0);
        if (TOBtlGetLimitTimerNowTime() <= 0.0f) {
            g_TOBtlTidusLimitWin.state = LIMIT_WIN_FAILURE;
            break;
        }
        if (previousTrigger & OP_PAD_CIRCLE) {
            cursorX = g_TOBtlTidusLimitWin.cursorX;
            if (cursorX >= g_TOBtlTidusLimitWin.targetLeft && cursorX <= g_TOBtlTidusLimitWin.targetRight) {
                g_TOBtlTidusLimitWin.state = LIMIT_WIN_SUCCESS;
                break;
            }
            SndPlayClick(BTL_SE_ERROR);
            g_TOBtlTidusLimitWin.cursorSpeed = (g_TOBtlTidusLimitWin.cursorSpeed < 0) ? -g_TOBtlTidusLimitWin.cursorSpeed : g_TOBtlTidusLimitWin.cursorSpeed;
            g_TOBtlTidusLimitWin.cursorX = g_TOBtlTidusLimitWin.x;
        } else if (trigger & OP_PAD_CIRCLE) {
            cursorX = g_TOBtlTidusLimitWin.cursorX;
            if (cursorX >= g_TOBtlTidusLimitWin.targetLeft && cursorX <= g_TOBtlTidusLimitWin.targetRight) {
                g_TOBtlTidusLimitWin.state = LIMIT_WIN_SUCCESS;
                break;
            }
            SndPlayClick(BTL_SE_ERROR);
            g_TOBtlTidusLimitWin.cursorSpeed = (g_TOBtlTidusLimitWin.cursorSpeed < 0) ? -g_TOBtlTidusLimitWin.cursorSpeed : g_TOBtlTidusLimitWin.cursorSpeed;
            g_TOBtlTidusLimitWin.cursorX = g_TOBtlTidusLimitWin.x;
        }
        g_TOBtlTidusLimitWin.cursorX += g_TOBtlTidusLimitWin.cursorSpeed;
        if (g_TOBtlTidusLimitWin.cursorX > g_TOBtlTidusLimitWin.x + g_TOBtlTidusLimitWin.width) {
            g_TOBtlTidusLimitWin.cursorX = (g_TOBtlTidusLimitWin.x + g_TOBtlTidusLimitWin.width) - (g_TOBtlTidusLimitWin.cursorX - (g_TOBtlTidusLimitWin.x + g_TOBtlTidusLimitWin.width));
            g_TOBtlTidusLimitWin.cursorSpeed *= -1;
        }
        if (g_TOBtlTidusLimitWin.cursorX < g_TOBtlTidusLimitWin.x) {
            g_TOBtlTidusLimitWin.cursorX = g_TOBtlTidusLimitWin.x + (g_TOBtlTidusLimitWin.x - g_TOBtlTidusLimitWin.cursorX);
            g_TOBtlTidusLimitWin.cursorSpeed *= -1;
        }
        break;
    }
    case LIMIT_WIN_SUCCESS:
        TOBtlStopLimitTimer();
        g_TOBtlTidusLimitSuccess = 1;
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBgood);
        SndPlayClick(BTL_SE_LIMIT_SUCCESS);
        g_TOBtlTidusLimitWin.state = LIMIT_WIN_SUCCESS_SCENE;
        break;
    case LIMIT_WIN_SUCCESS_SCENE:
        if (TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBgood) == 1) {
            TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqBtidu);
            g_TOBtlTidusLimitWin.state = LIMIT_WIN_CLOSE;
        }
        break;
    case LIMIT_WIN_FAILURE:
        TOBtlStopLimitTimer();
        g_TOBtlTidusLimitSuccess = 0;
        g_TOBtlTidusLimitWin.state = LIMIT_WIN_STOP_SCENES;
        break;
    case LIMIT_WIN_STOP_SCENES:
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlTidusLimitSeqBtidu);
        g_TOBtlTidusLimitWin.state = LIMIT_WIN_CLOSE;
        break;
    case LIMIT_WIN_CLOSE:
        g_TOBtlTidusLimitWin.state++;
        break;
    case LIMIT_WIN_REPORT:
        MsMenuLimitSetRequest(PARTY_TIDUS, g_TOBtlTidusLimitSuccess, TOBtlGetLimitTimerNowTime(), TOBtlGetLimitTimerStartTime());
        TOBtlInitLimitTimer();
        g_TOBtlTidusLimitWin.state = LIMIT_WIN_CLOSED;
        break;
    }
}

void TOBtlDrawTidusLimitWindow(void)
{
    s16 size[2];
    u8 *text;

    switch (g_TOBtlTidusLimitWin.state) {
    case LIMIT_WIN_CLOSED:
    case LIMIT_WIN_START:
    case LIMIT_WIN_OPENING:
    case LIMIT_WIN_SUCCESS:
    case LIMIT_WIN_SUCCESS_SCENE:
    case LIMIT_WIN_FAILURE:
    case LIMIT_WIN_STOP_SCENES:
    case LIMIT_WIN_CLOSE:
    case LIMIT_WIN_REPORT:
        break;
    case LIMIT_WIN_STANDBY:
    case LIMIT_WIN_INPUT:
        TOMkpShapeThreePartBar(g_TOBtlTidusLimitWin.x, g_TOBtlTidusLimitWin.y, g_TOBtlTidusLimitWin.width);
        TODrawBoxXYWHC2(g_TOBtlTidusLimitWin.targetLeft, g_TOBtlTidusLimitWin.y, g_TOBtlTidusLimitWin.targetWidth, 9, g_TOBtlTidusLimitWin.targetColor, g_TOBtlTidusLimitWin.targetColor);
        TOMkpShapeXY(SHAPE_TIDUS_CURSOR, g_TOBtlTidusLimitWin.cursorX, g_TOBtlTidusLimitWin.y);
        text = MsGetRomBtlText(BTL_TEXT_TIDUS_LIMIT, 0);
        _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
        TOMkpBaseMesFont(text, (MENU_SCREEN_W - size[0]) / 2, g_TOBtlLimitWinTextY, 0);
        break;
    }
}

void TOBtlOpenTidusLimitWindow(int kind)
{
    int level = 0;

    switch (kind) {
    case LIMIT_KIND(PARTY_TIDUS, 0):
        level = 0;
        break;
    case LIMIT_KIND(PARTY_TIDUS, 1):
        level = 1;
        break;
    case LIMIT_KIND(PARTY_TIDUS, 2):
        level = 2;
        break;
    case LIMIT_KIND(PARTY_TIDUS, 3):
        level = 3;
        break;
    }
    TOBtlSetLimitTimerDuration(NkzGetTidusLimitTime(level));
    g_TOBtlTidusLimitWin.cursorSpeed = NkzGetTidusLimitCursorSpeed(level);
    g_TOBtlTidusLimitWin.cursorX = g_TOBtlTidusLimitWin.x;
    g_TOBtlTidusLimitWin.targetWidth = NkzGetTidusLimitTargetWidth(level);
    g_TOBtlTidusLimitWin.targetLeft = g_TOBtlTidusLimitWin.x + g_TOBtlTidusLimitWin.width / 2 - g_TOBtlTidusLimitWin.targetWidth / 2;
    g_TOBtlTidusLimitWin.targetRight = g_TOBtlTidusLimitWin.x + g_TOBtlTidusLimitWin.width / 2 + g_TOBtlTidusLimitWin.targetWidth / 2;
    g_TOBtlTidusLimitWin.state = LIMIT_WIN_START;
}

void TOBtlCloseTidusLimitWindow(void)
{
    g_TOBtlTidusLimitWin.state = LIMIT_WIN_CLOSE;
}

s16 TOBtlGetLuluLimitWindowStatus(void)
{
    return g_TOBtlLuluLimitWin.state;
}

void TOBtlInitLuluLimitWindow(void)
{
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOBtlLimitWinSeqDum225, &g_TOBtlLimitWinTextY);
    TOInitPadData();
    TOBtlInitLimitTimer();
    memset(&g_TOBtlLuluLimitWin, 0, sizeof(g_TOBtlLuluLimitWin));
    g_TOBtlLuluLimitWin.state = LULU_WIN_CLOSED;
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqDum209, &g_TOBtlLuluLimitWin.x, &g_TOBtlLuluLimitWin.y);
    g_TOBtlLuluLimitWin.width = 0xC0;
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqDum210, &g_TOBtlLuluLimitWin.color0);
    TOSeqGetColor(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqDum211, &g_TOBtlLuluLimitWin.color1);
    TOSeqGetPoint(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqDum212, &g_TOBtlLuluLimitWin.countX, &g_TOBtlLuluLimitWin.countY);
}

/* Lulu: each full turn of the stick, in either direction, counts towards one more cast. */
void TOBtlCtrlLuluLimitWindow(void)
{
    DirSeq8 clockwise = g_TOBtlLuluLimitClockwiseSeq;
    DirSeq8 counterClockwise = g_TOBtlLuluLimitCounterClockwiseSeq;
    int dir = LULU_STICK_NONE;
    int i;

    switch (g_TOBtlLuluLimitWin.state) {
    case LULU_WIN_CLOSED:
        break;
    case LULU_WIN_START:
        TOSeqStartSceneDrawContinue(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqBlulu);
        g_TOBtlLuluLimitWin.state++;
        break;
    case LULU_WIN_OPENING:
        if (TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqBlulu) == 1) {
            TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqBlulu2);
            g_TOBtlLuluLimitWin.state++;
        }
        break;
    case LULU_WIN_START_TIMER:
        TOBtlStartLimitTimer();
        g_TOBtlLuluLimitWin.state++;
        break;
    case LULU_WIN_INPUT:
        if (TOBtlGetLimitTimerNowTime() <= 0.0f) {
            g_TOBtlLuluLimitWin.state = LULU_WIN_REPORT;
            break;
        }
        for (i = 0; i < 2; i++) {
            u8 stickX;
            u8 stickY;

            if (i == 0) {
                stickX = TkGetControlerAnalogHist(0, 0, PAD_AXIS_RIGHT_X, -1);
                stickY = TkGetControlerAnalogHist(0, 0, PAD_AXIS_RIGHT_Y, -1);
            } else {
                stickX = TkGetControlerAnalogHist(0, 0, PAD_AXIS_RIGHT_X, 0);
                stickY = TkGetControlerAnalogHist(0, 0, PAD_AXIS_RIGHT_Y, 0);
            }
            if (stickX >= LULU_STICK_HIGH && stickY < LULU_STICK_LOW) {
                dir = LULU_STICK_UP_RIGHT;
            } else if (stickX >= LULU_STICK_HIGH && stickY >= LULU_STICK_HIGH) {
                dir = LULU_STICK_DOWN_RIGHT;
            } else if (stickX < LULU_STICK_LOW && stickY >= LULU_STICK_HIGH) {
                dir = LULU_STICK_DOWN_LEFT;
            } else if (stickX < LULU_STICK_LOW && stickY < LULU_STICK_LOW) {
                dir = LULU_STICK_UP_LEFT;
            }
            if (dir != LULU_STICK_NONE) {
                if (g_TOBtlLuluLimitWin.seqCount == 0) {
                    g_TOBtlLuluLimitWin.seq[0] = dir;
                    g_TOBtlLuluLimitWin.seqCount++;
                } else if (g_TOBtlLuluLimitWin.seq[g_TOBtlLuluLimitWin.seqCount - 1] != dir) {
                    g_TOBtlLuluLimitWin.seq[g_TOBtlLuluLimitWin.seqCount++] = dir;
                }
            }
        }
        if (g_TOBtlLuluLimitWin.seqCount >= LULU_TURN_LENGTH) {
            s8 first = g_TOBtlLuluLimitWin.seq[0];

            if (memcmp(g_TOBtlLuluLimitWin.seq, &clockwise.d[first - LULU_STICK_UP_RIGHT], LULU_TURN_LENGTH) == 0
                || memcmp(g_TOBtlLuluLimitWin.seq, &counterClockwise.d[LULU_STICK_UP_LEFT - first], LULU_TURN_LENGTH) == 0) {
                TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqBgoodl);
                if (g_TOBtlLuluLimitWin.casts >= LULU_MAX_CASTS) {
                    g_TOBtlLuluLimitWin.casts = LULU_MAX_CASTS;
                } else {
                    g_TOBtlLuluLimitWin.turns++;
                    if (g_TOBtlLuluLimitWin.turns >= g_TOBtlLuluLimitThresholdTbl[g_TOBtlLuluLimitWin.casts]) {
                        g_TOBtlLuluLimitWin.casts++;
                    }
                }
            }
            memmove(g_TOBtlLuluLimitWin.seq, &g_TOBtlLuluLimitWin.seq[4], 0xC);
            g_TOBtlLuluLimitWin.seqCount = 0;
        }
        if (g_TOBtlLuluLimitWin.fill < (g_TOBtlLuluLimitWin.width / LULU_MAX_CASTS) * g_TOBtlLuluLimitWin.casts) {
            g_TOBtlLuluLimitWin.fill += 3;
        } else {
            g_TOBtlLuluLimitWin.fill = (g_TOBtlLuluLimitWin.width / LULU_MAX_CASTS) * g_TOBtlLuluLimitWin.casts;
        }
        break;
    case LULU_WIN_5:
        break;
    case LULU_WIN_REPORT:
        TOBtlStopLimitTimer();
        TOBtlInitLimitTimer();
        MsMenuLimitSetRequest(PARTY_LULU, g_TOBtlLuluLimitWin.casts, TOBtlGetLimitTimerNowTime(), TOBtlGetLimitTimerStartTime());
        g_TOBtlLuluLimitWin.state = LULU_WIN_CLOSE;
        break;
    case LULU_WIN_CLOSE:
        g_TOBtlLuluLimitWin.state++;
        break;
    case LULU_WIN_STOP_SCENES:
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqBlulu);
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlLuluLimitSeqBlulu2);
        g_TOBtlLuluLimitWin.state++;
        break;
    case LULU_WIN_END:
        g_TOBtlLuluLimitWin.state = LULU_WIN_CLOSED;
        break;
    }
}

void TOBtlDrawLuluLimitWindow(void)
{
    s16 size[2];
    u8 *text;

    switch (g_TOBtlLuluLimitWin.state) {
    case LULU_WIN_CLOSED:
    case LULU_WIN_START:
    case LULU_WIN_OPENING:
    case LULU_WIN_5:
    case LULU_WIN_REPORT:
    case LULU_WIN_CLOSE:
    case LULU_WIN_STOP_SCENES:
    case LULU_WIN_END:
        break;
    case LULU_WIN_START_TIMER:
    case LULU_WIN_INPUT:
        TOMkpBtlLimitLuluMidareCounter(g_TOBtlLuluLimitWin.casts, g_TOBtlLuluLimitWin.countX, g_TOBtlLuluLimitWin.countY, 0x80808080);
        TODrawBoxXYWHC2FW(g_TOBtlLuluLimitWin.x, g_TOBtlLuluLimitWin.y, g_TOBtlLuluLimitWin.fill, 9, g_TOBtlLuluLimitWin.color0, g_TOBtlLuluLimitWin.color1, g_TOBtlLuluLimitWin.width);
        TOMkpShapeThreePartBar(g_TOBtlLuluLimitWin.x, g_TOBtlLuluLimitWin.y, g_TOBtlLuluLimitWin.width);
        text = MsGetRomBtlText(BTL_TEXT_LULU_LIMIT, 0);
        _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
        TOMkpBaseMesFont(text, (MENU_SCREEN_W - size[0]) / 2, g_TOBtlLimitWinTextY, 0);
        break;
    }
}

void TOBtlOpenLuluLimitWindow(s32 commandId)
{
    s32 kind = commandId - LULU_FIRST_COMMAND;

    TOBtlSetLimitTimerDuration(NkzGetLuluLimitTime(kind));
    NkzSetLuluLimitTbl(kind);
    g_TOBtlLuluLimitWin.casts = 1;
    g_TOBtlLuluLimitWin.turns = *g_TOBtlLuluLimitThresholdTbl;
    g_TOBtlLuluLimitWin.fill = 3;
    g_TOBtlLuluLimitWin.state = LULU_WIN_START;
}

void TOBtlCloseLuluLimitWindow(void)
{
    g_TOBtlLuluLimitWin.state = LULU_WIN_CLOSE;
}

/* Sixteen digits: the turns of the stick that each further cast needs. */
void TOBtlSetLuluLimitTbl(u8 *digits)
{
    int i;

    for (i = 0; i < LULU_MAX_CASTS; i++) {
        if (i == 0) {
            g_TOBtlLuluLimitThresholdTbl[0] = digits[0] - '0';
        } else {
            int step = digits[i] - '0';

            g_TOBtlLuluLimitThresholdTbl[i] = g_TOBtlLuluLimitThresholdTbl[i - 1] + step;
        }
    }
}

void TOBtlInitWakkaLimitWindow(void)
{
    TOInitPadData();
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOBtlLimitWinSeqDum225, &g_TOBtlLimitWinTextY);
    g_TOBtlWakkaLimitWinState = 0;
}

void TOBtlOpenWakkaLimitWindow(void)
{
    TOBtlCloseSignWindow();
    TOSeqStartSceneDrawContinue(SEQ_BANK_BATTLE, g_TOBtlWakkaLimitSeqBwakk);
    g_TOBtlWakkaLimitWinState = 1;
}

void TOBtlCloseWakkaLimitWindow(void)
{
    TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlWakkaLimitSeqBwakk);
    g_TOBtlWakkaLimitWinState = 0;
}

int TOBtlGetWakkaLimitWindowStatus(void)
{
    if (g_TOBtlWakkaLimitWinState == 1) {
        return TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlWakkaLimitSeqBwakk);
    }
    return 0;
}

void TOBtlStartWakkaSuccessAnm(void)
{
    TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBgood);
    SndPlayClick(BTL_SE_LIMIT_SUCCESS);
}

int TOBtlGetWakkaSuccessAnmStatus(void)
{
    return TOSeqCheckTermScene(SEQ_BANK_BATTLE, g_TOBtlAuronLimitSeqBgood);
}

void TOBtlDrawWakkaLimitWindow(void)
{
    s16 size[2];
    u8 *text;

    if (g_TOBtlWakkaLimitWinState != 0) {
        TOTransTexture();
        TOTransImageHL(TOGetBtlMenuTexAdrs(), TO_VRAM_BTL_MENU, SCE_GS_PSMT8, 0, 0, 0x100, 0x100);
        TOSetPktBuffAdrs((sptr)EE_ADDR(TO_BUF_CMD_REC_ADDR), TO_BUF_CMD_REC_SIZE, CMD_REC_KICK_LIMIT);
        TOOpenPktbuff();
        TOSeqDraw(SEQ_BANK_BATTLE, 4);
        if (TOSeqGetSceneStatus(SEQ_BANK_BATTLE, g_TOBtlWakkaLimitSeqBwakk) == SEQ_SLOT_LOOP) {
            text = MsGetRomBtlText(BTL_TEXT_WAKKA_LIMIT, 0);
            _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
            TOMkpBaseMesFont(text, (MENU_SCREEN_W - size[0]) / 2, g_TOBtlLimitWinTextY, 0);
        }
        TOClosePktbuff();
        TODrawKick();
    }
}

void TOBtlPadScrollNop(BattleMenuWindow *window)
{
}

void TOBtlPadScrollUp(BattleMenuWindow *window)
{
    BtlPadScrollData scroll = D_00571140; /* DEBT(FAKE): an initialized copy that is never read; without it 16 instructions off */

    window->scrollY -= TOGetLineFeedHeight();
    window->draw = TOBtlPadScrollNop;
}

void TOBtlPadScrollDown(BattleMenuWindow *window)
{
    BtlPadScrollData scroll = D_00571140; /* DEBT(FAKE): the same, 18 instructions off */

    if (D_003249B4 == 0) {
        g_TOBtlPadScrollStart = window->scrollY;
    }
    window->scrollY += TOGetLineFeedHeight();
    window->draw = TOBtlPadScrollNop;
}

void TODrawCommandValue(int owner, int commandId, int kind, int x, int y, int color)
{
    u8 *textBase;
    int value; /* not set for any other kind; nothing calls this function */
    BattleActionData *command = MsGetComData(commandId, &textBase);

    switch (kind) {
    case COMMAND_VALUE_MP:
        value = MsGetCommandMP(owner, command);
        break;
    case COMMAND_VALUE_ITEMS:
        value = MsGetSaveItemNum(commandId);
        break;
    }
    if (value != 0) {
        TOMkpValueFontLClutRightType(2, value, x, y, color);
    }
}

typedef struct {
    u8 pad00[0xC];
    s32 hp;
    s32 hp_disp;  /* shown, comes nearer to hp by hp_step in each frame */
    s32 hp_step;
    s8 hp_frames; /* left */
    u8 hp_color;
    u8 pad1A[0xA];
    s32 mp;
    s32 mp_disp;
    s32 mp_step;
    s8 mp_frames;
    u8 mp_color;
    u8 pad32[2];
    s32 lim;      /* width of the overdrive gauge */
    s32 lim_disp;
    s16 timer;    /* until the next state is shown */
    s16 st_index;
    s16 st_cnt;
    u16 st_buf[0x27];
} BtlStatusWinEnt;

extern u16 g_TOBtlStatusWinChrIds[STATUS_WIN_ROWS];
extern BtlStatusWinEnt g_TOBtlStatusWinEnt[STATUS_WIN_ROWS];
int TOBtlMakeStatusBuff(int chr, u16 *textIds);

void TOBtlInitStatusWin(void)
{
    s32 count;
    u16 *ids;
    int i;

    memset(g_TOBtlStatusWinEnt, 0, sizeof(g_TOBtlStatusWinEnt));
    ids = TOGetSaveWindow(0, BTL_WINDOW_STATUS, &count);
    for (i = 0; i < STATUS_WIN_ROWS; i++) {
        g_TOBtlStatusWinChrIds[i] = ids[i];
    }
    for (i = 0; i < STATUS_WIN_ROWS; i++) {
        if (g_TOBtlStatusWinChrIds[i] != BTL_CHR_NONE) {
            int gauge;
            int gaugeMax;

            g_TOBtlStatusWinEnt[i].hp_disp = g_TOBtlStatusWinEnt[i].hp = MsGetRamChrHP(g_TOBtlStatusWinChrIds[i]);
            g_TOBtlStatusWinEnt[i].hp_step = 0;
            g_TOBtlStatusWinEnt[i].hp_frames = 0;

            g_TOBtlStatusWinEnt[i].mp_disp = g_TOBtlStatusWinEnt[i].mp = MsGetRamChrMP(g_TOBtlStatusWinChrIds[i]);
            g_TOBtlStatusWinEnt[i].mp_step = 0;
            g_TOBtlStatusWinEnt[i].mp_frames = 0;

            gauge = MsGetChrLimitGauge(g_TOBtlStatusWinChrIds[i]);
            gaugeMax = MsGetChrLimitGaugeMax(g_TOBtlStatusWinChrIds[i]);
            g_TOBtlStatusWinEnt[i].lim_disp = g_TOBtlStatusWinEnt[i].lim = (gauge * g_TOBtlGaugeFillW) / gaugeMax;
            g_TOBtlStatusWinEnt[i].st_cnt = TOBtlMakeStatusBuff(g_TOBtlStatusWinChrIds[i], g_TOBtlStatusWinEnt[i].st_buf);
            g_TOBtlStatusWinEnt[i].timer = STATUS_TEXT_FRAMES;
        }
    }
}

void TOBtlSetStatusWinMode(s8 mode);

void TOBtlCtrlStatusWin(void)
{
    u8 *textBase;
    s32 count;
    u16 *ids;
    int i;

    if (g_TOBtlActiveChrIdx == BTL_CHR_NONE) {
        TOBtlSetStatusWinMode(STATUS_WIN_NORMAL);
    } else {
        BattleActionData *command = MsGetComData(g_TOBtlMenuWindowStack[g_BtlActionDepth].commandId, &textBase);
        u8 flags = command->menuTargetFlags;
        if (flags & 1) {
            int mode = (flags >> 1) & 3;
            if (g_TOBtlStatusWinMode != mode) {
                TOBtlInitStatusWin();
            }
            TOBtlSetStatusWinMode(mode);
        } else {
            TOBtlInitStatusWin();
            TOBtlSetStatusWinMode(STATUS_WIN_NORMAL);
        }
    }

    ids = TOGetSaveWindow(0, BTL_WINDOW_STATUS, &count);
    if (memcmp(ids, g_TOBtlStatusWinChrIds, STATUS_WIN_ROWS * sizeof(u16)) != 0) {
        TOBtlInitStatusWin();
    }

    for (i = 0; i < STATUS_WIN_ROWS; i++) {
        if (g_TOBtlStatusWinChrIds[i] != BTL_CHR_NONE) {
            int hp = MsGetRamChrHP(g_TOBtlStatusWinChrIds[i]);
            int mp = MsGetRamChrMP(g_TOBtlStatusWinChrIds[i]);
            int maxHp = MsGetRamChrHPmax(g_TOBtlStatusWinChrIds[i]);
            MsGetRamChrMPmax(g_TOBtlStatusWinChrIds[i]);

            if (hp != g_TOBtlStatusWinEnt[i].hp) {
                int diff = hp - g_TOBtlStatusWinEnt[i].hp;
                g_TOBtlStatusWinEnt[i].hp_frames = STATUS_WIN_STEPS;
                g_TOBtlStatusWinEnt[i].hp_step = diff / STATUS_WIN_STEPS;
                g_TOBtlStatusWinEnt[i].hp = hp;
            }
            if (g_TOBtlStatusWinEnt[i].hp_frames > 0) {
                g_TOBtlStatusWinEnt[i].hp_disp += g_TOBtlStatusWinEnt[i].hp_step;
                g_TOBtlStatusWinEnt[i].hp_frames--;
            } else {
                g_TOBtlStatusWinEnt[i].hp_disp = hp;
                g_TOBtlStatusWinEnt[i].hp_step = 0;
                g_TOBtlStatusWinEnt[i].hp_frames = 0;
            }
            g_TOBtlStatusWinEnt[i].hp_color = TOBtlGetChrParamFontColor(g_TOBtlStatusWinEnt[i].hp_disp, maxHp);

            if (mp != g_TOBtlStatusWinEnt[i].mp) {
                int diff = mp - g_TOBtlStatusWinEnt[i].mp;
                g_TOBtlStatusWinEnt[i].mp_frames = STATUS_WIN_STEPS;
                g_TOBtlStatusWinEnt[i].mp_step = diff / STATUS_WIN_STEPS;
                g_TOBtlStatusWinEnt[i].mp = mp;
            }
            if (g_TOBtlStatusWinEnt[i].mp_frames > 0) {
                g_TOBtlStatusWinEnt[i].mp_disp += g_TOBtlStatusWinEnt[i].mp_step;
                g_TOBtlStatusWinEnt[i].mp_frames--;
            } else {
                g_TOBtlStatusWinEnt[i].mp_disp = mp;
                g_TOBtlStatusWinEnt[i].mp_step = 0;
                g_TOBtlStatusWinEnt[i].mp_frames = 0;
            }
            g_TOBtlStatusWinEnt[i].mp_color = 0;

            if (MsGetChrLimitGaugeMax(g_TOBtlStatusWinChrIds[i]) > 0) {
                int gauge = MsGetChrLimitGauge(g_TOBtlStatusWinChrIds[i]);
                int gaugeMax = MsGetChrLimitGaugeMax(g_TOBtlStatusWinChrIds[i]);
                g_TOBtlStatusWinEnt[i].lim = (gauge * g_TOBtlGaugeFillW) / gaugeMax;
            } else {
                g_TOBtlStatusWinEnt[i].lim = 0;
            }
            if (g_TOBtlStatusWinEnt[i].lim_disp < g_TOBtlStatusWinEnt[i].lim) {
                g_TOBtlStatusWinEnt[i].lim_disp += 6;
            }
            if (g_TOBtlStatusWinEnt[i].lim_disp > g_TOBtlStatusWinEnt[i].lim) {
                g_TOBtlStatusWinEnt[i].lim_disp = g_TOBtlStatusWinEnt[i].lim;
            }
        }
    }
}

extern s32 g_TOBtlStatusWinColorA0;
extern s32 g_TOBtlStatusWinColorA1;
extern s32 g_TOBtlStatusWinColorB0;
extern s32 g_TOBtlStatusWinColorB1;

void ToMakeBtlEasyEdgeFontChrName(int x0, int y0, int x1, int y1, u32 c0, u32 c1);
void TOBtlDrawStatusLimitGauge(int fillW, int x, int y);

/* Mark behind a row: a bar with a light upper and a dark lower edge, both fade in over the first 50 pixels */
#define DRAW_ROW_MARK(x, y, width, color) \
    { \
        TOMkpShapePair(MENU_SHAPE_STATUS_MARK, MENU_SHAPE_STATUS_MARK_BAR, x, y, width, color[0], color[1]); \
        ToMakeBtlEasyEdgeFontChrName(x, y, x + 0x32, y, 0x00808080, 0x80A0A0A0); \
        ToMakeBtlEasyEdgeFontChrName(x + 0x32, y, x + 0x32 + width, y, 0x80A0A0A0, 0x80A0A0A0); \
        ToMakeBtlEasyEdgeFontChrName(x, y + 0x13, x + 0x32, y + 0x13, 0x00808080, 0x80000000); \
        ToMakeBtlEasyEdgeFontChrName(x + 0x32, y + 0x13, x + 0x32 + width, y + 0x13, 0x80000000, 0x80000000); \
    }

/* Name of the character in row i, its right end at x. Uses w and h. */
#define DRAW_ROW_NAME(i, x, y) \
    { \
        if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) { \
            w = TOGetTextWidth(MsGetSaveChrName(g_TOBtlStatusWinChrIds[i]), 1); \
            TOMkpMesFont1612Grey(MsGetSaveChrName(g_TOBtlStatusWinChrIds[i]), x - w, y, g_TOBtlStatusWinEnt[i].hp_color, 1); \
        } else { \
            _TOGetMessageWH(0, MsGetRamChrName(g_TOBtlStatusWinChrIds[i]), &w, &h, 0, 0); \
            TOMkpBaseMesFont(MsGetRamChrName(g_TOBtlStatusWinChrIds[i]), x - w, y, g_TOBtlStatusWinEnt[i].hp_color); \
        } \
    }

void TOBtlDrawStatusWin(void)
{
    s16 pos[2];
    s32 activeColor[2];
    s32 targetColor[2];
    s16 namePos[2];
    s16 plateRect[4];
    u8 plateColor[4];
    s16 hpIconPos[2];
    s16 hpValuePos[2];
    s16 mpIconPos[2];
    s16 mpValuePos[2];
    s16 gaugeFrameRect[4];
    s16 gaugeFillRect[4];
    s16 w;
    s16 h;
    s16 width;
    int i;

    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    for (i = 0; i < STATUS_WIN_ROWS; i++) {
        if (g_TOBtlStatusWinChrIds[i] != BTL_CHR_NONE) {
            pos[0] = g_TOBtlStatusWinX;
            pos[1] = g_TOBtlStatusWinY + i * g_TOBtlStatusWinRowStep;
            width = g_TOBtlStatusWinWidth;
            activeColor[0] = g_TOBtlStatusWinColorA0;
            activeColor[1] = g_TOBtlStatusWinColorA1;
            targetColor[0] = g_TOBtlStatusWinColorB0;
            targetColor[1] = g_TOBtlStatusWinColorB1;
            namePos[0] = pos[0] + g_TOBtlStatusWinPartOfsX;
            namePos[1] = pos[1] + g_TOBtlStatusWinPartOfsY;
            plateRect[0] = pos[0] + g_TOBtlStatusWinParamOfsX;
            plateRect[1] = pos[1] + g_TOBtlStatusWinParamOfsY;
            plateRect[2] = g_TOBtlParamPlateW;
            plateRect[3] = g_TOBtlStatusWinParamOfsY;
            plateColor[0] = g_TOBtlParamPlateColorR;
            plateColor[1] = g_TOBtlParamPlateColorG;
            plateColor[2] = g_TOBtlParamPlateColorB;
            plateColor[3] = g_TOBtlParamPlateColorA;
            hpIconPos[0] = g_TOBtlParamPlateHpIconOfsX + plateRect[0];
            hpIconPos[1] = g_TOBtlParamPlateHpIconOfsY + plateRect[1];
            hpValuePos[0] = g_TOBtlParamPlateHpValueOfsX + plateRect[0];
            hpValuePos[1] = g_TOBtlParamPlateHpValueOfsY + plateRect[1];
            mpIconPos[0] = g_TOBtlParamPlateMpIconOfsX + plateRect[0];
            mpIconPos[1] = g_TOBtlParamPlateMpIconOfsY + plateRect[1];
            mpValuePos[0] = g_TOBtlParamPlateMpValueOfsX + plateRect[0];
            mpValuePos[1] = g_TOBtlParamPlateMpValueOfsY + plateRect[1];
            gaugeFrameRect[0] = g_TOBtlGaugeFrameX + plateRect[0];
            gaugeFrameRect[1] = g_TOBtlGaugeFrameY + plateRect[1];
            gaugeFrameRect[2] = g_TOBtlGaugeFrameW;
            gaugeFrameRect[3] = g_TOBtlGaugeFrameH;
            gaugeFillRect[0] = g_TOBtlGaugeFillOfsX + gaugeFrameRect[0];
            gaugeFillRect[1] = g_TOBtlGaugeFillOfsY + gaugeFrameRect[1];
            gaugeFillRect[2] = g_TOBtlGaugeFillW;
            gaugeFillRect[3] = g_TOBtlGaugeFillH;

            switch (g_TOBtlStatusWinMode) {
            case STATUS_WIN_NORMAL:
                if (g_TOBtlActiveChrIdx == g_TOBtlStatusWinChrIds[i]) {
                    DRAW_ROW_MARK(pos[0], pos[1], width, activeColor);
                }
                DRAW_ROW_NAME(i, namePos[0], namePos[1]);
                TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_HP), hpIconPos[0], hpIconPos[1]);
                TOMkpValueFontMClutRight(g_TOBtlStatusWinEnt[i].hp_disp, hpValuePos[0], hpValuePos[1], g_TOBtlStatusWinEnt[i].hp_color);
                TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_MP), mpIconPos[0], mpIconPos[1]);
                TOMkpValueFontMClutRight(g_TOBtlStatusWinEnt[i].mp_disp, mpValuePos[0], mpValuePos[1], g_TOBtlStatusWinEnt[i].mp_color);
                TOBtlDrawStatusLimitGauge(g_TOBtlStatusWinEnt[i].lim_disp, gaugeFrameRect[0], gaugeFrameRect[1]);
                break;
            case STATUS_WIN_HP:
                if ((toTarget.selectedMask >> g_TOBtlStatusWinChrIds[i]) & 1) {
                    DRAW_ROW_MARK(pos[0], pos[1], width, targetColor);
                }
                DRAW_ROW_NAME(i, namePos[0], namePos[1]);
                TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_HP), hpIconPos[0], hpIconPos[1]);
                TOMkpValueFontMClutRight(g_TOBtlStatusWinEnt[i].hp_disp, hpValuePos[0], hpValuePos[1], g_TOBtlStatusWinEnt[i].hp_color);
                TOMkpEasyStrFontM(g_TOBtlValueSlashStr, hpValuePos[0] + 8, hpValuePos[1]);
                /* Bug of the original: the colour is missing, the function takes what is left in the register. */
                EE_PROTO(void (*)(int, int, int), TOMkpValueFontMClutRight)(MsGetRamChrHPmax(g_TOBtlStatusWinChrIds[i]),
                    mpValuePos[0], mpValuePos[1] HOST_ONLY(, g_TOBtlStatusWinEnt[i].hp_color));
                break;
            case STATUS_WIN_MP:
                if ((toTarget.selectedMask >> g_TOBtlStatusWinChrIds[i]) & 1) {
                    DRAW_ROW_MARK(pos[0], pos[1], width, targetColor);
                }
                DRAW_ROW_NAME(i, namePos[0], namePos[1]);
                TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_MP), hpIconPos[0], hpIconPos[1]);
                TOMkpValueFontMClutRight(g_TOBtlStatusWinEnt[i].mp_disp, hpValuePos[0], hpValuePos[1],
                    ffxFeatures.fixMiscBugs ? g_TOBtlStatusWinEnt[i].mp_color : g_TOBtlStatusWinEnt[i].hp_color);
                TOMkpEasyStrFontM(g_TOBtlValueSlashStr, hpValuePos[0] + 8, hpValuePos[1]);
                /* Bug of the original: the colour is missing, the function takes what is left in the register. */
                EE_PROTO(void (*)(int, int, int), TOMkpValueFontMClutRight)(MsGetRamChrMPmax(g_TOBtlStatusWinChrIds[i]),
                    mpValuePos[0], mpValuePos[1] HOST_ONLY(, ffxFeatures.fixMiscBugs ? g_TOBtlStatusWinEnt[i].mp_color : g_TOBtlStatusWinEnt[i].hp_color));
                break;
            case STATUS_WIN_STATUS:
                if ((toTarget.selectedMask >> g_TOBtlStatusWinChrIds[i]) & 1) {
                    DRAW_ROW_MARK(pos[0], pos[1], width, targetColor);
                }
                DRAW_ROW_NAME(i, namePos[0], namePos[1]);
                if (g_TOBtlStatusWinEnt[i].st_cnt != 0) {
                    if (g_TOBtlStatusWinEnt[i].timer-- <= 0) {
                        g_TOBtlStatusWinEnt[i].timer = STATUS_TEXT_FRAMES;
                        if (++g_TOBtlStatusWinEnt[i].st_index >= g_TOBtlStatusWinEnt[i].st_cnt) {
                            g_TOBtlStatusWinEnt[i].st_index = 0;
                        }
                    }
                    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
                        TOMkpStrFontMCode(MsMenuGetText(MENU_TEXT_MENU1, g_TOBtlStatusWinEnt[i].st_buf[g_TOBtlStatusWinEnt[i].st_index], 1), hpIconPos[0], hpValuePos[1]);
                    } else {
                        TOMkpBaseMesFontPlain(MsMenuGetText(MENU_TEXT_MENU1, g_TOBtlStatusWinEnt[i].st_buf[g_TOBtlStatusWinEnt[i].st_index], 1), hpIconPos[0], hpValuePos[1]);
                    }
                }
                break;
            }
        }
    }
}

void TOBtlSetStatusWinMode(s8 mode)
{
    g_TOBtlStatusWinMode = mode;
}
