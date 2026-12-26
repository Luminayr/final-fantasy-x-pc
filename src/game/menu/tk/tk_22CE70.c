/* tu_255 0x22ce70-0x22fb30: high; ~Tk (config/tu_map.tsv) */
/* Aeon screen of the main menu. The player picks an aeon and then opens its status pages, teaches it an ability, or
 * raises one of ten stats. The last two are paid with items and appear only when certain key items are owned. The
 * aeon growth table gives the item and amount for each ability, and the item and size of the increase for each stat;
 * the number of items for a stat is computed from its present value. Nothing in the sources calls
 * MenuSummon_GrowSelectionFilled. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/particle_tables.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_transition.h"
#include "ffx/menu_popup.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_screens.h"
#include "ffx/message_codes.h"
#include "ffx/menu_texts.h"
#include "ffx/battle_codes.h"
#include "ffx/menu_layout.h"
#include "ffx/op_pad.h"
#include "ffx/menu_draw.h"

extern s32 g_TkMenuSummonGrowUsableMask;
extern char g_TkMenuSummonLearnFmt[];
extern char g_TkMenuSummonSnd102Msg[];
extern char g_TkMenuSummonSnd103Msg[];
extern s32 g_TkMenuSummonGrowHasItemsMask;
void MenuSummon_OpenWindow(void);
void MenuSummon_RestartWindow(void);

void TkMenuSummonLoadLayout(void)
{
    TkMn2GetCommonPlate(&g_TkMn2SummonBattleCountPlate, g_TkMenuSummonSeqRectSnoplt, g_TkMenuSummonSeqColSnoplt0, g_TkMenuSummonSeqColSnoplt1, 0, 0);
    TkMn2GetCommonPlate(&g_TkMn2SummonItemPlate, g_TkMenuSummonSeqRectShohiplt, g_TkMenuSummonSeqColShohiplt0, g_TkMenuSummonSeqColShohiplt1, 0, 0);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosShiplt, g_TkMn2SummonReqCellOfs);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosShshape, g_TkMn2SummonReqIconOfs);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosLshohi, g_TkMn2SummonReqValueOfs);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosRshohi, g_TkMn2SummonReqRemainValueOfs);
    TkMn2SeqGetRect(g_TkMenuSummonSeqRectShabscroll, g_TkMenuSummonScrollBarRect);
    TkMn2SeqGetRect(g_TkMenuSummonSeqRectShmojiplt1, g_TkMenuSummonWindowFrameRectA);
    TkMn2SeqGetRect(g_TkMenuSummonSeqRectShmojiplt2, g_TkMenuSummonWindowFrameRectB);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosShs, g_TkMenuSummonGrowValuePos);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosSnoplt, g_TkMn2SummonCountPlatePos);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosSnomoji, g_TkMn2SummonCountPosA);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosSno2moji, g_TkMn2SummonCountPosB);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPos5nameplt, g_TkMenuSummonListPos);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosNamestr, g_TkMenuSummonListCursorPos);
    TkMn2SeqGetPos(g_TkMenuSummonSeqPosShabplt, g_TkMenuSummonGrowRowsPos);
    g_TkMenuSummonListRowOffsetY = TkMn2SeqGetNum(g_TkMenuSummonSeqNum5nameplt);
}

/* Steps of the status window, in order from 0: the button goes through four pages */
enum {
    STATUS_WINDOW_START, STATUS_WINDOW_START_2, STATUS_WINDOW_START_3, STATUS_WINDOW_RESTART, STATUS_WINDOW_INPUT,
    STATUS_WINDOW_IDLE_ENTER, STATUS_WINDOW_IDLE, STATUS_WINDOW_PAGE1_OPEN, STATUS_WINDOW_PAGE1, STATUS_WINDOW_PAGE2_OPEN,
    STATUS_WINDOW_PAGE2, STATUS_WINDOW_PAGE3_OPEN, STATUS_WINDOW_PAGE3, STATUS_WINDOW_PAGE4_OPEN, STATUS_WINDOW_PAGE4,
    STATUS_WINDOW_LEAVE, STATUS_WINDOW_LEFT
};

