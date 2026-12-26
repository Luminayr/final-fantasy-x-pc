/* tu_239 0x212ea8-0x214650: low; ~TOBtlInitCtbWindow (config/tu_map.tsv) */
/* Parts of the battle menu. The main one is the turn order window (CTB list): it takes the 16 next turns from
 * MsGetCTBlist, slides the entries when the order changes, scrolls with the pad and draws a bar and an icon each. The
 * others are the window for changing a party member, the opening of the main window when the left list has a usable
 * command, such as a ready Overdrive, and callbacks for the target choice, whose pad code is in to_21D048.c.
 * Nothing in the sources calls TOKickOpenLimitBreakSecond, TOWaitBtlWinStart, TOBtlWinRangeNoop and
 * TOBtlCloseComWinChange. */
#include "common.h"
#include "ffx/battle_menu_ext.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_popup.h"
#include "ffx/globals.h"
#include "ffx/op_pad.h"
#include "ffx/btl_menu_window.h"
#include "ffx/menu_screens.h"
#include "ffx/battle_codes.h"

/* The turn list: 16 rows, of which 8 are seen. An entry can also be on its way in or out. */
enum {
    CTB_ROWS = 16, CTB_ENTRIES = 32, CTB_VISIBLE_ROWS = 8,
    CTB_ROW_H = 22, CTB_WINDOW_W = 0x3A, CTB_WINDOW_H = 0xAE,
    CTB_MOVE_FRAMES = 4 /* of each of the three parts of a move */
};

/* Bits of MsCheckLeftWindow: what the left list has that can be used now */
enum { LEFT_WINDOW_COMMAND = 1, LEFT_WINDOW_OVERDRIVE = 2 };

extern s16 D_0032498C, g_TOBtlCtbScrollTarget, D_00324988, g_TOBtlCtbScrollPos;
extern s8 g_TOBtlCtbTopIndex;
extern s32 g_TOBtlCtbWindowVisibleMask;
extern CtbWindowEntry g_TOBtlCtbWindowEntries[CTB_ENTRIES];
extern CtbWindowEntry *g_TOBtlCtbWindowPtrs[CTB_ENTRIES];
void TODrawBtlCtbParts(int id, int ctb, int x, int y);

int func_00212EA8(void)
{
    return 0;
}

int TOOpenBtlWinTarget(BattleMenuWindow *window)
{
    TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlWinSeqBclose);
    return 1;
}

int TOWaitBtlWinTarget(BattleMenuWindow *window)
{
    _TOBtlGetTargetPad(window);
    return 0;
}

int TOCloseBtlWinTarget(BattleMenuWindow *window)
{
    return 1;
}

int func_00212F00(void)
{
    return 0;
}

int TODrawWaitBtlWinTarget(BattleMenuWindow *window)
{
    _TOBtlDrawTargetCursor();
    return 0;
}

int func_00212F28(void)
{
    return 0;
}

int TOOpenBtlLimitBreak(BattleMenuWindow *window)
{
    TOSeqInitScene(SEQ_BANK_BATTLE);
    if (MsCheckLeftWindow(window->owner) == LEFT_WINDOW_COMMAND) {
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBevent);
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBeventlay);
    }
    if (MsCheckLeftWindow(window->owner) == LEFT_WINDOW_OVERDRIVE) {
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBlimit);
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBlimitlay);
    }
    if (MsCheckLeftWindow(window->owner) == (LEFT_WINDOW_COMMAND | LEFT_WINDOW_OVERDRIVE)) {
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBtwo);
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBtwolay);
    }
    window->open = TOOpenBtlWinMain;
    return 1;
}

int TOKickOpenLimitBreakSecond(BattleMenuWindow *window)
{
    TOSeqInitScene(SEQ_BANK_BATTLE);
    if (MsCheckLeftWindow(window->owner) == LEFT_WINDOW_COMMAND) {
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBevent);
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBeventlay);
    }
    if (MsCheckLeftWindow(window->owner) == LEFT_WINDOW_OVERDRIVE) {
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBlimit);
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBlimitlay);
    }
    if (MsCheckLeftWindow(window->owner) == (LEFT_WINDOW_COMMAND | LEFT_WINDOW_OVERDRIVE)) {
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBtwo);
        TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlLimitBreakSeqBtwolay);
    }
    return 1;
}

