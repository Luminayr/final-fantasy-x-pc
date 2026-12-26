/* tu_256 0x22fb30-0x2315e8: high; ~Tk (config/tu_map.tsv) */
/* Overdrive screen of the main menu. One list shows the overdrives of the current character, the other sets the
 * overdrive mode among the modes already learned; L1 and R1 change the character, and the cursor of each list is kept
 * per character. The file also has the general control for two-column lists, which the sell list of the item shop
 * uses too, and the function that shows the help text of the selected row. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/atel_expansion.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_texts.h"
#include "ffx/battle_codes.h"
#include "ffx/menu_popup.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/particle_entry.h"
#include "ffx/op_pad.h"
#include "ffx/menu_draw.h"

extern s32 g_TkMenuLimitScrolls[16]; /* of the window of the modes, for a player */
extern s32 g_TkMenuLimitCursors[16];
extern s32 g_TkMenuLimitListScrolls[16]; /* of the window of the overdrives */
extern s32 g_TkMenuLimitListCursors[16];
extern char g_TkMenuLimitSndOverdriveMsg[];
extern char g_TkMenuLimitSrcDstFmt[];

void MenuLimit_LoadLayout(void)
{
    TkMn2SeqGetPos(g_TkMenuLimitSeqPos4nameplt, g_TkMenuLimitIconPos);
    TkMn2SeqGetRect(g_TkMenuLimitSeqRect2lgplt, g_TkMenuLimitPageRect);
    TkMn2GetCommonPlate(&g_TkMenuLimitWindowPlate, g_TkMenuLimitSeqRectLwplt, g_TkMenuLimitSeqColLwplt0, g_TkMenuLimitSeqColLwplt1, 0, 0);
    TkMn2SeqGetPos(g_TkMenuLimitSeqPos2llplt, g_TkMenuSelListRowPos);
    TkMn2SeqGetPos(g_TkMenuLimitSeqPos2lrplt, g_TkMenuSelListRightColPos);
    TkMn2SeqGetRect(g_TkMenuLimitSeqRectLscroll, g_TkMenuSelListScrollBarRect);
    TkMn2SeqGetRect(g_TkMenuLimitSeqRectLmojiplt, g_TkMenuLimitFrameRect);
}

void TkMn2DrawSelItemsHelp(Task *window)
{
    MenuListRow *row;
    u8 *help = 0;

    if (window->selection < window->itemCount) {
        row = SYS_TBL;
        row += window->selection;
        switch (row->state) {
        case TK_ROW_ITEM:
            if (row->id != 0) {
                help = TkMn2GetItemHelp(row->id);
            }
            break;
        case TK_ROW_KAIZOU:
        case TK_ROW_KAIZOU_PRESENT:
        case TK_ROW_KAIZOU_13:
        case TK_ROW_KAIZOU_TOO_FEW:
        case TK_ROW_KAIZOU_WEAKER:
        case TK_ROW_KAIZOU_NO_SLOT:
            if (row->id != 0) {
                help = TkMn2GetAbilityHelp(row->id);
            }
            break;
        case TK_ROW_NORMAL:
        case TK_ROW_GROW:
        case TK_ROW_GROW_LEARNED:
        case TK_ROW_GROW_LOCKED:
        case TK_ROW_GROW_TOO_FEW:
            if (row->id != 0) {
                help = TkMn2GetCommandHelp(row->id);
            }
            break;
        case TK_ROW_SUMMON:
            if (row->id != SUMMON_ID_CINDY) {
                help = MsGetMenuChrInfo(row->id, 0);
            } else {
                help = TkMn2GetCommandHelp(BTL_COMMAND_MAGUS_SISTERS);
            }
            break;
        case TK_ROW_OVERDRIVE_MODE:
            help = TkMenuMenu1Help(row->id + BTL_TEXT_LIMIT_MODE);
            break;
        }
    }
    TkMenuSetHelpMessage(help);
}

/* Steps of a two-column list (TkMn2CtrlSelItemsWindow): the two lists of this screen and the sell list of the item shop */
enum {
    SEL_ITEMS_OPEN = 0,
    SEL_ITEMS_START = 1,
    SEL_ITEMS_HOLD = 2, /* until a button is pressed */
    SEL_ITEMS_CHOOSE = 3,
    SEL_ITEMS_UP = 4, /* the list moves by one row */
    SEL_ITEMS_UP_MOVE = 5,
    SEL_ITEMS_PAGE_UP = 6,
    SEL_ITEMS_PAGE_UP_MOVE = 7,
    SEL_ITEMS_DOWN = 8,
    SEL_ITEMS_DOWN_MOVE = 9,
    SEL_ITEMS_PAGE_DOWN = 10,
    SEL_ITEMS_PAGE_DOWN_MOVE = 11,
    SEL_ITEMS_PICK = 12,
    SEL_ITEMS_PICKED = 13,
    SEL_ITEMS_CANCEL = 14,
    SEL_ITEMS_CANCELLED = 15
};