void MenuSummon_StatusWindowCtrl(Task *window)
{
    s32 *state = &window->state;
    u16 pad;
    u16 rep;
    u16 trg;
    int summon;
    int se;

    pad = TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    Menu_CursorEase(1, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos);
    TkMn2CalcStatusBGRatio();
    summon = TkMenuGetCurrentSummon();
    switch (window->state) {
    case STATUS_WINDOW_START:
        *state = STATUS_WINDOW_START_2;
    case STATUS_WINDOW_START_2:
        *state = STATUS_WINDOW_START_3;
    case STATUS_WINDOW_START_3:
        *state = STATUS_WINDOW_INPUT;
        break;
    case STATUS_WINDOW_RESTART:
        TMn2SetStatusBGDiff(-MENU_RATIO_STEP(12));
        TkMn2SeqStopScene(g_TkMenuSummonSeqScene24);
        *state = STATUS_WINDOW_INPUT;
        break;
    case STATUS_WINDOW_INPUT:
        switch (summon) {
        case SUMMON_ID_YOJIMBO:
        case SUMMON_ID_CINDY:
        case SUMMON_ID_SANDY:
        case SUMMON_ID_MINDY:
            break;
        default:
            if (trg & OP_PAD_CIRCLE) {
                PLAY_SE(MENU_SE_CURSOR);
                *state = STATUS_WINDOW_PAGE1_OPEN;
                return;
            }
        }
        if (trg & OP_PAD_CROSS) {
            PLAY_SE(MENU_SE_CANCEL);
            *state = STATUS_WINDOW_LEAVE;
        }
        if (TkMenuGetSummonListMax() >= 2) {
            if (TkMenuGetPlayerSwitchEnabled() != 0) {
                if ((rep & OP_PAD_L1) && pad == OP_PAD_L1) {
                    PLAY_SE(MENU_SE_CANCEL);
                    TkMenuSetPrevSummon();
                    TkMenuFlushSummonCommand(TkMenuGetCurrentSummon());
                    return;
                } else if ((rep & OP_PAD_R1) && pad == OP_PAD_R1) {
                    PLAY_SE(MENU_SE_CANCEL);
                    TkMenuSetNextSummon();
                    TkMenuFlushSummonCommand(TkMenuGetCurrentSummon());
                    return;
                }
            }
        }
        break;
    case STATUS_WINDOW_IDLE_ENTER:
        *state = STATUS_WINDOW_IDLE;
        break;
    case STATUS_WINDOW_PAGE1_OPEN:
        TMn2SetStatusBGDiff(MENU_RATIO_STEP(12));
        TkMn2SeqStartScene(g_TkMenuSummonSeqScene24);
        TkMenuOpenStatusPageWindow(1, 1, 0x42, 0);
        *state = STATUS_WINDOW_PAGE1;
        break;
    case STATUS_WINDOW_PAGE1:
        if (trg & OP_PAD_CIRCLE) {
            PLAY_SE(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(1);
            *state = STATUS_WINDOW_PAGE2_OPEN;
        } else if (trg & OP_PAD_CROSS) {
            PLAY_SE(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(1);
            *state = STATUS_WINDOW_RESTART;
        }
        break;
    case STATUS_WINDOW_PAGE2_OPEN:
        TkMenuOpenStatusPageWindow(1, 2, 0x43, 0);
        *state = STATUS_WINDOW_PAGE2;
        break;
    case STATUS_WINDOW_PAGE2:
        if (trg & OP_PAD_CIRCLE) {
            PLAY_SE(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(2);
            *state = STATUS_WINDOW_PAGE3_OPEN;
        } else if (trg & OP_PAD_CROSS) {
            PLAY_SE(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(2);
            *state = STATUS_WINDOW_RESTART;
        }
        break;
    case STATUS_WINDOW_PAGE3_OPEN:
        TkMenuOpenStatusPageWindow(1, 3, 0x47, 0);
        *state = STATUS_WINDOW_PAGE3;
        break;
    case STATUS_WINDOW_PAGE3:
        if (trg & OP_PAD_CIRCLE) {
            PLAY_SE(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(3);
            *state = STATUS_WINDOW_PAGE4_OPEN;
        } else if (trg & OP_PAD_CROSS) {
            PLAY_SE(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(3);
            *state = STATUS_WINDOW_RESTART;
        }
        break;
    case STATUS_WINDOW_PAGE4_OPEN:
        TkMenuOpenStatusPageWindow(1, 4, 0x46, 0);
        *state = STATUS_WINDOW_PAGE4;
        break;
    case STATUS_WINDOW_PAGE4:
        if (trg & OP_PAD_CIRCLE) {
            se = MENU_SE_CURSOR;
        } else if (trg & OP_PAD_CROSS) {
            se = MENU_SE_CANCEL;
        } else {
            break;
        }
        PLAY_SE(se);
        TkMenuCloseStatusPageWindow(4);
        *state = STATUS_WINDOW_RESTART;
        break;
    case STATUS_WINDOW_LEAVE:
        window->selectionStep = -1;
        *state = STATUS_WINDOW_LEFT;
        break;
    case STATUS_WINDOW_IDLE:
    case STATUS_WINDOW_LEFT:
        break;
    }
}

void MenuSummon_StatusWindowDraw(Task *window)
{
    int summon = TkMenuGetCurrentSummon();

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkMn2DrawInitPacket();
    MenuStatus_DrawPage(0, 0, summon, 1, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos, MENU_RATIO_ONE);
    TkMn2MainStatusPlayerStatus(0, 0, summon, MENU_RATIO_ONE);
    MenuStatus_DrawSummonPlate(0, 0, summon, 1, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos);
    TkMn2DrawStatusBG(TkMn2GetStatusBG(), 1);
    TkMn2DrawKickSyncPacket();
}

int MenuSummon_StatusWindowCanClose(Task *window) { return 1; }

void MenuSummon_OpenStatusWindow(void)
{
    Task *window = TkMenuMainAllocWindow();

    g_TkMenuSummonStatusWindow = window;
    window->update = MenuSummon_StatusWindowCtrl;
    window->draw = MenuSummon_StatusWindowDraw;
    window->canClose = MenuSummon_StatusWindowCanClose;
    window->group = 3;
    window->selectionStep = 0;
    g_TkMenuFaceSlideRatio = 0;
    g_TkMenuFaceSlideFromPos = TkMenuGetCurrentSummonPos();
    g_TkMenuFaceSlideToPos = TkMenuGetCurrentSummonPos();
    g_TkMenuFacePlayerPos = TkMenuGetCurrentSummonPos();
    TkMenuMainRegistWindow(window);
    TkMenuFlushSummonCommand(TkMenuGetCurrentSummon());
    TkMn2InitStatusBG();
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene15);
    TkMn2SeqStartScene(g_TkMenuSummonSeqScene11);
}

void MenuSummon_CloseStatusWindow(void)
{
    if (g_TkMenuSummonStatusWindow) {
        TkMn2InitStatusBG();
        g_TkMenuSummonStatusWindow->closeRequested = 1;
        g_TkMenuSummonStatusWindow = 0;
        TkMn2SeqStopScene(g_TkMenuSummonSeqScene11);
    }
}

void MenuSummon_DrawGrowItemRow(Task *window, int x, int y, int index, int mode)
{
    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index >= 0 && index < window->itemCount) {
        MenuListRow *row;

        TkMn2DrawShapeByKind(x, y, MENU_ROW_ABILITY);
        TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
        row = SYS_TBL;
        row += index;
        if (row->state != TK_ROW_EMPTY) {
            TkMenuDrawMenuCommand(row->id, x, y, row->state != TK_ROW_GROW);
        }
    }
}

void MenuSummon_DrawGrowItemRows(Task *window, int mode, int firstRow, int x, int y)
{
    int i;

    x += g_TkMenuSummonGrowRowsPos[0];
    y += g_TkMenuSummonGrowRowsPos[1];
    for (i = -1; i < 10; i++) {
        MenuSummon_DrawGrowItemRow(window, x, y, i + firstRow, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
    }
}

void MenuSummon_DrawGrowCursor(Task *window, int x, int y) { TkMn2DrawHandCursor(x, y + ((window->selection - window->firstRow) << 5), 0); }

typedef struct {
    s16 rect[4];
    s32 w8;
    s32 wC;
} Box16;

void MenuSummon_GrowWindowDraw(Task *window)
{
    FlagRec box;
    s32 chr;
    MenuListRow *row;
    s32 item;
    u8 amount;
    int x;
    s16 y;

    TkVU1SyncPath_thunk();
    chr = TkMenuGetCurrentSummon();
    row = SYS_TBL;
    row += window->selection;
    if (row->state != TK_ROW_EMPTY) {
        BattleUpgrade *upgrade = &TkMn2GetSummonGrow()[row->u.upgradeIndex];
        item = upgrade->materialId;
        amount = upgrade->amount;
    } else {
        item = -1;
        amount = 0;
    }
    if (item >= 0) {
        TkMn2ItemRequireWindow(g_TkMn2SummonItemPlate.rect[0], g_TkMn2SummonItemPlate.rect[1], item, amount, 0);
    }
    MenuStatus_DrawPage(0, 0, chr, 3, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos, MENU_RATIO_ONE);
    /* DEBT(TYPE): this call was compiled with an int prototype */
    EE_PROTO(int (*)(int, int, int, int, s32 *, s32 *, s32 *, s32 *), MenuStatus_DrawSummonPlate)(0, 0, chr, 3, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos);
    TkMn2DrawSheetCellPlate(g_TkMenuSummonWindowFrameRectA[0], g_TkMenuSummonWindowFrameRectA[1], MENU_HEAD_SUMMON_LEARN);
    if (item >= 0) {
        TkMn2DrawSheetCellPlate(g_TkMenuSummonWindowFrameRectB[0], g_TkMenuSummonWindowFrameRectB[1], MENU_HEAD_NEEDED_ITEM);
    }
    y = g_TkMenuSummonGrowRowsPos[1];
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_NONE, window->transition);
        MenuSummon_DrawGrowItemRows(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_IN, window->transition);
        MenuSummon_DrawGrowItemRows(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_OUT, window->transition);
        MenuSummon_DrawGrowItemRows(window, TK_WIPE_OUT, window->targetRow, 0, -(window->transition * 9 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    MenuSummon_DrawGrowCursor(window, g_TkMenuSummonGrowRowsPos[0] + 0xC, g_TkMenuSummonGrowRowsPos[1] + 1);
    TkMn2DrawVertBar(g_TkMenuSummonScrollBarRect[0], g_TkMenuSummonScrollBarRect[1], g_TkMenuSummonScrollBarRect[2], g_TkMenuSummonScrollBarRect[3], window->firstRow, window->extent, window->itemCount);
    x = 0x1E0 - TkMn2StringWidth(TOMenuGetSummonMes(SUMMON_TEXT_SHOW_ABILITIES));
    x -= g_TkMn2StatusLabelOfs[0];
    box.rect[1] = g_TkMn2StatusCommonPlate.rect[1];
    box.rect[3] = g_TkMn2StatusCommonPlate.rect[3];
    box.rect[2] = MENU_SCREEN_W - x;
    box.color0 = g_TkMn2StatusCommonPlate.color0;
    box.color1 = g_TkMn2StatusCommonPlate.color1;
    box.rect[0] = x;
    TkMn2DrawCommonWindow(&box);
    TkMn2DrawShapeXY(box.rect[0] + g_TkMn2StatusIconOfs[0], box.rect[1] + g_TkMn2StatusIconOfs[1], MENU_SHAPE_NOTICE_A2);
    TkMn2DrawMesL(box.rect[0] + g_TkMn2StatusLabelOfs[0], box.rect[1] + g_TkMn2StatusLabelOfs[1], TOMenuGetSummonMes(SUMMON_TEXT_SHOW_ABILITIES), 0);
    TkMn2DrawStatusBG(TkMn2GetStatusBG(), 1);
    TkMn2DrawKickSyncPacket();
}

int MenuSummon_GrowSelectionFilled(Task *window)
{
    MenuListRow *row = SYS_TBL;

    row += window->selection;
    return row->state != TK_ROW_EMPTY;
}
int MenuSummon_GrowWindowCanClose(Task *window) { return 1; }

/* Steps of the list of abilities to learn (g_TkMenuSummonGrowState), in order from 0; triangle shows the four status pages */
enum {
    LEARN_LIST_START, LEARN_LIST_RESTART, LEARN_LIST_INPUT, LEARN_LIST_PAGE1_OPEN, LEARN_LIST_PAGE1, LEARN_LIST_PAGE2_OPEN,
    LEARN_LIST_PAGE2, LEARN_LIST_PAGE3_OPEN, LEARN_LIST_PAGE3, LEARN_LIST_PAGE4_OPEN, LEARN_LIST_PAGE4
};

void MenuSummon_GrowWindowCtrl(Task *window)
{
    int pad = TOMenuGetControlPad();
    int trg;
    s32 *state;
    s32 step;

    TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    TkMn2CalcStatusBGRatio();
    state = &g_TkMenuSummonGrowState;
    step = g_TkMenuSummonGrowState;
again:
    switch (step) {
    case LEARN_LIST_START:
        *state = LEARN_LIST_INPUT;
        step = LEARN_LIST_INPUT;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case LEARN_LIST_RESTART:
        TMn2SetStatusBGDiff(-MENU_RATIO_STEP(12));
        *state = LEARN_LIST_INPUT;
    case LEARN_LIST_INPUT:
        TkMenuCtrlSelFileWindow(window);
        if (window->selectionStep == 0 && (trg & OP_PAD_TRIANGLE) && pad == OP_PAD_TRIANGLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuSetHelpMessage(0);
            *state = LEARN_LIST_PAGE1_OPEN;
            return;
        }
        if (window->selection < window->itemCount && window->selectionStep == 0) {
            TkMn2DrawSelItemsHelp(window);
            return;
        }
        break;
    case LEARN_LIST_PAGE1_OPEN:
        TMn2SetStatusBGDiff(MENU_RATIO_STEP(12));
        TkMenuOpenStatusPageWindow(1, 1, 0x42, 0);
        *state = LEARN_LIST_PAGE1;
        break;
    case LEARN_LIST_PAGE1:
        if (trg & OP_PAD_TRIANGLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(1);
            *state = LEARN_LIST_PAGE2_OPEN;
        } else if (trg & OP_PAD_CROSS) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(1);
            *state = LEARN_LIST_RESTART;
        }
        break;
    case LEARN_LIST_PAGE2_OPEN:
        TkMenuOpenStatusPageWindow(1, 2, 0x43, 0);
        *state = LEARN_LIST_PAGE2;
        break;
    case LEARN_LIST_PAGE2:
        if (trg & OP_PAD_TRIANGLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(2);
            *state = LEARN_LIST_PAGE3_OPEN;
        } else if (trg & OP_PAD_CROSS) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(2);
            *state = LEARN_LIST_RESTART;
        }
        break;
    case LEARN_LIST_PAGE3_OPEN:
        TkMenuOpenStatusPageWindow(1, 3, 0x47, 0);
        *state = LEARN_LIST_PAGE3;
        break;
    case LEARN_LIST_PAGE3:
        if (trg & OP_PAD_TRIANGLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(3);
            *state = LEARN_LIST_PAGE4_OPEN;
        } else if (trg & OP_PAD_CROSS) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(3);
            *state = LEARN_LIST_RESTART;
        }
        break;
    case LEARN_LIST_PAGE4_OPEN:
        TkMenuOpenStatusPageWindow(1, 4, 0x46, 0);
        *state = LEARN_LIST_PAGE4;
        break;
    case LEARN_LIST_PAGE4:
        if (trg & OP_PAD_TRIANGLE) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            TkMenuCloseStatusPageWindow(4);
            *state = LEARN_LIST_RESTART;
        } else if (trg & OP_PAD_CROSS) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkMenuCloseStatusPageWindow(4);
            *state = LEARN_LIST_RESTART;
        }
        break;
    }
}

void MenuSummon_GrowWindowInit(Task *window)
{
    TkMn2RefreshList(TK_LIST_SUMMON_GROW);
    g_TkMenuSummonGrowState = LEARN_LIST_START;
    window->itemCount = TkMn2GetListCount();
}

static __inline__ void TkMenuSetWindowGroup(Task *window, int group, int extent)
{
    window->playSound = 0;
    window->group = group;
    window->extent = extent;
}

Task *TkMn2OpenSummonGrowWindow(void)
{
    Task *window = TkMenuMainAllocWindow();

    window->onRegister = MenuSummon_GrowWindowInit;
    TkMenuInitWindow(window, MenuSummon_GrowWindowCtrl, MenuSummon_GrowWindowDraw, MenuSummon_GrowWindowCanClose, 2);
    window->requiredSelections = 1;
    window->itemCount = TkMn2GetSummonGrowMax();
    TkMenuSetWindowGroup(window, 3, 9);
    window->openStep = MENU_RATIO_STEP(24);
    TkMenuMainRegistWindow(window);
    g_TkMenuSummonGrowWindow = window;
    TkMn2InitStatusBG();
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene15);
    TkMn2SeqStartScene(g_TkMenuSummonSeqScene16);
    return window;
}