int TOWaitBtlWinStart(BattleMenuWindow *window)
{
    window->state = 4;
    window->control = TOWaitBtlWinMain;
    window->control(window);
    return 0;
}

int TOBtlWinRangeNoop(BattleMenuWindow *window)
{
    s16 start;
    s16 end;

    start = window->top - window->cols;
    start = (start > window->count) ? window->count : (start >= 0) ? start : 0;
    end = start + window->rows * window->cols;
    end = (end > window->count) ? window->count : (end >= 0) ? end : 0;
    return 0;
}

void TOBtlInitCtbWindow(void)
{
    int count;
    int i;
    CtbWindowEntry *entry;
    CtbListEntry *list;
    g_TOBtlCtbTopIndex = 0;
    D_0032498C = 0;
    g_TOBtlCtbScrollTarget = 0;
    D_00324988 = 0;
    g_TOBtlCtbScrollPos = 0;
    g_TOBtlCtbWindowVisibleMask = 0;
    memset(g_TOBtlCtbWindowEntries, 0, sizeof(g_TOBtlCtbWindowEntries));
    memset(g_TOBtlCtbWindowPtrs, 0, sizeof(g_TOBtlCtbWindowPtrs));
    list = MsGetCTBlist(&count);
    entry = g_TOBtlCtbWindowEntries;
    for (i = 0; i < CTB_ROWS; i++) {
        entry->active = 1;
        entry->id = list->id;
        entry->displayedCtb = list->value;
        entry->targetCtb = list->value;
        entry->targetRow = i;
        entry->previousRow = i;
        entry->flags = 0;
        entry->x = 0;
        entry->y = i * CTB_ROW_H;
        entry->step = 0;
        list++;
        entry++;
    }
    for (i = CTB_ROWS - 1; i >= 0; i--) {
        g_TOBtlCtbWindowPtrs[i] = &g_TOBtlCtbWindowEntries[i];
    }
}

/* The shown numbers run to their new values, 3 a frame. */
static inline void ctbCountToTarget(void)
{
    int i;

    for (i = 0; i < CTB_ENTRIES; i++) {
        if (g_TOBtlCtbWindowPtrs[i] != 0 && g_TOBtlCtbWindowPtrs[i]->targetCtb != g_TOBtlCtbWindowPtrs[i]->displayedCtb) {
            if (g_TOBtlCtbWindowPtrs[i]->targetCtb < g_TOBtlCtbWindowPtrs[i]->displayedCtb) {
                g_TOBtlCtbWindowPtrs[i]->displayedCtb -= 3;
                if (g_TOBtlCtbWindowPtrs[i]->targetCtb >= g_TOBtlCtbWindowPtrs[i]->displayedCtb) {
                    g_TOBtlCtbWindowPtrs[i]->displayedCtb = g_TOBtlCtbWindowPtrs[i]->targetCtb;
                }
            }
            if (g_TOBtlCtbWindowPtrs[i]->targetCtb > g_TOBtlCtbWindowPtrs[i]->displayedCtb) {
                g_TOBtlCtbWindowPtrs[i]->displayedCtb += 3;
                if (g_TOBtlCtbWindowPtrs[i]->targetCtb <= g_TOBtlCtbWindowPtrs[i]->displayedCtb) {
                    g_TOBtlCtbWindowPtrs[i]->displayedCtb = g_TOBtlCtbWindowPtrs[i]->targetCtb;
                }
            }
        }
    }
}

/* The list scrolls half a row a frame. */
static inline void ctbScrollToTarget(void)
{
    if (g_TOBtlCtbScrollTarget < g_TOBtlCtbScrollPos) {
        g_TOBtlCtbScrollPos -= CTB_ROW_H / 2;
        if (g_TOBtlCtbScrollTarget >= g_TOBtlCtbScrollPos) {
            g_TOBtlCtbScrollPos = g_TOBtlCtbScrollTarget;
        }
    }
    if (g_TOBtlCtbScrollTarget > g_TOBtlCtbScrollPos) {
        g_TOBtlCtbScrollPos += CTB_ROW_H / 2;
        if (g_TOBtlCtbScrollTarget <= g_TOBtlCtbScrollPos) {
            g_TOBtlCtbScrollPos = g_TOBtlCtbScrollTarget;
        }
    }
}