void TkMn2CtrlSelItemsWindow(Task *window)
{
    Task *t = window;
    s32 *statep = &t->state;
    u16 pad = TOMenuGetControlPad();
    u16 rep = TOMenuGetControlPadRep();
    u16 trg = TOMenuGetControlPadTrg();
    int state = t->state;

loop:
    switch (state) {
    case SEL_ITEMS_OPEN:
    case SEL_ITEMS_START:
        TkMn2DrawSelItemsHelp(window);
        *statep = SEL_ITEMS_HOLD;
        break;
    case SEL_ITEMS_HOLD:
        TkMenuSetPlayerSwitchEnabled(1);
        if ((trg & rep) == 0) {
            break;
        }
        *statep = SEL_ITEMS_CHOOSE;
    case SEL_ITEMS_CHOOSE: {
        int row = t->selection >> 1;
        int maxrow = (t->itemCount + 1) >> 1;

        if (trg & OP_PAD_CIRCLE) {
            if (t->check != 0) {
                int r = t->check(t, t->selection, t->selectionStep);
                if (r < 0) {
                    break;
                }
                if (r == 0) {
                    SndSepPlaySimple(MENU_SE_ERROR);
                    break;
                }
            }
            if (t->playSound != 0) {
                SndSepPlaySimple(MENU_SE_CURSOR);
            }
            *statep = SEL_ITEMS_PICK;
            break;
        }
        if (trg & OP_PAD_CROSS) {
            /* EE_PROTO in this file: the original probably had no prototype here: the code keeps $v0 free for an int result. */
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CANCEL);
            *statep = SEL_ITEMS_CANCEL;
            break;
        }
        if (trg & OP_PAD_LEFT) {
            if (!(t->selection & 1)) {
                break;
            }
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            t->selection &= ~1;
            TkMn2DrawSelItemsHelp(window);
            break;
        }
        if (trg & OP_PAD_RIGHT) {
            if (t->selection & 1) {
                break;
            }
            if (t->selection < t->itemCount - 1) {
                t->selection |= 1;
            } else {
                if (row == 0) {
                    break;
                }
                t->selection -= 1;
            }
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMn2DrawSelItemsHelp(window);
            break;
        }
        if ((rep & OP_PAD_L2) && pad == OP_PAD_L2 && row > 0) {
            int dst = t->firstRow - t->extent;
            if (dst < 0) {
                dst = 0;
            }
            if (dst == t->firstRow) {
                break;
            }
            t->targetRow = dst;
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuSetPlayerSwitchEnabled(0);
            state = SEL_ITEMS_PAGE_UP;
        } else if ((rep & OP_PAD_R2) && pad == OP_PAD_R2 && row < maxrow - 1) {
            int lim = maxrow - t->extent;
            int dst = t->firstRow + t->extent;
            if (dst >= lim) {
                dst = lim;
                if (dst < 0) {
                    dst = 0;
                }
            }
            if (dst == t->firstRow) {
                break;
            }
            t->targetRow = dst;
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuSetPlayerSwitchEnabled(0);
            state = SEL_ITEMS_PAGE_DOWN;
        } else if ((rep & OP_PAD_UP) && row > 0) {
            row--;
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            t->selection -= 2;
            TkMn2DrawSelItemsHelp(window);
            if (row >= t->firstRow) {
                break;
            }
            TkMenuSetPlayerSwitchEnabled(0);
            state = SEL_ITEMS_UP;
        } else if ((rep & OP_PAD_DOWN) && row < maxrow - 1) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            if (t->selection < t->itemCount - 2) {
                t->selection += 2;
                row++;
            } else {
                t->selection += 1;
                row++;
            }
            TkMn2DrawSelItemsHelp(window);
            if (row < t->firstRow + t->extent) {
                break;
            }
            TkMenuSetPlayerSwitchEnabled(0);
            state = SEL_ITEMS_DOWN;
        } else {
            break;
        }
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    }
    case SEL_ITEMS_UP:
        t->transition = MENU_RATIO_ONE;
        *statep = SEL_ITEMS_UP_MOVE;
        t->targetRow = t->firstRow = t->firstRow - 1;
        trg = 0;
    case SEL_ITEMS_UP_MOVE:
        t->transition -= MENU_RATIO_STEP(5);
        if (t->transition <= 0 || (trg & OP_PAD_UP)) {
            trg = 0;
            t->transition = 0;
            t->selection -= (t->firstRow - t->targetRow) * 2;
            t->firstRow = t->targetRow;
            TkMn2DrawSelItemsHelp(window);
            TkMenuSetPlayerSwitchEnabled(1);
            *statep = SEL_ITEMS_CHOOSE;
            state = SEL_ITEMS_CHOOSE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SEL_ITEMS_PAGE_UP:
        t->transition = MENU_RATIO_ONE;
        *statep = SEL_ITEMS_PAGE_UP_MOVE;
    case SEL_ITEMS_PAGE_UP_MOVE:
        t->transition -= MENU_RATIO_STEP(15);
        if (t->transition <= 0) {
            trg = 0;
            t->transition = 0;
            t->selection -= (t->firstRow - t->targetRow) * 2;
            t->firstRow = t->targetRow;
            TkMn2DrawSelItemsHelp(window);
            TkMenuSetPlayerSwitchEnabled(1);
            *statep = SEL_ITEMS_CHOOSE;
            state = SEL_ITEMS_CHOOSE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SEL_ITEMS_DOWN:
        t->transition = -MENU_RATIO_ONE;
        *statep = SEL_ITEMS_DOWN_MOVE;
        t->targetRow = t->firstRow = t->firstRow + 1;
        trg = 0;
    case SEL_ITEMS_DOWN_MOVE:
        t->transition += MENU_RATIO_STEP(5);
        if (t->transition >= 0 || (trg & OP_PAD_DOWN)) {
            t->transition = 0;
            t->selection += (t->targetRow - t->firstRow) * 2;
            t->firstRow = t->targetRow;
            TkMn2DrawSelItemsHelp(window);
            if (t->selection >= t->itemCount) {
                t->selection = t->itemCount - 1;
            }
            trg = 0;
            TkMenuSetPlayerSwitchEnabled(1);
            *statep = SEL_ITEMS_CHOOSE;
            state = SEL_ITEMS_CHOOSE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SEL_ITEMS_PAGE_DOWN:
        t->transition = -MENU_RATIO_ONE;
        *statep = SEL_ITEMS_PAGE_DOWN_MOVE;
    case SEL_ITEMS_PAGE_DOWN_MOVE:
        t->transition += MENU_RATIO_STEP(15);
        if (t->transition >= 0) {
            t->transition = 0;
            t->selection += (t->targetRow - t->firstRow) * 2;
            t->firstRow = t->targetRow;
            if (t->selection >= t->itemCount) {
                t->selection = t->itemCount - 1;
            }
            trg = 0;
            TkMn2DrawSelItemsHelp(window);
            TkMenuSetPlayerSwitchEnabled(1);
            *statep = SEL_ITEMS_CHOOSE;
            state = SEL_ITEMS_CHOOSE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SEL_ITEMS_PICK:
        t->results[t->selectionStep] = t->selection;
        t->selectionStep++;
        *statep = SEL_ITEMS_PICKED;
        break;
    case SEL_ITEMS_CANCEL:
        t->selectionStep--;
        *statep = SEL_ITEMS_CANCELLED;
        break;
    case SEL_ITEMS_PICKED:
    case SEL_ITEMS_CANCELLED:
    default:
        break;
    }
}

void TkMenuRestartWindow(Task *window) {
    if (window != 0) {
        window->selectionStep = 0;
        window->state = SEL_ITEMS_START;
    }
}

void MenuLimit_ModeWindowCtrl(Task *window) {
    if (window->selectionStep == 0) {
        TkMn2CtrlSelItemsWindow(window);
    }
}

void MenuSelList_DrawRow(Task *list, int x, int y, int index, int mode)
{
    MenuListRow *rows = SYS_TBL;
    MenuListRow *row;

    if (mode == TK_WIPE_NONE) {
        y -= list->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index < 0 || index >= list->itemCount) {
        return;
    }
    TkMn2DrawShapeByKind(x, y, MENU_ROW_ABILITY);
    TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
    row = &rows[index];
    if (row->u.choosable != 0) {
        u8 *text;
        switch (row->state) {
        case TK_ROW_NORMAL:
            TkMenuDrawMenuCommand(row->id, x, y, 0);
            break;
        case TK_ROW_SUMMON:
            text = (u8 *)AtelGetSummonNameforFinalBattleSelector(row->id);
            TkMn2DrawMesL(x + 0xC, y + 1, text, 0);
            break;
        case TK_ROW_OVERDRIVE_MODE:
            text = TkMenuMenu1Mes(row->id + BTL_TEXT_LIMIT_MODE);
            TkMn2DrawMesL(x + 0x1D, y + 1, text, 0);
            break;
        }
    }
}

void MenuSelList_DrawRows(Task *list, int mode, int page, int x, int y)
{
    int i;
    int right = page * 2 - 1;
    int left = page * 2 - 2;

    y += g_TkMenuSelListRowPos[1];
    for (i = 0; i < 9; i++) {
        MenuSelList_DrawRow(list, x + g_TkMenuSelListRowPos[0], y, left, mode);
        left += 2;
        MenuSelList_DrawRow(list, x + g_TkMenuSelListRightColPos[0], y, right, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
        right += 2;
    }
}

void MenuSelList_DrawCursor(Task *list, int dx, int dy)
{
    int x;
    int y = g_TkMenuSelListRightColPos[1] + dy + (((list->selection >> 1) - list->firstRow) << 5);

    if (list->selection & 1) {
        x = dx + g_TkMenuSelListRightColPos[0];
    } else {
        x = dx + g_TkMenuSelListRowPos[0];
    }
    TkMn2DrawHandCursor(x, y, 0);
}

void MenuSelList_DrawList(Task *list, s32 player)
{
    s16 y = g_TkMenuSelListRightColPos[1];

    if (list->firstRow == list->targetRow) {
        TkMn2DrawScissorWipeY(y, 7 * MENU_LIST_ROW_H, TK_WIPE_NONE, list->transition);
        MenuSelList_DrawRows(list, TK_WIPE_NONE, list->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(y, 7 * MENU_LIST_ROW_H, TK_WIPE_IN, list->transition);
        MenuSelList_DrawRows(list, TK_WIPE_IN, list->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(y, 7 * MENU_LIST_ROW_H, TK_WIPE_OUT, list->transition);
        MenuSelList_DrawRows(list, TK_WIPE_OUT, list->targetRow, 0, -(list->transition * 7 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    TkMn2DrawVertBar(g_TkMenuSelListScrollBarRect[0], g_TkMenuSelListScrollBarRect[1], g_TkMenuSelListScrollBarRect[2], g_TkMenuSelListScrollBarRect[3], list->firstRow, list->extent,
                  (list->itemCount + 1) >> 1);
    if (list->selectionStep >= 0) {
        MenuSelList_DrawCursor(list, 0xC, 1);
    }
}

void MenuLimit_WindowDraw(Task *window)
{
    union {
        u8 *tableBase;
        u8 *text;
    } scratch;
    int width;
    int player = TkMenuGetCurrentPlayer();
    MenuCommandEntry *command = MsMenuStatusNum(0, &scratch.tableBase);

    command += TkMenuGetCommandOffset(command, 5, player, 0x48);
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    if (window->data.learn.active != 0) {
        TkMn2DrawRectPlate(&g_TkMenuLimitWindowPlate);
        scratch.text = TkMn2GetCommandName(command->id);
        width = TkMn2StringWidth(scratch.text);
        TkMn2DrawMesL(g_TkMenuLimitWindowPlate.rect[0] + (g_TkMenuLimitWindowPlate.rect[2] - width) / 2, g_TkMenuLimitWindowPlate.rect[1] + 4, scratch.text, 0);
    } else {
        TkMn2DrawSheetCellPlate(g_TkMenuLimitFrameRect[0], g_TkMenuLimitFrameRect[1], 0);
    }
    MenuSelList_DrawList(window, player);
    TkMn2DrawKickSyncPacket();
}

int MenuLimit_WindowCanClose(Task *window) { return 1; }

int func_00230828(void) { return -1; }

void MenuLimit_WindowInit(Task *window) { window->state = SEL_ITEMS_OPEN; }

void TkMenuLimitClearWindow(void)
{
    Task *window = g_TkMenuLimitWindow;

    if (window != 0) {
        window->state = SEL_ITEMS_OPEN;
        window->selectionStep = 0;
    }
}

void TkMenuLimitClearWindow2(void)
{
    Task *window = g_TkMenuLimitModeWindow;

    if (window != 0) {
        window->state = SEL_ITEMS_OPEN;
        window->selectionStep = 0;
    }
}

void TkMenuLimitCloseWindow(void)
{
    if (g_TkMenuLimitWindow != 0) {
        g_TkMenuLimitWindow->closeRequested = 1;
        g_TkMenuLimitWindow = 0;
    }
}

void TkMenuLimitCloseWindow2(void)
{
    if (g_TkMenuLimitModeWindow != 0) {
        g_TkMenuLimitModeWindow->closeRequested = 1;
        g_TkMenuLimitModeWindow = 0;
    }
}

void MenuLimit_OpenWindow(int player);

static __inline__ void MenuLimit_InitWindow(Task *window, int player, int owner)
{
    window->data.learn.player = player;
    window->selection = 0;
    window->firstRow = 0;
    window->targetRow = 0;
    window->update = MenuLimit_ModeWindowCtrl;
    window->draw = MenuLimit_WindowDraw;
    window->canClose = MenuLimit_WindowCanClose;
    window->layer = 1;
    window->owner = owner;
    window->requiredSelections = 1;
    window->selectionStep = -1;
    window->onRegister = MenuLimit_WindowInit;
}

void MenuLimit_OpenWindow(int player)
{
    Task *window = TkMenuMainAllocWindow();

    MenuLimit_InitWindow(window, player, 2);
    window->data.learn.active = 1;
    window->itemCount = TkMn2GetListMax();
    window->group = 3;
    window->extent = 7;
    window->playSound = 1;
    TkMenuMainRegistWindow(window);
    g_TkMenuLimitWindow = window;
    TkMn2SeqStartScene(g_TkMenuLimitSeqScene0);
    TkMn2SeqStartScene(g_TkMenuLimitSeqScene14);
}

void MenuLimit_OpenModeWindow(int player)
{
    Task *window = TkMenuMainAllocWindow();

    TkMn2RefreshList(TK_LIST_OVERDRIVE_MODE);
    window->check = 0;
    MenuLimit_InitWindow(window, player, 2);
    window->data.learn.active = 0;
    window->itemCount = TkMn2GetListMax();
    window->group = 3;
    window->extent = 7;
    window->playSound = 0;
    window->firstRow = g_TkMenuLimitScrolls[player];
    window->targetRow = g_TkMenuLimitScrolls[player];
    window->selection = g_TkMenuLimitCursors[player];
    TkMenuMainRegistWindow(window);
    g_TkMenuLimitModeWindow = window;
}

/* Lines of the command window */
enum { LIMIT_LINE_LIST, LIMIT_LINE_MODES };

/* Steps of TkMenuCtrlLimit, in order from 0: the command, then the overdrives (LIST) or the overdrive modes (MODES).
 * No step leads to MODES_RESTART and LIST_RESTART: what START sets is replaced in the same call. */
enum {
    LIMIT_MENU_START, LIMIT_MENU_BEGIN, LIMIT_MENU_COMMAND_RESTART, LIMIT_MENU_COMMAND, LIMIT_MENU_MODES_ENTER,
    LIMIT_MENU_MODES_RESTART, LIMIT_MENU_MODES, LIMIT_MENU_LIST_RESTART, LIMIT_MENU_LIST_ENTER, LIMIT_MENU_LIST,
    LIMIT_MENU_CLOSE, LIMIT_MENU_CLOSE_2, LIMIT_MENU_END
};

void TkMenuCtrlLimit(V5Proc *t)
{
    s32 *statep = &t->state;
    u16 pad = TOMenuGetControlPad();
    u16 rep = TOMenuGetControlPadRep();
    int state;
    int player;

    TOMenuGetControlPadTrg();
    state = *statep;
loop:
    switch (state) {
    case LIMIT_MENU_START:
        *statep = LIMIT_MENU_LIST_RESTART;
    case LIMIT_MENU_BEGIN:
        *statep = LIMIT_MENU_COMMAND;
        state = LIMIT_MENU_COMMAND;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case LIMIT_MENU_COMMAND_RESTART:
        EE_PROTO(int (*)(void), TkMenuRestartSubCmdWindow2)();
        *statep = LIMIT_MENU_COMMAND;
        state = LIMIT_MENU_COMMAND;
        goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case LIMIT_MENU_COMMAND: {
        Task *subWindow = g_TkMenuSubCmdWindow0;
        s16 selection = subWindow->selection;
        s8 step = subWindow->selectionStep;

        switch (selection) {
        case LIMIT_LINE_LIST: {
            int player = TkMenuGetCurrentPlayer();
            if (g_TkMenuLimitWindow == 0) {
                MenuLimit_OpenWindow(player);
                g_TkMenuLimitWindow->selectionStep = -1;
            } else {
                TkMn2RefreshList(TK_LIST_COMMAND);
            }
            g_TkMenuLimitWindow->itemCount = TkMn2GetListMax();
            g_TkMenuLimitWindow->firstRow = g_TkMenuLimitListScrolls[player];
            g_TkMenuLimitWindow->targetRow = g_TkMenuLimitListScrolls[player];
            g_TkMenuLimitWindow->selection = g_TkMenuLimitListCursors[player];
            TkMenuLimitCloseWindow2();
            break;
        }
        case LIMIT_LINE_MODES: {
            int player = TkMenuGetCurrentPlayer();
            if (g_TkMenuLimitModeWindow == 0) {
                MenuLimit_OpenModeWindow(player);
                g_TkMenuLimitModeWindow->selectionStep = -1;
            } else {
                TkMn2RefreshList(TK_LIST_OVERDRIVE_MODE);
            }
            g_TkMenuLimitModeWindow->itemCount = TkMn2GetListMax();
            g_TkMenuLimitModeWindow->firstRow = g_TkMenuLimitScrolls[player];
            g_TkMenuLimitModeWindow->targetRow = g_TkMenuLimitScrolls[player];
            g_TkMenuLimitModeWindow->selection = g_TkMenuLimitCursors[player];
            TkMenuLimitCloseWindow();
            break;
        }
        }
        if (step > 0) {
            switch (selection) {
            case LIMIT_LINE_LIST:
                state = LIMIT_MENU_LIST_ENTER;
                goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            case LIMIT_LINE_MODES:
                state = LIMIT_MENU_MODES_ENTER;
                goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
        }
        if (step < 0) {
            state = LIMIT_MENU_CLOSE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    }
    case LIMIT_MENU_MODES_ENTER:
        TkMenuLimitClearWindow2();
        *statep = LIMIT_MENU_MODES;
    case LIMIT_MENU_MODES_RESTART:
        TkMenuLimitClearWindow2();
        *statep = LIMIT_MENU_MODES;
    case LIMIT_MENU_MODES:
        if (g_TkMenuLimitModeWindow != 0) {
            int player = TkMenuGetCurrentPlayer();
            if (g_TkMenuLimitModeWindow->selectionStep > 0) {
                MenuListRow *table = SYS_TBL;
                printf(g_TkMenuLimitSndOverdriveMsg);
                /* Bug of the original: this is the mask of all learned modes, the mode now set would be TkMn2GetOverDriveId. So to
                 * choose that one again sounds like a change too. */
                if (TkMn2GetOverDriveType(player) != table[g_TkMenuLimitModeWindow->selection].id) {
                    printf(g_TkMenuLimitSrcDstFmt, TkMn2GetOverDriveType(player), table[g_TkMenuLimitModeWindow->selection].id);
                    SndSepPlaySimple(MENU_SE_OVERDRIVE_MODE);
                } else {
                    SndSepPlaySimple(MENU_SE_ERROR);
                }
                TkMn2RefreshList(TK_LIST_OVERDRIVE_MODE);
                TkMn2SetOverDriveId(player, table[g_TkMenuLimitModeWindow->selection].id);
                TkMenuLimitClearWindow2();
                break;
            }
            if (g_TkMenuLimitModeWindow->selectionStep < 0) {
                g_TkMenuLimitScrolls[player] = g_TkMenuLimitModeWindow->firstRow;
                g_TkMenuLimitCursors[player] = g_TkMenuLimitModeWindow->selection;
                *statep = LIMIT_MENU_COMMAND_RESTART;
                break;
            }
        }
        if (TkMenuGetPlayerListMax() < 2) {
            break;
        }
        if (TkMenuGetPlayerSwitchEnabled() == 0) {
            break;
        }
        if ((rep & OP_PAD_L1) && pad == OP_PAD_L1) {
            player = TkMenuGetCurrentPlayer();
            SndSepPlaySimple(MENU_SE_CANCEL);
            g_TkMenuLimitScrolls[player] = g_TkMenuLimitModeWindow->firstRow;
            g_TkMenuLimitCursors[player] = g_TkMenuLimitModeWindow->selection;
            TkMenuSetPrevPlayer();
            player = TkMenuGetCurrentPlayer();
            TkMn2RefreshList(TK_LIST_OVERDRIVE_MODE);
            if (g_TkMenuLimitModeWindow != 0) {
                g_TkMenuLimitModeWindow->itemCount = TkMn2GetListMax();
                g_TkMenuLimitModeWindow->firstRow = g_TkMenuLimitScrolls[player];
                g_TkMenuLimitModeWindow->targetRow = g_TkMenuLimitScrolls[player];
                g_TkMenuLimitModeWindow->selection = g_TkMenuLimitCursors[player];
                TkMn2DrawSelItemsHelp(g_TkMenuLimitModeWindow);
            }
            break;
        }
        if ((rep & OP_PAD_R1) && pad == OP_PAD_R1) {
            player = TkMenuGetCurrentPlayer();
            SndSepPlaySimple(MENU_SE_CANCEL);
            g_TkMenuLimitScrolls[player] = g_TkMenuLimitModeWindow->firstRow;
            g_TkMenuLimitCursors[player] = g_TkMenuLimitModeWindow->selection;
            TkMenuSetNextPlayer();
            player = TkMenuGetCurrentPlayer();
            TkMn2RefreshList(TK_LIST_OVERDRIVE_MODE);
            if (g_TkMenuLimitModeWindow != 0) {
                g_TkMenuLimitModeWindow->itemCount = TkMn2GetListMax();
                g_TkMenuLimitModeWindow->firstRow = g_TkMenuLimitScrolls[player];
                g_TkMenuLimitModeWindow->targetRow = g_TkMenuLimitScrolls[player];
                g_TkMenuLimitModeWindow->selection = g_TkMenuLimitCursors[player];
                TkMn2DrawSelItemsHelp(g_TkMenuLimitModeWindow);
            }
            break;
        }
        break;
    case LIMIT_MENU_LIST_RESTART:
        TkMenuLimitClearWindow();
        *statep = LIMIT_MENU_LIST;
    case LIMIT_MENU_LIST_ENTER:
        TkMenuLimitClearWindow();
        *statep = LIMIT_MENU_LIST;
    case LIMIT_MENU_LIST:
        if (g_TkMenuLimitWindow != 0 && g_TkMenuLimitWindow->selectionStep != 0) {
            int player = TkMenuGetCurrentPlayer();
            g_TkMenuLimitListScrolls[player] = g_TkMenuLimitWindow->firstRow;
            g_TkMenuLimitListCursors[player] = g_TkMenuLimitWindow->selection;
            g_TkMenuLimitWindow->selectionStep = -1;
            *statep = LIMIT_MENU_COMMAND_RESTART;
            break;
        }
        if (TkMenuGetPlayerListMax() < 2) {
            break;
        }
        if (TkMenuGetPlayerSwitchEnabled() == 0) {
            break;
        }
        if ((rep & OP_PAD_L1) && pad == OP_PAD_L1) {
            player = TkMenuGetCurrentPlayer();
            SndSepPlaySimple(MENU_SE_CANCEL);
            g_TkMenuLimitListScrolls[player] = g_TkMenuLimitWindow->firstRow;
            g_TkMenuLimitListCursors[player] = g_TkMenuLimitWindow->selection;
            TkMenuSetPrevPlayer();
            player = TkMenuGetCurrentPlayer();
            TkMn2RefreshList(TK_LIST_COMMAND);
            if (g_TkMenuLimitWindow != 0) {
                g_TkMenuLimitWindow->itemCount = TkMn2GetListMax();
                g_TkMenuLimitWindow->firstRow = g_TkMenuLimitListScrolls[player];
                g_TkMenuLimitWindow->targetRow = g_TkMenuLimitListScrolls[player];
                g_TkMenuLimitWindow->selection = g_TkMenuLimitListCursors[player];
                TkMn2DrawSelItemsHelp(g_TkMenuLimitWindow);
            }
            break;
        }
        if ((rep & OP_PAD_R1) && pad == OP_PAD_R1) {
            player = TkMenuGetCurrentPlayer();
            SndSepPlaySimple(MENU_SE_CANCEL);
            g_TkMenuLimitListScrolls[player] = g_TkMenuLimitWindow->firstRow;
            g_TkMenuLimitListCursors[player] = g_TkMenuLimitWindow->selection;
            TkMenuSetNextPlayer();
            player = TkMenuGetCurrentPlayer();
            TkMn2RefreshList(TK_LIST_COMMAND);
            if (g_TkMenuLimitWindow != 0) {
                g_TkMenuLimitWindow->itemCount = TkMn2GetListMax();
                g_TkMenuLimitWindow->firstRow = g_TkMenuLimitListScrolls[player];
                g_TkMenuLimitWindow->targetRow = g_TkMenuLimitListScrolls[player];
                g_TkMenuLimitWindow->selection = g_TkMenuLimitListCursors[player];
                TkMn2DrawSelItemsHelp(g_TkMenuLimitWindow);
            }
            break;
        }
        break;
    case LIMIT_MENU_CLOSE:
        *statep = LIMIT_MENU_CLOSE_2;
    case LIMIT_MENU_CLOSE_2:
        *statep = LIMIT_MENU_END;
    case LIMIT_MENU_END:
        TkMenuMainSleepMenu(TK_MENU_LIMIT);
        TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
        break;
    default:
        break;
    }
}

void MenuLimit_Draw(void)
{
    int player = TkMenuGetCurrentPlayer();

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2DrawChrStatusPlate(g_TkMenuLimitIconPos[0], g_TkMenuLimitIconPos[1], player);
    DrawLimitPageOverDrive(g_TkMenuLimitPageRect[0], g_TkMenuLimitPageRect[1], player);
    TkMn2DrawKickSyncPacket();
}

void MenuLimit_InitScene(void) { MenuLimit_LoadLayout(); }

void MenuLimit_Open(V5Proc *task, int startArg)
{
    u8 *labels[2];
    u8 *help[2];
    int i;
    int currentPos;
    int playerCount;

    task->startArg = startArg;
    task->state = LIMIT_MENU_START;
    for (i = 0; i < 16; i++) {
        g_TkMenuLimitListScrolls[i] = 0;
        g_TkMenuLimitListCursors[i] = 0;
    }
    currentPos = TkMenuGetCurrentPlayerPos();
    playerCount = TkMenuGetPlayerListMax2();
    for (i = 0; i < playerCount; i++) {
        int player;
        int overdriveId;
        int count;
        int j;
        MenuListRow *entry = SYS_TBL;

        TkMenuSetCurrentPlayerPos(i);
        player = TkMenuGetPlayerFromIndex2(i);
        overdriveId = TkMn2GetOverDriveId(player);
        TkMn2RefreshList(TK_LIST_OVERDRIVE_MODE);
        count = TkMn2GetListMax();
        g_TkMenuLimitCursors[player] = 0;
        for (j = 0; j < count; j++, entry++) {
            if (overdriveId == entry->id) {
                g_TkMenuLimitCursors[player] = j;
                break;
            }
        }
        g_TkMenuLimitScrolls[player] = 0;
        if (g_TkMenuLimitCursors[player] >= 7) {
            int row = g_TkMenuLimitCursors[player] / 2;
            int rowCount = (count + 1) / 2;

            g_TkMenuLimitScrolls[player] = row - 3;
            if (row + 4 >= rowCount) {
                g_TkMenuLimitScrolls[player] = rowCount - 7;
                if (g_TkMenuLimitScrolls[player] < 0) {
                    g_TkMenuLimitScrolls[player] = 0;
                }
            }
        } else {
            g_TkMenuLimitScrolls[player] = 0;
        }
    }
    TkMenuSetCurrentPlayerPos(currentPos);
    TkMn2RefreshList(TK_LIST_COMMAND);
    labels[LIMIT_LINE_LIST] = TOMenuGetStatusMes(STATUS_TEXT_OVERDRIVES);
    labels[LIMIT_LINE_MODES] = TOMenuGetStatusMes(STATUS_TEXT_OVERDRIVE_MODES);
    help[LIMIT_LINE_LIST] = TOMenuGetStatusHelp(STATUS_TEXT_OVERDRIVES);
    help[LIMIT_LINE_MODES] = TOMenuGetStatusHelp(STATUS_TEXT_OVERDRIVE_MODES);
    TkMenuOpenSubCmdWindowStdWidth(0, labels, help, 2, SUBCMD_SWITCH_PLAYER);
    MenuSubCmd_CenterOpen();
    MenuLimit_OpenWindow(TkMenuGetCurrentPlayer());
    TkMenuSetSubCmdWindowCursor(0);
    TkMn2SeqStartScene(g_TkMenuLimitSeqScene0);
    TkMn2SeqStartScene(g_TkMenuLimitSeqScene14);
}

/* Starts the two scenes where the other screens stop theirs when they close. No effect: the main menu, woken right after
 * this, stops all scenes of the bank before they are drawn. */
void MenuLimit_CloseAll(void)
{
    TkMenuCloseSubCmdWindow();
    TkMenuLimitCloseWindow();
    TkMenuLimitCloseWindow2();
    TkMn2SeqStartScene(g_TkMenuLimitSeqScene0);
    TkMn2SeqStartScene(g_TkMenuLimitSeqScene14);
}

void MenuLimit_RemoveNop(void) {
}