void TkMn2RestartSummonGrowWindow(void)
{
    if (g_TkMenuSummonGrowWindow != 0) {
        TkMenuRestartSelFileWindow(g_TkMenuSummonGrowWindow);
    }
}

void TkMn2CloseSummonGrowWindow(void)
{
    Task *window = g_TkMenuSummonGrowWindow;

    if (window != 0) {
        window->closeRequested = 1;
        TkMn2SeqStopScene(g_TkMenuSummonSeqScene16);
    }
}

void MenuSummon_WindowCtrl(Task *window)
{
    TkMn2CalcStatusBGRatio();
    TkMenuCtrlSelFileWindow(window);
    if (window->selection < window->itemCount) {
        if (window->selectionStep == 0) {
            TkMenuSetHelpMessage(TOMenuGetSummonHelp(g_TkMenuSummonGrowStats[window->selection].helpId));
        }
    }
}

int MenuSummon_GetStat(PartySlot *player, AeonStat *stat, int current)
{
    u8 *base = (u8 *)player;
    switch (stat->width) {
    case 4:
        return *(s32 *)(base + (current ? stat->currentOffset : stat->baseOffset));
    case 1:
    default:
        return base[current ? stat->currentOffset : stat->baseOffset];
    }
}

void MenuSummon_DrawGrowRow(Task *window, int x, int y, int index, int mode)
{
    int dim;
    int value;

    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index < 0 || index >= window->itemCount) {
        return;
    }
    TkMn2DrawShapeByKind(x, y, MENU_ROW_ABILITY);
    TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
    dim = ((g_TkMenuSummonGrowUsableMask >> index) & 1) ^ 1;
    TkMn2DrawMesL(x + 0x1D, y + 1, TOMenuGetSummonMes(g_TkMenuSummonGrowStats[index].helpId), dim);
    value = MenuSummon_GetStat(MsGetSavePlayerPtr(TkMenuGetCurrentSummon()), &g_TkMenuSummonGrowStats[index], 1);
    TkMn2DrawValueMR(x + g_TkMenuSummonGrowValuePos[0], y + g_TkMenuSummonGrowValuePos[1], value, dim);
}