void TOBtlCtrlCtbWindow(int command, int mask)
{
    CtbWindowEntry *newPtrs[CTB_ENTRIES];
    int count;
    int i, j, k;
    int changed = 0;
    CtbListEntry *list;

    g_TOBtlCtbWindowVisibleMask = mask;
    list = MsGetCTBlist(&count);
    for (i = 0; i < CTB_ROWS; i++) {
        if (g_TOBtlCtbWindowPtrs[i]->id != list[i].id) {
            changed = 1;
            break;
        }
    }
    if (changed == 1) {
        /* the running moves end at once, then every row gets its new place */
        for (i = 0; i < CTB_ROWS; i++) {
            g_TOBtlCtbWindowPtrs[i]->active = 1;
            g_TOBtlCtbWindowPtrs[i]->y = i * CTB_ROW_H;
            g_TOBtlCtbWindowPtrs[i]->displayedCtb = g_TOBtlCtbWindowPtrs[i]->targetCtb;
            g_TOBtlCtbWindowPtrs[i]->x = 0;
            g_TOBtlCtbWindowPtrs[i]->frame = 0;
            g_TOBtlCtbWindowPtrs[i]->step = 0;
        }
        for (i = CTB_ROWS; i < CTB_ENTRIES; i++) {
            if (g_TOBtlCtbWindowPtrs[i] != 0) {
                g_TOBtlCtbWindowPtrs[i]->active = 0;
                g_TOBtlCtbWindowPtrs[i]->displayedCtb = g_TOBtlCtbWindowPtrs[i]->targetCtb;
                g_TOBtlCtbWindowPtrs[i]->x = 0;
                g_TOBtlCtbWindowPtrs[i]->y = 0;
                g_TOBtlCtbWindowPtrs[i]->frame = 0;
                g_TOBtlCtbWindowPtrs[i]->step = 0;
                g_TOBtlCtbWindowPtrs[i] = 0;
            }
        }
        memset(newPtrs, 0, sizeof(newPtrs));
        for (i = 0; i < CTB_ROWS; i++) {
            for (j = 0; j < CTB_ROWS; j++) {
                if (newPtrs[j] == 0 && g_TOBtlCtbWindowPtrs[i]->id == list[j].id) {
                    newPtrs[j] = g_TOBtlCtbWindowPtrs[i];
                    g_TOBtlCtbWindowPtrs[i]->previousRow = g_TOBtlCtbWindowPtrs[i]->targetRow;
                    newPtrs[j]->targetRow = j;
                    g_TOBtlCtbWindowPtrs[i] = 0;
                    newPtrs[j]->targetCtb = list[j].value;
                    if (i == j) {
                        newPtrs[j]->step = 0;
                    } else if ((mask >> newPtrs[j]->id) & 1) {
                        newPtrs[j]->step = TOBtlCtbAnimIn;
                    } else {
                        newPtrs[j]->step = TOBtlCtbTick4;
                    }
                    break;
                }
            }
        }
        /* rows that are no longer in the list leave downwards */
        k = CTB_ROWS;
        for (i = 0; i < CTB_ROWS; i++) {
            if (g_TOBtlCtbWindowPtrs[i] != 0) {
                newPtrs[k] = g_TOBtlCtbWindowPtrs[i];
                g_TOBtlCtbWindowPtrs[i]->previousRow = g_TOBtlCtbWindowPtrs[i]->targetRow;
                newPtrs[k]->targetRow = k;
                g_TOBtlCtbWindowPtrs[i] = 0;
                newPtrs[k]->targetCtb = list[i].value;
                if ((mask >> newPtrs[k]->id) & 1) {
                    newPtrs[k]->step = TOBtlCtbAnimIn;
                } else {
                    newPtrs[k]->step = TOBtlCtbTick4;
                }
                k++;
            }
        }
        /* new ones enter from below in a free entry */
        k = CTB_ROWS;
        for (i = 0; i < CTB_ROWS; i++) {
            if (newPtrs[i] == 0) {
                for (j = 0; j < CTB_ENTRIES; j++) {
                    if (g_TOBtlCtbWindowEntries[j].active == 0) {
                        break;
                    }
                }
                g_TOBtlCtbWindowEntries[j].targetRow = i;
                g_TOBtlCtbWindowEntries[j].active = 1;
                g_TOBtlCtbWindowEntries[j].previousRow = k;
                g_TOBtlCtbWindowEntries[j].id = list[i].id;
                g_TOBtlCtbWindowEntries[j].displayedCtb = list[i].value;
                g_TOBtlCtbWindowEntries[j].targetCtb = list[i].value;
                g_TOBtlCtbWindowEntries[j].y = k * CTB_ROW_H;
                g_TOBtlCtbWindowEntries[j].x = 0;
                if ((mask >> g_TOBtlCtbWindowEntries[j].id) & 1) {
                    g_TOBtlCtbWindowEntries[j].step = TOBtlCtbAnimIn;
                } else {
                    g_TOBtlCtbWindowEntries[j].step = TOBtlCtbTick4;
                }
                newPtrs[i] = &g_TOBtlCtbWindowEntries[j];
                k++;
            }
        }
        __builtin_memcpy(g_TOBtlCtbWindowPtrs, newPtrs, sizeof(newPtrs));
    }
    for (i = 0; i < CTB_ENTRIES; i++) {
        if (g_TOBtlCtbWindowPtrs[i] != 0 && g_TOBtlCtbWindowPtrs[i]->step != 0) {
            g_TOBtlCtbWindowPtrs[i]->step(g_TOBtlCtbWindowPtrs[i]);
        }
    }
    ctbCountToTarget();
    if (toPad.hold & OP_PAD_R1) {
        if (g_TOBtlCtbScrollTarget == g_TOBtlCtbScrollPos && g_TOBtlCtbTopIndex > 0) {
            g_TOBtlCtbTopIndex--;
            g_TOBtlCtbScrollTarget += CTB_ROW_H;
        }
    } else if (toPad.hold & OP_PAD_R2) {
        if (g_TOBtlCtbScrollTarget == g_TOBtlCtbScrollPos && g_TOBtlCtbTopIndex < CTB_ROWS - CTB_VISIBLE_ROWS) {
            g_TOBtlCtbTopIndex++;
            g_TOBtlCtbScrollTarget -= CTB_ROW_H;
        }
    }
    ctbScrollToTarget();
}