void MenuSummon_DrawGrowRows(Task *window, int mode, int firstRow, int x, int y)
{
    int i;

    x += g_TkMenuSummonGrowRowsPos[0];
    y += g_TkMenuSummonGrowRowsPos[1];
    for (i = -1; i < 10; i++) {
        MenuSummon_DrawGrowRow(window, x, y, i + firstRow, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
    }
}

void MenuSummon_SetStat(PartySlot *player, AeonStat *stat, int current, int value)
{
    u8 *base = (u8 *)player;
    switch (stat->width) {
    case 4:
        *(s32 *)(base + (current ? stat->currentOffset : stat->baseOffset)) = value;
        break;
    case 1:
    default:
        base[current ? stat->currentOffset : stat->baseOffset] = value;
        break;
    }
}

BattleUpgrade *MenuSummon_GrowEntry(int statIndex) {
    BattleUpgrade *base = TkMn2GetSummonGrow() + statIndex;

    return base + TkMn2GetSummonGrowMax();
}

int Math_Clamp1To99(int x) {
    if (x < 1) {
        x = 1;
    }
    if (x > 99) {
        x = 99;
    }
    return x;
}

void MenuSummon_GrowStat(int statIndex, int aeonId)
{
    PartySlot *chr = MsGetSavePlayerPtr(aeonId);
    BattleUpgrade *upgrade;
    AeonStat *stat;
    int cost;
    u32 value;

    if (statIndex < 10) {
        upgrade = MenuSummon_GrowEntry(statIndex);
        stat = &g_TkMenuSummonGrowStats[statIndex];
        cost = Math_Clamp1To99(stat->materialCost(aeonId, MenuSummon_GetStat(chr, stat, 1)));
        MsSaveItemUse(upgrade->materialId, -cost);
        value = MenuSummon_GetStat(chr, stat, 0) + upgrade->amount;
        if (value > stat->limit) {
            value = stat->limit;
        }
        MenuSummon_SetStat(chr, stat, 0, value);
    }
    TkMsSetSaveParam(aeonId);
}

s32 MenuSummon_GrowInfo(s32 statIndex, s32 aeonId, s32 *materialId, s32 *cost) {
    PartySlot *player;
    AeonStat *stat;
    s32 value;
    s32 canRaise;
    BattleUpgrade *upgrade;
    s32 item;

    canRaise = 0;
    *materialId = -1;
    *cost = 0;
    player = MsGetSavePlayerPtr(aeonId);
    if (statIndex < 0xA) {
        upgrade = MenuSummon_GrowEntry(statIndex);
        stat = &g_TkMenuSummonGrowStats[statIndex];
        item = upgrade->materialId;
        *materialId = item;
        value = MenuSummon_GetStat(player, stat, 1);
        if (value < stat->limit) {
            canRaise = 1;
            *cost = Math_Clamp1To99(stat->materialCost(aeonId, value));
        } else {
            *cost = 0;
        }
    }
    return canRaise;
}

void MenuSummon_RefreshGrowMasks(int aeonId)
{
    int materialId;
    int cost;
    int i;
    int canRaise;

    g_TkMenuSummonGrowUsableMask = 0;
    g_TkMenuSummonGrowHasItemsMask = 0;
    for (i = 0; i < 10; i++) {
        canRaise = MenuSummon_GrowInfo(i, aeonId, &materialId, &cost);
        if (MsGetSaveItemNum(materialId) >= cost) {
            g_TkMenuSummonGrowHasItemsMask |= 1 << i;
            if (canRaise != 0) {
                g_TkMenuSummonGrowUsableMask |= 1 << i;
            }
        }
    }
}

void MenuSummon_Window2Draw(Task *window)
{
    FlagRec box; /* DEBT(PADDING): unused local matching original stack frame size */
    s32 item;
    s32 cost;
    s32 chr;
    s16 y;

    TkVU1SyncPath_thunk();
    chr = TkMenuGetCurrentSummon();
    MenuSummon_GrowInfo(window->selection, chr, &item, &cost);
    if (item >= 0) {
        TkMn2ItemRequireWindow(g_TkMn2SummonItemPlate.rect[0], g_TkMn2SummonItemPlate.rect[1], item, cost, 0);
    }
    MenuStatus_DrawPage(0, 0, chr, 3, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos, MENU_RATIO_ONE);
    /* DEBT(TYPE): this call was compiled with an int prototype */
    EE_PROTO(int (*)(int, int, int, int, s32 *, s32 *, s32 *, s32 *), MenuStatus_DrawSummonPlate)(0, 0, chr, 3, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos);
    TkMn2DrawSheetCellPlate(g_TkMenuSummonWindowFrameRectA[0], g_TkMenuSummonWindowFrameRectA[1], MENU_HEAD_SUMMON_RAISE);
    if (item >= 0) {
        TkMn2DrawSheetCellPlate(g_TkMenuSummonWindowFrameRectB[0], g_TkMenuSummonWindowFrameRectB[1], MENU_HEAD_NEEDED_ITEM);
    }
    y = g_TkMenuSummonGrowRowsPos[1];
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_NONE, window->transition);
        MenuSummon_DrawGrowRows(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_IN, window->transition);
        MenuSummon_DrawGrowRows(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_OUT, window->transition);
        MenuSummon_DrawGrowRows(window, TK_WIPE_OUT, window->targetRow, 0, -(window->transition * 9 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    MenuSummon_DrawGrowCursor(window, g_TkMenuSummonGrowRowsPos[0] + 0xC, g_TkMenuSummonGrowRowsPos[1] + 1);
    TkMn2DrawVertBar(g_TkMenuSummonScrollBarRect[0], g_TkMenuSummonScrollBarRect[1], g_TkMenuSummonScrollBarRect[2], g_TkMenuSummonScrollBarRect[3], window->firstRow, window->extent, window->itemCount);
    TkMn2DrawStatusBG(TkMn2GetStatusBG(), 1);
    TkMn2DrawKickSyncPacket();
}

void MenuSummon_Window2InitNop(Task *window) {
}

int MenuSummon_Window2CanClose(Task *window) { return 1; }

int MenuSummon_Window2SelectionCheck(Task *window, int index, int action) { return 1; }

Task *MenuSummon_OpenWindow2(void)
{
    int summon = TkMenuGetCurrentSummon();
    Task *window = TkMenuMainAllocWindow();

    window->onRegister = MenuSummon_Window2InitNop;
    TkMenuInitWindow(window, MenuSummon_WindowCtrl, MenuSummon_Window2Draw, MenuSummon_Window2CanClose, 2);
    window->check = MenuSummon_Window2SelectionCheck;
    window->requiredSelections = 1;
    window->itemCount = 10;
    window->group = 3;
    window->extent = 9;
    window->playSound = 0;
    window->selectionStep = 0;
    window->openStep = MENU_RATIO_STEP(24);
    TkMenuMainRegistWindow(window);
    g_TkMenuSummonWindow2 = window;
    TkMn2InitStatusBG();
    MenuSummon_RefreshGrowMasks(summon);
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene15);
    TkMn2SeqStartScene(g_TkMenuSummonSeqScene16);
    return window;
}

void TkMenuSummonCloseWindow2(void)
{
    Task *window = g_TkMenuSummonWindow2;

    if (window != 0) {
        window->closeRequested = 1;
        g_TkMenuSummonWindow2 = 0;
        TkMn2SeqStopScene(g_TkMenuSummonSeqScene16);
    }
}

void MenuSummon_RestartWindow2(void)
{
    if (g_TkMenuSummonWindow2 != 0) {
        TkMenuRestartSelFileWindow(g_TkMenuSummonWindow2);
    }
}

/* Key items for the lines of the command window. 0xA022 has no name in the English texts. */
enum { KEY_ITEM_SUMMONERS_SOUL = 0xA01E, KEY_ITEM_AEONS_SOUL = 0xA01F, KEY_ITEM_22 = 0xA022 };

/* Lines of the command window: g_TkMenuSummonCmdKinds */
enum { SUMMON_LINE_STATUS, SUMMON_LINE_LEARN, SUMMON_LINE_RAISE };

/* Steps of TkMenuCtrlSummon, in order from 0: the aeon (LIST), then its status, an ability to learn or a value to raise */
enum {
    SUMMON_START, SUMMON_START_2, SUMMON_COMMAND_RESTART, SUMMON_COMMAND_RESTART_2, SUMMON_COMMAND_ENTER,
    SUMMON_COMMAND_ENTER_2, SUMMON_COMMAND, SUMMON_IDLE_ENTER, SUMMON_IDLE, SUMMON_LIST_OPEN, SUMMON_LIST_RESTART,
    SUMMON_LIST_ENTER, SUMMON_LIST_ENTER_2, SUMMON_LIST, SUMMON_STATUS_OPEN, SUMMON_STATUS, SUMMON_LEARN_OPEN,
    SUMMON_LEARN_RESTART, SUMMON_LEARN, SUMMON_LEARN_CHOSEN, SUMMON_LEARN_REFUSED, SUMMON_LEARN_ANSWER, SUMMON_LEARN_DONE,
    SUMMON_LEARN_DONE_WAIT, SUMMON_RAISE_OPEN, SUMMON_RAISE_RESTART, SUMMON_RAISE, SUMMON_RAISE_CHOSEN, SUMMON_RAISE_REFUSED,
    SUMMON_RAISE_ANSWER, SUMMON_RAISE_DONE, SUMMON_RAISE_DONE_WAIT, SUMMON_IDLE2_ENTER, SUMMON_IDLE2, SUMMON_CLOSE,
    SUMMON_CLOSE_2, SUMMON_END
};

static inline void TkMenuSummonOpenGrowDialog(s32 *state)
{
    MenuListRow *row = SYS_TBL;
    u8 *message;
    u8 *yes;
    u8 *no;
    Task *dialog;

    row += g_TkMenuSummonGrowWindow->selection;
    TkMn2SetMacroParam(0, MESSAGE_MACRO_CHARACTER, TkMenuGetCurrentSummon());
    TkMn2SetMacroParam(1, MACRO_ARG_COMMAND, row->id);
    switch (row->state) {
    case TK_ROW_GROW:
        message = TkMenuSummonMes(SUMMON_TEXT_ASK_LEARN);
        yes = TkMenuSummonMes(SUMMON_TEXT_YES);
        no = TkMenuSummonMes(SUMMON_TEXT_NO);
        TkMenuOpenSubCmdWindow(message, yes, no);
        dialog = TOMenuGetYesNoWindow();
        dialog->layer = 3;
        dialog->playSound = 0;
        PLAY_SE(MENU_SE_CURSOR);
        *state = SUMMON_LEARN_ANSWER;
        return;
    case TK_ROW_GROW_LEARNED:
        message = TkMenuSummonMes(SUMMON_TEXT_LEARNED);
        break;
    case TK_ROW_GROW_TOO_FEW:
        message = TkMenuSummonMes(SUMMON_TEXT_TOO_FEW_ITEMS);
        break;
    case TK_ROW_GROW_LOCKED:
    default:
        message = TkMenuSummonMes(SUMMON_TEXT_CANNOT_LEARN);
        break;
    }
    TkMenuOpenSubCmdWindow(message, 0, 0);
    dialog = TOMenuGetYesNoWindow();
    dialog->layer = 3;
    PLAY_SE(MENU_SE_ERROR);
    *state = SUMMON_LEARN_REFUSED;
}

/* Asks whether the chosen value is to be raised, or says why it cannot be. */
static inline void summonOpenRaiseDialog(s32 *state)
{
    int statIndex = g_TkMenuSummonWindow2->selection;
    BattleUpgrade *upgrade = MenuSummon_GrowEntry(statIndex);
    u8 *message;
    u8 *yes;
    u8 *no;
    Task *yesNo;
    TkMn2SetMacroParam(0, MESSAGE_MACRO_CHARACTER, TkMenuGetCurrentSummon());
    TkMn2SetMacroParam(1, MACRO_ARG_TEXT, (sptr)TOMenuGetStatusMes(g_TkMenuSummonGrowStats[statIndex].nameId));
    TkMn2SetMacroParam(2, MACRO_ARG_NUMBER, upgrade->amount);
    if ((g_TkMenuSummonGrowUsableMask >> statIndex) & 1) {
        message = TkMenuSummonMes(SUMMON_TEXT_ASK_RAISE);
        yes = TkMenuSummonMes(SUMMON_TEXT_YES);
        no = TkMenuSummonMes(SUMMON_TEXT_NO);
        TkMenuOpenSubCmdWindow(message, yes, no);
        yesNo = TOMenuGetYesNoWindow();
        yesNo->layer = 3;
        yesNo->playSound = 0;
        MENU_CALL_AND_SET_STATE(EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR), state, SUMMON_RAISE_ANSWER);
    } else {
        if ((g_TkMenuSummonGrowHasItemsMask >> statIndex) & 1) {
            message = TkMenuSummonMes(SUMMON_TEXT_AT_LIMIT);
        } else {
            message = TkMenuSummonMes(SUMMON_TEXT_TOO_FEW_ITEMS);
        }
        TkMenuOpenSubCmdWindow(message, 0, 0);
        yesNo = TOMenuGetYesNoWindow();
        yesNo->layer = 3;
        MENU_CALL_AND_SET_STATE(EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_ERROR), state, SUMMON_RAISE_REFUSED);
    }
}

/* Says which value was raised by how much. */
static inline void summonShowRaised(s32 *state)
{
    int statIndex = g_TkMenuSummonWindow2->selection;
    BattleUpgrade *upgrade = MenuSummon_GrowEntry(statIndex);
    Task *yesNo;
    TkMn2SetMacroParam(0, MESSAGE_MACRO_CHARACTER, TkMenuGetCurrentSummon());
    TkMn2SetMacroParam(1, MACRO_ARG_TEXT, (sptr)TOMenuGetStatusMes(g_TkMenuSummonGrowStats[statIndex].nameId));
    TkMn2SetMacroParam(2, MACRO_ARG_NUMBER, upgrade->amount);
    TkMenuOpenSubCmdWindow(TkMenuSummonMes(SUMMON_TEXT_RAISE_DONE), 0, 0);
    yesNo = TOMenuGetYesNoWindow();
    yesNo->layer = 4;
    *state = SUMMON_RAISE_DONE_WAIT;
}

void TkMenuCtrlSummon(V5Proc *task)
{
    s32 *state = &task->state;
    s32 step;

    TOMenuGetControlPad();
    TOMenuGetControlPadRep();
    TOMenuGetControlPadTrg();
    step = task->state;
again:
    switch (step) {
    case SUMMON_START:
        *state = SUMMON_START_2;
        break;
    case SUMMON_START_2:
        *state = SUMMON_LIST_OPEN;
        break;
    case SUMMON_COMMAND_RESTART:
    case SUMMON_COMMAND_RESTART_2:
        TkMenuRestartSubCmdWindow2();
        *state = SUMMON_COMMAND_ENTER;
        break;
    case SUMMON_COMMAND_ENTER:
        *state = SUMMON_COMMAND_ENTER_2;
        break;
    case SUMMON_COMMAND_ENTER_2:
        *state = SUMMON_COMMAND;
        break;
    case SUMMON_COMMAND:
        if (g_TkMenuSubCmdWindow0->selectionStep < 0) {
            *state = SUMMON_CLOSE;
        }
        if (g_TkMenuSubCmdWindow0->selectionStep > 0) {
            *state = SUMMON_LIST_RESTART;
        }
        break;
    case SUMMON_IDLE_ENTER:
        *state = SUMMON_IDLE;
        break;
    case SUMMON_LIST_OPEN:
        MenuSummon_OpenWindow();
        *state = SUMMON_LIST_ENTER;
        break;
    case SUMMON_LIST_RESTART:
        MenuSummon_RestartWindow();
        *state = SUMMON_LIST_ENTER;
        break;
    case SUMMON_LIST_ENTER:
        *state = SUMMON_LIST_ENTER_2;
        break;
    case SUMMON_LIST_ENTER_2:
        *state = SUMMON_LIST;
        break;
    case SUMMON_LIST:
        if (g_TkMenuSummonWindow->selectionStep < 0) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            if (g_TkMenuSummonCmdCount >= 2) {
                *state = SUMMON_COMMAND_RESTART_2;
            } else {
                *state = SUMMON_CLOSE;
            }
        } else if (g_TkMenuSummonWindow->selectionStep > 0) {
            int chr = TkMenuGetCurrentSummon();
            int sel = 0;
            if (g_TkMenuSubCmdWindow0 != 0) {
                sel = g_TkMenuSummonCmdKinds[g_TkMenuSubCmdWindow0->selection];
            }
            switch (sel) {
            case SUMMON_LINE_STATUS:
                SndSepPlaySimple(MENU_SE_CURSOR);
                TkMenuSummonCloseWindow();
                step = SUMMON_STATUS_OPEN;
                goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            case SUMMON_LINE_LEARN:
                if (chr < SUMMON_ID_YOJIMBO) {
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    TkMenuSummonCloseWindow();
                    step = SUMMON_LEARN_OPEN;
                    goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
                }
                SndSepPlaySimple(MENU_SE_ERROR);
                break;
            case SUMMON_LINE_RAISE:
                SndSepPlaySimple(MENU_SE_CURSOR);
                TkMenuSummonCloseWindow();
                step = SUMMON_RAISE_OPEN;
                goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
        }
        break;
    case SUMMON_STATUS_OPEN:
        MenuSummon_OpenStatusWindow();
        *state = SUMMON_STATUS;
        break;
    case SUMMON_STATUS:
        if (g_TkMenuSummonStatusWindow->selectionStep < 0) {
            MenuSummon_CloseStatusWindow();
            *state = SUMMON_LIST_OPEN;
            step = SUMMON_LIST_OPEN;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SUMMON_LEARN_OPEN:
        TkMn2OpenSummonGrowWindow();
        *state = SUMMON_LEARN;
        break;
    case SUMMON_LEARN_RESTART:
        TkMn2RestartSummonGrowWindow();
        *state = SUMMON_LEARN;
        break;
    case SUMMON_LEARN:
        if (g_TkMenuSummonGrowWindow != 0) {
            if (g_TkMenuSummonGrowWindow->selectionStep < 0) {
                TkMn2CloseSummonGrowWindow();
                *state = SUMMON_LIST_OPEN;
                step = SUMMON_LIST_OPEN;
            } else if (g_TkMenuSummonGrowWindow->selectionStep != 0) {
                TkMn2InitStatusBG();
                step = SUMMON_LEARN_CHOSEN;
            } else {
                break;
            }
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case SUMMON_LEARN_CHOSEN:
        TkMenuSummonOpenGrowDialog(state);
        break;
    case SUMMON_LEARN_ANSWER:
        {
            Task *yesNo = TOMenuGetYesNoWindow();
            if (yesNo->selectionStep < 0) {
                EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
                *state = SUMMON_LEARN_RESTART;
            } else if (yesNo->selectionStep != 0) {
                s16 sel = yesNo->selection;
                TOMenuCloseYesNoWindow();
                switch (sel) {
                case ANSWER_YES:
                    {
                        MenuListRow *row = SYS_TBL;
                        int chr;
                        BattleUpgrade *upgrade;
                        int result;
                        row += g_TkMenuSummonGrowWindow->selection;
                        chr = TkMenuGetCurrentSummon();
                        upgrade = &TkMn2GetSummonGrow()[row->u.upgradeIndex];
                        result = MsSetSaveCommand(chr, row->id, 1);
                        MsSaveItemUse(upgrade->materialId, -upgrade->amount);
                        printf(g_TkMenuSummonLearnFmt, chr, row->id, row->id, result);
                        printf(g_TkMenuSummonSnd102Msg);
                        SndSepPlaySimple(MENU_SE_LEARN);
                        TkMn2RefreshList(TK_LIST_SUMMON_GROW);
                        step = SUMMON_LEARN_DONE;
                        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
                    }
                case ANSWER_NO:
                    MENU_CALL_AND_SET_STATE(EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR), state, SUMMON_LEARN_RESTART);
                    break;
                }
            }
        }
        break;
    case SUMMON_LEARN_DONE:
        TkMenuOpenSubCmdWindow(TkMenuSummonMes(SUMMON_TEXT_LEARN_DONE), 0, 0);
        *state = SUMMON_LEARN_DONE_WAIT;
        break;
    case SUMMON_LEARN_REFUSED:
    case SUMMON_LEARN_DONE_WAIT:
        {
            Task *yesNo = TOMenuGetYesNoWindow();
            if (yesNo != 0 && yesNo->selectionStep != 0) {
                EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
                *state = SUMMON_LEARN_RESTART;
            }
        }
        break;
    case SUMMON_RAISE_OPEN:
        MenuSummon_OpenWindow2();
        *state = SUMMON_RAISE;
        break;
    case SUMMON_RAISE_RESTART:
        MenuSummon_RestartWindow2();
        *state = SUMMON_RAISE;
        break;
    case SUMMON_RAISE:
        if (g_TkMenuSummonWindow2->selectionStep < 0) {
            TkMenuSummonCloseWindow2();
            *state = SUMMON_LIST_OPEN;
            step = SUMMON_LIST_OPEN;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        if (g_TkMenuSummonWindow2->selectionStep != 0) {
            *state = SUMMON_RAISE_CHOSEN;
        }
        break;
    case SUMMON_RAISE_CHOSEN:
        summonOpenRaiseDialog(state);
        break;
    case SUMMON_RAISE_ANSWER:
        {
            Task *yesNo = TOMenuGetYesNoWindow();
            if (yesNo->selectionStep < 0) {
                EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
                *state = SUMMON_RAISE_RESTART;
            } else if (yesNo->selectionStep != 0) {
                s16 sel = yesNo->selection;
                TOMenuCloseYesNoWindow();
                if (sel == ANSWER_YES) {
                    int statIndex = g_TkMenuSummonWindow2->selection;
                    MenuSummon_GrowStat(statIndex, TkMenuGetCurrentSummon());
                    printf(g_TkMenuSummonSnd103Msg);
                    SndSepPlaySimple(MENU_SE_RAISE);
                    MenuSummon_RefreshGrowMasks(TkMenuGetCurrentSummon());
                    *state = SUMMON_RAISE_DONE;
                } else {
                    MENU_CALL_AND_SET_STATE(EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR), state, SUMMON_RAISE_RESTART);
                }
            }
        }
        break;
    case SUMMON_RAISE_DONE:
        summonShowRaised(state);
        break;
    case SUMMON_RAISE_REFUSED:
    case SUMMON_RAISE_DONE_WAIT:
        {
            Task *yesNo = TOMenuGetYesNoWindow();
            if (yesNo != 0 && yesNo->selectionStep != 0) {
                EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
                *state = SUMMON_RAISE_RESTART;
            }
        }
        break;
    case SUMMON_IDLE2_ENTER:
        *state = SUMMON_IDLE2;
        break;
    case SUMMON_CLOSE:
        *state = SUMMON_CLOSE_2;
        break;
    case SUMMON_CLOSE_2:
        *state = SUMMON_END;
        break;
    case SUMMON_END:
        TkMenuMainSleepMenu(TK_MENU_SUMMON);
        TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
        break;
    case SUMMON_IDLE:
    case SUMMON_IDLE2:
        break;
    }
}

void MenuSummon_DrawNop(void) {
}

void MenuSummon_InitScene(void) { TkMenuSummonLoadLayout(); }

int MenuSummon_SubCmdSelectionCheck(Task *window, int index, int action) { return 1; }

void MenuSummon_Open(V5Proc *task)
{
    u8 *labels[4];
    u8 *help[4];
    int count = 1;

    task->state = SUMMON_START;
    labels[0] = TkMenuSummonMes(SUMMON_TEXT_STATUS);
    help[0] = TkMenuSummonHelp(SUMMON_TEXT_STATUS);
    g_TkMenuSummonCmdKinds[0] = SUMMON_LINE_STATUS;
    if (MsImportantGet(KEY_ITEM_SUMMONERS_SOUL) != 0 || MsImportantGet(KEY_ITEM_22) != 0) {
        labels[count] = TkMenuSummonMes(SUMMON_TEXT_LEARN);
        help[count] = TkMenuSummonHelp(SUMMON_TEXT_LEARN);
        g_TkMenuSummonCmdKinds[count] = SUMMON_LINE_LEARN;
        count++;
    }
    if (MsImportantGet(KEY_ITEM_AEONS_SOUL) != 0) {
        labels[count] = TkMenuSummonMes(SUMMON_TEXT_RAISE);
        help[count] = TkMenuSummonHelp(SUMMON_TEXT_RAISE);
        g_TkMenuSummonCmdKinds[count] = SUMMON_LINE_RAISE;
        count++;
    }
    g_TkMenuSummonCmdCount = count;
    if (count >= 2) {
        TkMenuOpenSubCmdWindowStdWidth(MenuSummon_SubCmdSelectionCheck, labels, help, count, SUBCMD_SWITCH_SUMMON);
        MenuSubCmd_CenterOpen();
        TkMenuSetSubCmdWindowCursor(0);
    }
    g_TkMenuFaceSlideRatio = 0;
    g_TkMenuFaceSlideFromPos = TkMenuGetCurrentSummonPos();
    g_TkMenuFaceSlideToPos = TkMenuGetCurrentSummonPos();
    g_TkMenuFacePlayerPos = TkMenuGetCurrentSummonPos();
}

void MenuSummon_CloseAll(void)
{
    if (g_TkMenuSummonCmdCount >= 2) {
        TkMenuCloseSubCmdWindow();
    }
    TkMenuSummonCloseWindow();
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene0);
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene11);
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene15);
    TkMn2SeqStopScene(g_TkMenuSummonSeqScene16);
}