extern u32 g_TOCursorColorMode4;
extern u32 g_TOCursorColorMode5;

void TOBtlDrawCtbWindow(int x, int y)
{
    int i;
    s16 rowX;
    s16 rowY;

    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOMkpBtlWindowFrame(x, y, CTB_WINDOW_W, CTB_WINDOW_H);
    if (g_TOBtlCtbTopIndex > 0) {
        TOMkpShapeXY(MENU_SHAPE_CTB_MORE_ABOVE, x + CTB_WINDOW_W, y);
    }
    if (g_TOBtlCtbTopIndex < CTB_ROWS - CTB_VISIBLE_ROWS) {
        TOMkpShapeXY(MENU_SHAPE_CTB_MORE_BELOW, x + CTB_WINDOW_W, y + CTB_WINDOW_H);
    }
    TOMkpScrollBar(x + 2, y, 4, CTB_WINDOW_H, CTB_ROWS, CTB_VISIBLE_ROWS, g_TOBtlCtbTopIndex);
    TOMakePktScissor(x, y, x + CTB_WINDOW_W, y + CTB_WINDOW_H);
    for (i = 0; i < CTB_ENTRIES; i++) {
        CtbWindowEntry *entry = g_TOBtlCtbWindowPtrs[i];
        if (entry != 0) {
            rowX = x + entry->x + 8;
            rowY = y + entry->y + g_TOBtlCtbScrollPos;
            if (entry->step != TOBtlCtbSlideIn) {
                if (i == 0) {
                    TOMkpShapeXY(MENU_SHAPE_CTB_FIRST_ARROW, rowX, rowY);
                }
                TODrawBtlCtbParts(g_TOBtlCtbWindowPtrs[i]->id, g_TOBtlCtbWindowPtrs[i]->displayedCtb, rowX, rowY);
            }
        }
    }
    if (g_TOBtlMenuWindowStack[(s8)g_BtlActionDepth].isTarget == 1) {
        TODrawScissorXYWH(x - 0x1E, y, 0x58, CTB_WINDOW_H);
        rowX = x;
        for (i = 0; i < CTB_ROWS; i++) {
            rowY = y + g_TOBtlCtbWindowPtrs[i]->y + g_TOBtlCtbScrollPos;
            if ((g_TOBtlCtbWindowVisibleMask >> g_TOBtlCtbWindowPtrs[i]->id) & 1) {
                /* rowX is x already, so x counts twice and this shape lies to the right of the screen. Nobody sees it: its picture is
                 * empty too. */
                TOMkpShapeXY(MENU_SHAPE_CTB_TARGET, x + rowX + 8, y);
                if (g_TOBtlCtbWindowPtrs[i]->id >= BTL_MON_TOP) {
                    TOMkpShapeXYC2(MENU_SHAPE_CTB_CURSOR, rowX, rowY, g_TOCursorColorMode5, g_TOCursorColorMode5);
                } else {
                    TOMkpShapeXYC2(MENU_SHAPE_CTB_CURSOR, rowX, rowY, g_TOCursorColorMode4, g_TOCursorColorMode4);
                }
                TOMkpShapeXY(MENU_SHAPE_CTB_CURSOR_TOP, rowX, rowY);
            }
        }
    }
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
}