void MenuSummon_RemoveNop(void) {
}

/* Task.state of the window with the list of aeons */
enum {
    AEON_WINDOW_OPEN, AEON_WINDOW_OPENING, AEON_WINDOW_ENTER, AEON_WINDOW_CHOOSE,
    AEON_WINDOW_CHOSEN, AEON_WINDOW_CHOSEN_HELD, AEON_WINDOW_CANCEL, AEON_WINDOW_CANCELLED
};

void MenuSummon_CmdWindowCtrl(Task *window)
{
    s32 *state = &window->state;
    u16 pad;
    u16 rep;
    u16 trg;

    pad = TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    TkMenuWindowStepFade(window);
    Menu_CursorEase(1, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos);
    switch (window->state) {
    case AEON_WINDOW_OPEN:
        TkMenuRefreshSubCmdHelp();
        window->openStep = MENU_RATIO_STEP(12);
        *state = AEON_WINDOW_OPENING;
    case AEON_WINDOW_OPENING:
        if (window->openRatio >= MENU_RATIO_ONE) {
            if (TOMenuGetFirstReadEndFlag() != 0) {
                *state = AEON_WINDOW_ENTER;
            }
        }
        /* Bug of the original: without a break here the window does not wait for the two conditions */
    case AEON_WINDOW_ENTER:
        *state = AEON_WINDOW_CHOOSE;
        break;
    case AEON_WINDOW_CHOOSE:
        if (trg & OP_PAD_CIRCLE) {
            if (window->check != 0) {
                if (window->check(window, window->selection, window->selectionStep) == 0) {
                    SndSepPlaySimple(MENU_SE_ERROR);
                    return;
                }
            }
            *state = AEON_WINDOW_CHOSEN;
        } else if (trg & OP_PAD_CROSS) {
            *state = AEON_WINDOW_CANCEL;
        } else if (TkMenuGetSummonListMax() >= 2) {
            if ((rep & OP_PAD_UP) || ((rep & OP_PAD_L1) && pad == OP_PAD_L1)) {
                PLAY_SE(MENU_SE_CURSOR);
                TkMenuSetPrevSummon();
                return;
            } else if ((rep & OP_PAD_DOWN) || ((rep & OP_PAD_R1) && pad == OP_PAD_R1)) {
                PLAY_SE(MENU_SE_CURSOR);
                TkMenuSetNextSummon();
                return;
            }
        }
        break;
    case AEON_WINDOW_CHOSEN:
        window->selectionStep = 1;
        window->openStep = -MENU_RATIO_STEP(12);
        *state = AEON_WINDOW_CHOSEN_HELD;
        break;
    case AEON_WINDOW_CANCEL:
        window->selectionStep = -2;
        window->openStep = -MENU_RATIO_STEP(12);
        *state = AEON_WINDOW_CANCELLED;
        break;
    case AEON_WINDOW_CHOSEN_HELD:
    case AEON_WINDOW_CANCELLED:
        break;
    }
}