/* One row: the remaining time as a bar and the icon of the fighter. The bar grows for 20 counts, then the next of three
 * colors covers it from the left; from 60 counts on it is full in the third. */
void TODrawBtlCtbParts(int id, int ctb, int x, int y)
{
    if (ctb >= 60) {
        TOMakePktBoxXY2RGBA(x, y, x + 0x28, y + 0x14, 0x59, 0xF, 0x7C, 0x80);
    }
    if (ctb >= 40 && ctb < 60) {
        int x0 = x - 0x28;
        int y1 = y + 0x14;
        int splitX;

        splitX = x0 + ctb;
        TOMakePktBoxXY2RGBA(x, y, splitX, y1, 0x59, 0xF, 0x7C, 0x80);
        TOMakePktBoxXY2RGBA(splitX, y, x + 0x28, y1, 0x95, 0x39, 0xC1, 0x80);
    }
    if (ctb >= 20 && ctb < 40) {
        int x0 = x - 0x14;
        int y1 = y + 0x14;
        int splitX;

        splitX = x0 + ctb;
        TOMakePktBoxXY2RGBA(x, y, splitX, y1, 0x95, 0x39, 0xC1, 0x80);
        TOMakePktBoxXY2RGBA(splitX, y, x + 0x28, y1, 0xB5, 0x75, 0xD6, 0x80);
    }
    if (ctb < 20) {
        TOMakePktBoxXY2RGBA(x, y, x + ctb, y + 0x14, 0xB5, 0x75, 0xD6, 0x80);
    }
    if (ctb >= 20) {
        ctb = 20;
    }
    if (id < SUMMON_ID_FIRST) {
        if (id == 6 && AtelGetScenarioFlag() < 0x434) {
            TOMkpShapeXY(MENU_SHAPE_FACE_6_EARLY, x + ctb, y);
        } else {
            TOMkpShapeXY(MENU_SHAPE_FACE_0 + id, x + ctb, y);
        }
    }
    if (id >= SUMMON_ID_FIRST && id < SUMMON_ID_END) {
        TOMkpShapeXY(MENU_SHAPE_FACE_SUMMON, x + ctb, y);
    }
    if (id >= BTL_MON_TOP) {
        int iconType = MsGetRamChrIconType(id);

        if (iconType == ENEMY_ICON_LETTER) {
            TOMkpShapeXY(MsGetRamChrIconNumber(id) + MENU_SHAPE_FACE_LETTER_0, x + ctb, y);
            return;
        }
        if (iconType == ENEMY_ICON_BOSS) {
            TOMkpShapeXY(MENU_SHAPE_FACE_BOSS, x + ctb, y);
            return;
        }
        if (iconType == ENEMY_ICON_BOSS_NUMBER) {
            TOMkpShapeXY(MsGetRamChrIconNumber(id) + MENU_SHAPE_FACE_BOSS_0, x + ctb, y);
            return;
        }
        if (iconType == ENEMY_ICON_CID) {
            TOMkpShapeXY(MENU_SHAPE_FACE_CID, x + ctb, y);
            return;
        }
        TOMkpShapeXY(MENU_SHAPE_FACE_ENEMY_SUMMON, x + ctb, y);
    }
}