void TkMn2DrawCrossSummonBattleCountPlate(int x, int y, int id)
{
    FlagRec box;
    PartySlot *summon = MsGetSavePlayerPtr(id);
    int textX, textY;

    box = g_TkMn2SummonBattleCountPlate;
    box.rect[0] = g_TkMn2SummonCountPlatePos[0] + x;
    box.rect[1] = g_TkMn2SummonCountPlatePos[1] + y;
    TkMn2DrawCommonWindow(&box);
    textX = g_TkMn2SummonCountPosA[0] + box.rect[0];
    textY = g_TkMn2SummonCountPosA[1] + box.rect[1];
    TkMn2DrawMesL(textX, textY, TkMenuStatusMes(STATUS_TEXT_AWAY), 0x53);
    textX = g_TkMn2SummonCountPosB[0] + box.rect[0];
    textY = g_TkMn2SummonCountPosB[1] + box.rect[1];
    TkMn2SetMacroParam(4, MACRO_ARG_NUMBER, summon->recoveryBattles);
    TkMn2DrawMesExtL(textX, textY, TkMenuStatusMes(STATUS_TEXT_BATTLES_LEFT), 0);
}

void TkMn2DrawSummonPlateCheckHP(int x, int y, int id)
{
    int hp = TkMenuGetHP(id);
    int damageClass = MenuPlayer_DamageClass(id);
    int disabled = 0;

    if (g_TkMenuSubCmdWindow0 != 0) {
        if (g_TkMenuSummonCmdKinds[g_TkMenuSubCmdWindow0->selection] == SUMMON_LINE_LEARN && id >= SUMMON_ID_YOJIMBO) {
            damageClass = 1;
            disabled = 1;
        }
    }
    if (hp > 0) {
        TkMn2DrawChrHpMpPlate(x, y, id, damageClass);
    } else {
        TkMn2DrawChrNamePlate(x, y, id, disabled ? damageClass : 0x53);
        TkMn2DrawCrossSummonBattleCountPlate(x, y, id);
    }
}

void MenuSummon_DrawList(int slide, int unused, int selectionStep)
{
    int i = 0;
    int count = TkMenuGetSummonListMax();
    int x = g_TkMenuSummonListPos[0] + slide;
    int y = g_TkMenuSummonListPos[1];

    for (; i < count; i++) {
        TkMn2DrawSummonPlateCheckHP(x, y, TkMenuGetSummonFromIndex(i));
        if (i == TkMenuGetCurrentSummonPos()) {
            if (selectionStep >= 0) {
                TkMn2DrawHandCursor(x + g_TkMenuSummonListCursorPos[0], y + g_TkMenuSummonListCursorPos[1], 0);
            } else if (selectionStep == -1) {
                TkMn2DrawHandCursor(x + g_TkMenuSummonListCursorPos[0], y + g_TkMenuSummonListCursorPos[1], 1);
            }
        }
        y += g_TkMenuSummonListRowOffsetY;
    }
}

void MenuSummon_WindowDraw(Task *window)
{
    int slide;

    TkMenuGetCurrentSummon();
    slide = MenuMn2_Ease(window->openRatio, window->openStep) * 0x180 / MENU_RATIO_ONE;
    if (window->openStep < 0) {
        slide = 0;
    }
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2TransFaceTex(1);
    MenuSummon_DrawFaceSlide(g_TkMn2FaceSlideOfs[0], g_TkMn2FaceSlideOfs[1], g_TkMenuFaceSlideRatio, g_TkMenuFaceSlideFromPos, g_TkMenuFaceSlideToPos);
    MenuSummon_DrawList(slide, 0, window->selectionStep);
    TkMn2DrawKickSyncPacket();
}

void MenuSummon_WindowInitNop(Task *window) {
}

int MenuSummon_WindowCanClose(Task *window) { return 1; }

int MenuSummon_CmdSelectionCheck(Task *window, int index, int action)
{
    u8 kind = 0;
    int summon;
    int selectable;

    if (g_TkMenuSubCmdWindow0 != 0) {
        kind = g_TkMenuSummonCmdKinds[g_TkMenuSubCmdWindow0->selection];
    }
    summon = TkMenuGetCurrentSummon();
    selectable = 1;
    if (kind == SUMMON_LINE_LEARN) {
        if (summon >= SUMMON_ID_YOJIMBO) {
            selectable = 0;
        }
    }
    return selectable;
}

void MenuSummon_OpenWindow(void)
{
    Task *window = TkMenuMainAllocWindow();

    window->onRegister = MenuSummon_WindowInitNop;
    g_TkMenuSummonWindow = window;
    window->update = MenuSummon_CmdWindowCtrl;
    window->draw = MenuSummon_WindowDraw;
    window->canClose = MenuSummon_WindowCanClose;
    window->check = MenuSummon_CmdSelectionCheck;
    window->openStep = MENU_RATIO_STEP(12);
    TkMenuMainRegistWindow(window);
    TkMn2SeqStartScene(g_TkMenuSummonSeqScene0);
    TkMn2SeqStartScene(g_TkMenuSummonSeqScene15);
}

void MenuSummon_RestartWindow(void)
{
    if (g_TkMenuSummonWindow) {
        if (g_TkMenuSummonCmdCount >= 2) {
            g_TkMenuSummonWindow->state = AEON_WINDOW_ENTER;
        } else {
            g_TkMenuSummonWindow->state = AEON_WINDOW_OPEN;
        }
        g_TkMenuSummonWindow->selectionStep = 0;
        TkMn2InitStatusBG();
    }
}

void TkMenuSummonCloseWindow(void)
{
    if (g_TkMenuSummonWindow != 0) {
        g_TkMenuSummonWindow->closeRequested = 1;
        g_TkMenuSummonWindow = 0;
    }
}