int TOBtlCtbAnimIn(CtbWindowEntry *entry)
{
    CtbSlideSteps steps = g_TOBtlCtbAnimInSteps;

    entry->x += steps.dx[entry->frame];
    entry->frame++;
    if (entry->frame >= CTB_MOVE_FRAMES) {
        entry->frame = 0;
        entry->step = TOBtlCtbSlideIn;
    }
    return 0;
}

int TOBtlCtbSlideIn(CtbWindowEntry *entry)
{
    int distance = (entry->targetRow - entry->previousRow) * CTB_ROW_H;

    entry->frame++;
    entry->y += distance / CTB_MOVE_FRAMES;
    if (entry->frame >= CTB_MOVE_FRAMES) {
        entry->frame = 0;
        entry->step = TOBtlCtbAnimOut;
        entry->y = entry->targetRow * CTB_ROW_H;
    }
    return 0;
}

s32 TOBtlCtbAnimOut(CtbWindowEntry *entry)
{
    CtbSlideSteps steps = g_TOBtlCtbAnimOutStepsX;

    entry->x += steps.dx[entry->frame];
    entry->frame++;
    if (entry->frame >= CTB_MOVE_FRAMES) {
        entry->frame = 0;
        entry->step = 0;
        if (entry->targetRow >= CTB_ROWS) {
            entry->active = 0;
        }
    }
    return 0;
}

int TOBtlCtbTick4(CtbWindowEntry *entry)
{
    entry->frame++;
    if (entry->frame >= CTB_MOVE_FRAMES) {
        entry->frame = 0;
        entry->step = TOBtlCtbSlideOut;
    }
    return 0;
}

int TOBtlCtbSlideOut(CtbWindowEntry *entry)
{
    int distance = (entry->targetRow - entry->previousRow) * CTB_ROW_H;

    entry->frame++;
    entry->y += distance / CTB_MOVE_FRAMES;
    if (entry->frame >= CTB_MOVE_FRAMES) {
        entry->frame = 0;
        entry->step = TOBtlCtbAnimWait;
        entry->y = entry->targetRow * CTB_ROW_H;
    }
    return 0;
}

int TOBtlCtbAnimWait(CtbWindowEntry *entry)
{
    entry->frame++;
    if (entry->frame >= CTB_MOVE_FRAMES) {
        entry->frame = 0;
        entry->step = 0;
        if (entry->targetRow >= CTB_ROWS) {
            entry->active = 0;
        }
    }
    return 0;
}

void func_002140E0(void) {
}

void func_002140E8(void) {
}

void func_002140F0(void) {
}

void TOBtlDrawChangePrim(int id, int x, int y)
{
    TOMkpBtlWindowFrame(x, y, g_TOBtlSummonPrimW, g_TOBtlSummonPrimH);
    if (id >= SUMMON_ID_FIRST) {
        TOMkpShapeXY(MENU_SHAPE_FACE_SUMMON, x + g_TOBtlChangePrimShapeOfsX, y + g_TOBtlChangePrimShapeOfsY);
    } else if (id == 6 && AtelGetScenarioFlag() < 0x434) {
        TOMkpShapeXY(MENU_SHAPE_FACE_6_EARLY, x + g_TOBtlChangePrimShapeOfsX, y + g_TOBtlChangePrimShapeOfsY);
    } else {
        TOMkpShapeXY(MENU_SHAPE_FACE_0 + id, x + g_TOBtlChangePrimShapeOfsX, y + g_TOBtlChangePrimShapeOfsY);
    }
    TOMkpEasyMesFontLCenter(TOBtlGetChrName(id), x + g_TOBtlChangePrimNameOfsX, y + g_TOBtlSummonPrimNameOfsY);
    TOBtlDrawParamPlate(id, x + g_TOBtlSummonPrimPlateOfsX, y + g_TOBtlSummonPrimPlateOfsY);
}

int TOInitBtlWinChange(BattleMenuWindow *window)
{
    memset(&g_TOBtlChangeWinSel, 0, 0x18);
    g_TOBtlChangeWinSel.h0 = 3;
    g_TOBtlChangeWinSel.owner = window->owner;
    window->cursor = 0;
    window->items = (s16 *)TOGetSaveWindow(window->owner, BTL_WINDOW_CHANGE, &g_TOBtlChangeWinSel.count);
    TOSeqInitScene(SEQ_BANK_BATTLE);
    TOSeqStartScene(SEQ_BANK_BATTLE, g_TOBtlWinSeqBclose);
    return 0;
}

int TOBtlCloseComWinChange(BattleMenuWindow *window)
{
    TOSeqInitScene(SEQ_BANK_BATTLE);
    window->render = TODrawCloseBtlWinChangeNop;
    window->control = TOCloseBtlWinChange;
    return 0;
}

int TOOpenBtlWinChange(BattleMenuWindow *window)
{
    return 1;
}

int TOWaitBtlWinChange(BattleMenuWindow *window)
{
    _TOBtlGetChangePad(window);
    return 1;
}

int TOCloseBtlWinChange(BattleMenuWindow *window)
{
    return 1;
}

int func_00214318(void)
{
    return 0;
}

int TODrawWaitBtlWinChange(BattleMenuWindow *window)
{
    int i = 0;

    TOMakePktBoxXYWHRGBA(0, g_TOBtlChangeListY + window->cursor * g_TOBtlSummonListRowPitch, g_TOBtlSummonListX + g_TOBtlSummonPrimW + 16, g_TOBtlSummonPrimH, 0x80, 0x80, 0x80, 0x80);
    TOMkpShapeXY(MENU_SHAPE_CHANGE_TITLE, g_TOBtlSummonListX + 36, g_TOBtlChangeListY);
    for (; i < g_TOBtlChangeWinSel.count; i++) {
        TOBtlDrawChangePrim(window->items[i], g_TOBtlSummonListX, g_TOBtlChangeListY + i * g_TOBtlSummonListRowPitch);
    }
    return 0;
}

int TODrawCloseBtlWinChangeNop(BattleMenuWindow *window)
{
    return 0;
}

void TOBtlSetChangeHelpMes(unsigned int id);

void _TOBtlGetChangePad(BattleMenuWindow *window)
{
    int previousCursor = window->cursor;

    if (!((toPad.hold & (OP_PAD_L1 | OP_PAD_DOWN)) && (toPad.hold & (OP_PAD_L2 | OP_PAD_UP)))) {
        if ((toPad.hold & (OP_PAD_L1 | OP_PAD_DOWN)) != (OP_PAD_L1 | OP_PAD_DOWN) && (toPad.repeat & (OP_PAD_L1 | OP_PAD_DOWN))) {
            window->cursor++;
        }
        if (!((toPad.hold & OP_PAD_UP) && (toPad.hold & OP_PAD_L2))) {
            if ((toPad.repeat & OP_PAD_UP) || (toPad.repeat & OP_PAD_L2)) {
                window->cursor--;
            }
        }
    }
    if (window->cursor >= g_TOBtlChangeWinSel.count) {
        window->cursor = 0;
    }
    if (window->cursor < 0) {
        window->cursor = g_TOBtlChangeWinSel.count - 1;
    }
    window->selectedItems[window->selectionIndex] = window->items[window->cursor];
    window->selectedRows[window->selectionIndex] = window->cursor;
    TOBtlSetChangeHelpMes(window->items[window->cursor]);
    if (window->cursor != previousCursor) {
        SndPlayClick(BTL_SE_CURSOR);
        return;
    }
    if (toPad.trigger & OP_PAD_CROSS) {
        if (g_BtlActionDepth > 0) {
            u32 state;
            TOBtlSetPrevAction();
            state = (u8)window->state + 1;
            window->state = state;
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
    } else if (toPad.trigger & OP_PAD_CIRCLE) {
        if (TOCheckBtlCommandUse(window->owner, (u16)window->selectedItems[0]) >= 0) {
            window->state++;
            TOBtlSetNextAction(window->owner, (u16)window->selectedItems[0]);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
    }
}
