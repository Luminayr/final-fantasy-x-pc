/* tu_240 0x214650-0x216fa0: low; ~TOBtlInit (config/tu_map.tsv) */
/* Main control of the battle menu. TOControlBtlWindow, called every battle frame, runs a stack of up to eight
 * windows; choosing goes one level deeper, cancel goes back. The finished command, with its targets if it needs any,
 * goes to the battle with MsSetBtlCommand; until then the current choice is sent each frame as a preview for the turn
 * order. TODrawBtlWindow draws the windows; the rest reads the pad and checks if a command can be used. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"
#include "ffx/globals.h"
#include "ffx/battle_party_stats.h"
#include "ffx/battle_tables.h"
#include "ffx/op_pad.h"
#include "ffx/btl_menu_window.h"
#include "ffx/battle_codes.h"
#include "ffx/menu_screens.h"

extern char g_TOBtlWindowSeqDumm79[];

void TOBtlInitChrNum(void);
void TOBtlInitStatusWin(void);
void TOBtlInitEnemyLimit(void);
void TOBtlInitInfoWin(void);
void TOBtlInitInfoWinMes(void);
void TOBtlClearHelpText(void);
void TOBtlDrawLimitTimer(void);
void TOBtlInitLimitTimer(void);

void TOBtlInit(void)
{
    int i;
    int j;
    int k;

    for (i = 0; i < BTL_CURSOR_SAVE_CHRS; i++) {
        g_TOBtlCursorMemorySetFlags[i] = 0;
    }
    for (i = 0; i < BTL_CURSOR_SAVE_CHRS; i++) {
        for (j = 0; j < BTL_CURSOR_SAVE_DEPTH; j++) {
            g_TOBtlCursorSaveTable[i][j] = (BattleCursorSave){0};
            for (k = 0; k < 4; k++) {
                g_TOBtlCursorSaveTable[i][j].selectedItems[k] = BTL_ITEM_NONE;
            }
            g_TOBtlCursorSaveTable[i][j].commandId = BTL_ITEM_NONE;
        }
    }
}

void TOInitBtlWindow(void)
{
    int i;
    int j;

    TOInitPadData();
    g_TOBtlWindowActive = 1;
    g_TOBtlTwoSelectMode = BTL_TWO_SELECT_NONE;
    TOBtlInitActiveChrCursor();
    TOSeqGetNum(SEQ_BANK_BATTLE, g_TOBtlWindowSeqDumm79, &g_TOBtlWindowMinWidth);
    TOSetExeMessageWindowArea(MESSAGE_AREA_BATTLE);
    memset(g_TOBtlMenuWindowStack, 0, sizeof(g_TOBtlMenuWindowStack));
    memset(&toTarget, 0, sizeof(toTarget));
    for (i = 0; i < BTL_CURSOR_SAVE_CHRS; i++) {
        for (j = 0; j < BTL_CURSOR_SAVE_DEPTH; j++) {
            g_TOBtlCursorSaveTable[i][j].targetMask = 0;
        }
    }
    g_TOBtlActiveChrIdx = BTL_CHR_NONE;
    g_TOBtlStatusWinDisp = 1;
    g_TOBtlActiveChrMask = 0;
    g_TOBtlDamageGlyphCount = 0;
    TOBtlInitChrNum();
    TOBtlInitStatusWin();
    TOBtlInitEnemyLimit();
    TOBtlInitInfoWin();
    TOBtlInitInfoWinMes();
    TOBtlClearHelpText();
    TOBtlInitSimpleHelpMes(0);
    TOBtlInitSimpleHelpMes(1);
    TOBtlInitLimitTimer();
    TOBtlResetCursorQueue();
    TOSeqInitAllScene(SEQ_BANK_BATTLE);
}

void TOControlBtlWindow(void)
{
    int i;
    BattleMenuWindow *window;

    TOSeqCtrl(SEQ_BANK_BATTLE);
    TOBtlLoadTargetLists();
    TOBtlCtrlSimpleHelpMesNop(0);
    TOBtlCtrlSimpleHelpMesNop(1);
    TOBtlCtrlStatusWin();
    TOBtlCtrlEnemyLimit();
    TOBtlCtrlLibraWindow();
    TOBtlCtrlLimitTimer();
    TOBtlCtrlAuronLimitWindow();
    TOBtlCtrlTidusLimitWindow();
    TOBtlCtrlLuluLimitWindow();
    if (MsBattleGetStatus() == 1 && g_TOBtlActiveChrMask != 0) {
        TOBtlCtrlActiveChrCursor();
        TOBtlResetCursorQueue();
        for (i = 0; i < BTL_WINDOW_STACK_SIZE; i++) {
            switch (g_TOBtlMenuWindowStack[i].state) {
            case BTL_STATE_FREE:
                break;
            case BTL_STATE_INITIALIZE:
                window = &g_TOBtlMenuWindowStack[i];
                if (window->initialize != 0) {
                    window->initialize(window);
                }
                window->state++;
                break;
            case BTL_STATE_OPENING:
                window = &g_TOBtlMenuWindowStack[i];
                if (window->open(window) == 1) {
                    window->state++;
                }
                break;
            case BTL_STATE_OPEN: {
                BattleMenuWindow *current = &g_TOBtlMenuWindowStack[i];

                current->update(current);
                break;
            }
            case BTL_STATE_NEW:
            case BTL_STATE_LEFT:
                g_TOBtlMenuWindowStack[i].state++;
                break;
            case BTL_STATE_CLOSING:
                window = &g_TOBtlMenuWindowStack[i];
                if (window->close(window) == 1) {
                    window->state = BTL_STATE_FREE;
                }
                break;
            }
        }
        TOBtlCtrlHelpWin();
        TOBtlCtrlInfoWin();
        TOBtlCtrlInfoWinMes();
        TOControlMsSetMenuCommand();
    }
}

void TODrawBtlWindow(void)
{
    int i;

    if (g_TOBtlWindowActive == 0) {
        return;
    }
    MsBattleCursorCalc();
    TOMkpSetEnvBtlWindow();
    TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOSeqDraw(SEQ_BANK_BATTLE, 0);
    TOBtlDrawDamageValue2();
    TOBtlDrawSimpleHelpMes(0);
    TOBtlDrawSimpleHelpMes(1);
    if (MsBattleGetStatus() != 2 && MsBattleGetStatus() != 1) {
        return;
    }
    if (g_TOBtlStatusWinDisp == 1) {
        TOBtlDrawStatusWin();
    }
    TOBtlDrawEnemyLimit();
    TOBtlDrawLibraWindow();
    TOBtlDrawAuronLimitWindow();
    TOBtlDrawTidusLimitWindow();
    TOBtlDrawLuluLimitWindow();
    TOBtlDrawLimitTimer();
    if (g_TOBtlActiveChrMask != 0) {
        TOBtlDrawActiveChrCursor(g_TOBtlActiveChrIdx);
        TOBtlDrawCtbWindow(g_TOBtlCtbWindowX, g_TOBtlCtbWindowY);
        for (i = 0; i < BTL_WINDOW_STACK_SIZE; i++) {
            if (g_TOBtlMenuWindowStack[i].state >= BTL_STATE_OPENING) {
                BattleMenuCallback fn = g_TOBtlMenuWindowStack[i].render;
                if (fn != 0) {
                    fn(&g_TOBtlMenuWindowStack[i]);
                }
            }
        }
        TOBtlDrawHelpWin();
        TOBtlDrawInfoWin(toTarget.selectedId, 0x14, 0x46);
        TOBtlDrawInfoWinMes(toTarget.selectedId);
    }
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOSeqDraw(SEQ_BANK_BATTLE, 1);
    TOBtlDrawCursorQueue();
}

void TOClearBtlWindow(void)
{
    TOBtlStopLimitTimer();
    TOInitPadData();
    TOSetExeMessageWindowArea(MESSAGE_AREA_MAIN);
    g_TOBtlWindowActive = 0;
}

/* Cleared at the start of a turn; of the first three members only that is known */
typedef struct BtlReservedCost {
    s16 h0;
    s16 h2;
    s16 h4;
    u16 mp; /* of the first command of a double cast, while the second is chosen */
} BtlReservedCost;
extern BtlReservedCost D_00692040;
void TOBtlInitAnm(void);
void TOBtlInitCtbWindow(void);

void TOSetBtlActiveChr(int chr)
{
    if (MsBattleGetStatus() == 1 && g_TOBtlActiveChrMask == 0) {
        memset(D_00690678, 0, 0x20);
        D_00690698 = 0;
        g_TOBtlTwoSelectMode = BTL_TWO_SELECT_NONE;
        g_TOBtlGilInputAmount = 0;
        memset(g_TOBtlMenuWindowStack, 0, sizeof(g_TOBtlMenuWindowStack));
        g_BtlActionDepth = -1;
        memset(&D_00692040, 0, sizeof(D_00692040));
        memset(&g_TOBtlPendingCommand, 0, sizeof(g_TOBtlPendingCommand));
        TOBtlInitAnm();
        TOBtlInitCtbWindow();
        TOBtlInitChrNum();
        TOBtlInitStatusWin();
        TOBtlClearHelpText();
        TOBtlInitSimpleHelpMes(0);
        TOBtlInitSimpleHelpMes(1);
        TOBtlInitInfoWin();
        TOBtlInitInfoWinMes();
        TOBtlInitLimitTimer();
        g_TOBtlActiveChrMask |= 1 << chr;
        g_TOBtlActiveChrIdx = chr;
        TOBtlSetNextAction(chr, BTL_OPEN_MAIN_WINDOW);
    }
}

void TOBtlSetCommand(int depth, int chr, int commandId);
void TOBtlSetTarget(int depth, int chr, int commandId);
void TOBtlSetDefaultCursorPos(BattleMenuWindow *window);
void TOBtlFinishCommand(void);

int TOBtlSetNextAction(int chr, int commandId)
{
    int i;

    /* Bug of the original: at the start of a turn g_BtlActionDepth is -1, so this reads before the first window. On the PS2
     * g_TOAsciiFontCodeTable lies there, with a 0 at this place (003248F6), and nothing happens. */
    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget == 1) {
        if (g_TOBtlMenuWindowStack[g_BtlActionDepth].commandsDone >= g_TOBtlMenuWindowStack[g_BtlActionDepth].commandCount) {
            TOBtlFinishCommand();
            return 1;
        }
        commandId = BTL_COMMAND_DOUBLECAST_SECOND;
        memcpy(&g_TOBtlSavedTargetSelection, &toTarget, sizeof(toTarget));
        if (g_TOBtlTwoSelectMode == BTL_TWO_SELECT_COMMANDS) {
            u8 *textBase;
            BattleActionData *data = MsGetComData(g_TOBtlMenuWindowStack[g_BtlActionDepth].commandId, &textBase);
            D_00692040.mp = MsGetCommandMP(g_TOBtlMenuWindowStack[g_BtlActionDepth].owner, data);
        }
    }

    {
        int next;
        switch (commandId) {
        case BTL_OPEN_RIGHT_WINDOW:
            next = BTL_WINDOW_RIGHT;
            break;
        case BTL_OPEN_LEFT_WINDOW:
            next = BTL_WINDOW_LEFT;
            break;
        default:
            next = TOCheckBtlCommandUse(chr, commandId);
            if (next < 0) {
                return 0;
            }
            break;
        }

        if (next == BTL_NEXT_FINISH) {
            TOBtlFinishCommand();
            return 1;
        }

        if (g_BtlActionDepth >= 0) {
            g_TOBtlMenuWindowStack[g_BtlActionDepth].state = BTL_STATE_CLOSING;
            g_TOBtlMenuWindowStack[g_BtlActionDepth].selectedItems[g_TOBtlMenuWindowStack[g_BtlActionDepth].selectionIndex] = commandId;
        }
        g_BtlActionDepth++;
        memset(&g_TOBtlMenuWindowStack[g_BtlActionDepth], 0, sizeof(BattleMenuWindow));
        g_TOBtlMenuWindowStack[g_BtlActionDepth].selectedItems[0] = BTL_ITEM_NONE;
        g_TOBtlMenuWindowStack[g_BtlActionDepth].owner = chr;
        g_TOBtlMenuWindowStack[g_BtlActionDepth].commandId = commandId;
        if (g_BtlActionDepth == 0) {
            g_TOBtlMenuWindowStack[g_BtlActionDepth].commandsDone = 0;
            g_TOBtlMenuWindowStack[g_BtlActionDepth].commandCount = 1;
        } else {
            int previous = g_BtlActionDepth - 1;
            g_TOBtlMenuWindowStack[g_BtlActionDepth].commandCount = g_TOBtlMenuWindowStack[previous].commandCount;
            g_TOBtlMenuWindowStack[g_BtlActionDepth].commandsDone = g_TOBtlMenuWindowStack[previous].commandsDone;
        }
        g_TOBtlMenuWindowStack[g_BtlActionDepth].state = BTL_STATE_NEW;
        if (next < 0x81) {
            TOBtlSetCommand(g_BtlActionDepth, chr, commandId);
        }
        if (next == BTL_NEXT_TARGET) {
            TOBtlSetTarget(g_BtlActionDepth, chr, commandId);
        }
    }
    if (MsGetSaveConfigCursorSave() == 1
        && g_TOBtlCursorMemorySetFlags[g_TOBtlActiveChrIdx] == 1
        && !(g_TOBtlMenuWindowStack[1].commandId == BTL_OPEN_RIGHT_WINDOW
             || g_TOBtlMenuWindowStack[1].commandId == BTL_OPEN_LEFT_WINDOW)) {
        BattleMenuWindow *window = &g_TOBtlMenuWindowStack[g_BtlActionDepth];

        if (window->owner < BTL_CURSOR_SAVE_CHRS) {
            TOBtlSetDefaultCursorPos(window);
        }
    }
    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget == 1) {
        if (toTarget.aliveMask == 0xFFFFFFFFU && toTarget.groupMode == TARGET_MODE_SINGLE) {
            /* Bug of the original: i counts g_TOBtlAllyIds, but allyGroups leaves out the allies that cannot be chosen. Behind
             * such an ally, cursor and selectedMask are those of another one or of none. It happens when a battle script makes
             * a character unselectable, as Geosgaeno does with the one it holds, and an ally behind that one is to be revived. */
            for (i = 0; i < g_TOBtlAllyCount; i++) {
                if (MsGetChrStatDeath(g_TOBtlAllyIds[i]) == 1) {
                    toTarget.groupCount = toTarget.allyCount;
                    toTarget.selectedId = g_TOBtlAllyIds[i];
                    toTarget.activeGroups = toTarget.allyGroups;
                    toTarget.side = TARGET_SIDE_ALLIES;
                    toTarget.cursor = i;
                    toTarget.selectedMask = toTarget.allyGroups[i];
                    break;
                }
            }
        }
    }
    return 1;
}

int TOBtlSetPrevAction(void)
{
    BattleMenuWindow *window;
    BattleMenuWindow *previous;

    if (g_BtlActionDepth <= 0) {
        return 0;
    }
    window = &g_TOBtlMenuWindowStack[g_BtlActionDepth];
    window->state = BTL_STATE_LEFT;
    window->owner = g_TOBtlActiveChrIdx;
    window->selectedItems[0] = BTL_ITEM_NONE;
    if (window->commandId == BTL_COMMAND_MIX) {
        g_TOBtlTwoSelectMode = BTL_TWO_SELECT_NONE;
    }
    if (window->commandId == BTL_COMMAND_DOUBLECAST) {
        g_TOBtlTwoSelectMode = BTL_TWO_SELECT_NONE;
    }
    if (window->isTarget == 1) {
        int depth = g_BtlActionDepth - 1;
        window->commandsDone = g_TOBtlMenuWindowStack[depth].commandsDone;
    }
    g_BtlActionDepth--;
    previous = &g_TOBtlMenuWindowStack[g_BtlActionDepth];
    previous->state = BTL_STATE_INITIALIZE;
    if (previous->selectionIndex >= previous->selectionCount && previous->selectionIndex > 0) {
        previous->selectionIndex--;
    }
    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget == 1) {
        memcpy(&toTarget, &g_TOBtlSavedTargetSelection, sizeof(toTarget));
        D_00692040.mp = 0;
    }
    return 1;
}

void TOClearBtlActiveChr(int chr)
{
    g_TOBtlActiveChrMask = 0;
    memset(D_00690678, 0, 0x20);
    D_00690698 = 0;
}


void TOControlMsSetMenuCommand(void)
{
    int i;
    int actionCount;
    int commandCount;
    u32 targets;

    for (i = 0; i < 3; i++) {
        g_TOBtlPendingCommand.actions[i].commandIds[0] = BTL_ITEM_NONE;
        g_TOBtlPendingCommand.actions[i].commandIds[1] = BTL_ITEM_NONE;
        g_TOBtlPendingCommand.actions[i].targets = 0;
    }
    actionCount = 0;
    commandCount = 0;
    for (i = 0; i <= g_BtlActionDepth; i++) {
        BattleMenuWindow *window = &g_TOBtlMenuWindowStack[i];

        if (window->selectedItems[0] == BTL_OPEN_LEFT_WINDOW) {
            continue;
        }
        if (window->selectedItems[0] == BTL_OPEN_RIGHT_WINDOW) {
            continue;
        }
        if (window->isTarget == 0) {
            if (commandCount >= 2) {
                g_TOBtlPendingCommand.actions[actionCount].commandIds[0] = g_TOBtlPendingCommand.actions[actionCount].commandIds[1];
                commandCount--;
            }
            g_TOBtlPendingCommand.actions[actionCount].commandIds[commandCount] = window->selectedItems[0];
            commandCount++;
        } else {
            g_TOBtlPendingCommand.actions[actionCount].targets = window->targetMask;
            actionCount++;
            commandCount = 0;
        }
    }
    if (g_TOBtlTwoSelectMode == BTL_TWO_SELECT_ITEMS) {
        BattleMenuWindow *windows = g_TOBtlMenuWindowStack;
        g_TOBtlPendingCommand.actions[0].commandIds[0] = BTL_COMMAND_MIX;
        g_TOBtlPendingCommand.actions[0].commandIds[1] = windows[2].selectedItems[0];
        g_TOBtlPendingCommand.actions[1].commandIds[0] = windows[2].selectedItems[1];
        actionCount = 2;
    }
    if (actionCount == 0) {
        actionCount = 1;
    }
    g_TOBtlPendingCommand.id = g_TOBtlMenuWindowStack[0].owner;
    g_TOBtlPendingCommand.actionCount = actionCount;
    MsSetMenuCommand(&g_TOBtlPendingCommand);
    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget == 0) {
        targets = 1 << g_TOBtlMenuWindowStack[g_BtlActionDepth].owner;
    } else {
        targets = toTarget.selectedMask;
    }
    if (g_TOBtlPendingCommand.actions[0].commandIds[1] == BTL_ITEM_NONE) {
        TOBtlCtrlCtbWindow((s16)g_TOBtlPendingCommand.actions[0].commandIds[0], targets);
    } else {
        TOBtlCtrlCtbWindow((s16)g_TOBtlPendingCommand.actions[0].commandIds[1], targets);
    }
}

void TOBtlFinishCommand(void)
{
    TOControlMsSetMenuCommand();
    MsSetBtlCommand(&g_TOBtlPendingCommand, g_TOBtlGilInputAmount, 0);
    if (MsGetSaveConfigCursorSave() == 1 && g_TOBtlPendingCommand.id < BTL_CURSOR_SAVE_CHRS) {
        TOBtlMemoryCursorPos();
    }
    TOBtlCloseHelpWin();
    TOClearBtlActiveChr(g_TOBtlActiveChrIdx);
    TOSeqInitAllScene(SEQ_BANK_BATTLE);
    g_TOBtlActiveChrIdx = BTL_CHR_NONE;
}

void TOMakeClampedRect(U3Rect *rect, int x, int y, int w, int h)
{
    rect->x1 = x + w;
    rect->x0 = x;
    rect->y0 = y;
    rect->y1 = y + h;
    rect->x0 = (rect->x0 > MENU_SCREEN_W - 1) ? MENU_SCREEN_W - 1 : (rect->x0 >= 0) ? rect->x0 : 0;
    rect->y0 = (rect->y0 > MENU_SCREEN_H - 1) ? MENU_SCREEN_H - 1 : (rect->y0 >= 0) ? rect->y0 : 0;
    rect->x1 = (rect->x1 > MENU_SCREEN_W - 1) ? MENU_SCREEN_W - 1 : (rect->x1 >= 0) ? rect->x1 : 0;
    rect->y1 = (rect->y1 > MENU_SCREEN_H - 1) ? MENU_SCREEN_H - 1 : (rect->y1 >= 0) ? rect->y1 : 0;
}

void func_002156B0(s16 v)
{
    D_003249A8 = v;
}

void TOBtlSetStatusWinDisp(s8 disp)
{
    g_TOBtlStatusWinDisp = disp;
}

/* What a choice leads to: the submenu it opens (BTL_WINDOW_...) or BTL_NEXT_.... Negative: it cannot be used. */
int TOCheckBtlCommandUse(int owner, int item)
{
    struct { u8 *text; int count; } output;
    BattleActionData *command;
    int kind;
    if (item == BTL_OPEN_MAIN_WINDOW) {
        return BTL_WINDOW_MAIN;
    }
    if (item == BTL_ITEM_NONE) {
        return BTL_NEXT_NOT_USABLE;
    }
    command = MsGetComData(item, &output.text);
    if (MsGetCommandUse(owner, item) == 1) {
        return BTL_NEXT_LOCKED;
    }
    if (MsCheckUseCommand(owner, command, D_00692040.mp) == -1) {
        return BTL_NEXT_NOT_USABLE;
    }
    kind = command->menuFlags & COMMAND_MENU_KIND;
    if (kind == COMMAND_MENU_LIST || kind == COMMAND_MENU_LIST_ALWAYS) {
        TOGetSaveWindow(owner, command->submenu, &output.count);
        if (output.count == 0) {
            return kind != COMMAND_MENU_LIST ? BTL_NEXT_EMPTY : BTL_NEXT_HIDDEN;
        }
        return command->submenu;
    }
    if ((command->targeting >> TARGETING_CHOOSE) & 1) {
        return BTL_NEXT_TARGET;
    }
    return g_TOBtlTwoSelectMode == BTL_TWO_SELECT_ITEMS ? BTL_NEXT_TARGET : BTL_NEXT_FINISH;
}

int TOCheckBtlCommandTarget(int owner, int commandId)
{
    s32 mask;

    TOBtlInitTargetWork(owner, commandId);
    TOBtlMakeTargetListBit();
    TOBtlMakeTargetGroupBit();
    TOBtlMakeTargetChrStatusBit();
    TOBtlMakeTargetCommandBit();
    TOBtlMakeTargetTargetBit();
    if (g_TOBtlTwoSelectMode == BTL_TWO_SELECT_ITEMS) {
        toTarget.canSwitchSide = 0;
        toTarget.side = TARGET_SIDE_ALLIES;
        toTarget.groupCount = 1;
        toTarget.groupMode = TARGET_MODE_SIDE;
        toTarget.activeGroups = toTarget.allyGroups;
        mask = toTarget.participantMask & toTarget.cursorMask & toTarget.event0Mask;
        toTarget.allyCount = 1;
        toTarget.cursor = 0;
        toTarget.allyGroups[0] = mask;
        toTarget.selectedMask = mask;
        toTarget.selectedId = BTL_CHR_NONE;
    }
    return 1;
}

u16 *TOGetSaveWindow(int chr, int kind, s32 *out)
{
    s32 count = 0;
    u16 *items = MsGetSaveWindow(chr, kind, &count);

    switch (kind) {
    case BTL_WINDOW_ITEM:
    case BTL_WINDOW_ITEM_2:
    case BTL_WINDOW_PREPARE:
        *out = count;
        break;
    case BTL_WINDOW_EQUIPMENT:
    case BTL_WINDOW_EQUIPMENT_2:
        for (; count > 0 && items[count - 1] == BTL_ITEM_NONE; count--) {
        }
        *out = count;
        if (*out <= 0) {
            *out = 1;
        }
        break;
    default:
        for (; count > 0 && items[count - 1] == BTL_ITEM_NONE; count--) {
        }
        *out = count;
        break;
    }
    return items;
}

void TOBtlSetCommand(int depth, int chr, int commandId)
{
    BattleMenuWindow *window = &g_TOBtlMenuWindowStack[depth];

    window->isTarget = 0;
    switch (commandId) {
    case BTL_OPEN_MAIN_WINDOW:
        window->selectionIndex = 0;
        window->kind = BTL_WINDOW_MAIN;
        window->selectionCount = 1;
        break;
    case BTL_OPEN_RIGHT_WINDOW:
        window->kind = BTL_WINDOW_RIGHT;
        window->selectionCount = 1;
        window->selectionIndex = 0;
        break;
    case BTL_OPEN_LEFT_WINDOW:
        window->kind = BTL_WINDOW_LEFT;
        window->selectionCount = 1;
        window->selectionIndex = 0;
        break;
    default:
        {
            u8 *textBase;
            BattleActionData *command = MsGetComData(commandId, &textBase);

            g_TOBtlMenuWindowStack[depth].kind = command->submenu;
            g_TOBtlMenuWindowStack[depth].selectionIndex = 0;
            g_TOBtlMenuWindowStack[depth].selectionCount = 1;
            if (g_TOBtlMenuWindowStack[g_BtlActionDepth].commandId == BTL_COMMAND_MIX) {
                g_TOBtlTwoSelectMode = BTL_TWO_SELECT_ITEMS;
                g_TOBtlMenuWindowStack[g_BtlActionDepth].selectionCount = 2;
            }
            if (g_TOBtlMenuWindowStack[g_BtlActionDepth].commandId == BTL_COMMAND_DOUBLECAST) {
                g_TOBtlTwoSelectMode = BTL_TWO_SELECT_COMMANDS;
                g_TOBtlMenuWindowStack[g_BtlActionDepth].commandCount = 2;
            }
        }
        break;
    }
    {
        BattleMenuWindow *opened = &g_TOBtlMenuWindowStack[depth];
        TOBtlSetWindowItems(opened, opened->kind);
        TOBtlSetWindowLayout(opened);
        TOBtlSetCallback(opened);
    }
}

void TOBtlSetTarget(int depth, int chr, int commandId)
{
    BattleMenuWindow *window = &g_TOBtlMenuWindowStack[depth];

    window->isTarget = 1;
    TOCheckBtlCommandTarget(chr, commandId);
    window->cursor = toTarget.cursor;
    window->targetMask = toTarget.selectedMask;
    window->commandsDone++;
    TOBtlSetTargetCallback(window);
}

void TOBtlSetWindowItems(BattleMenuWindow *window, int kind)
{
    window->items = (s16 *)TOGetSaveWindow(window->owner, kind, &window->count);
    window->draw = TOBtlPadScrollNop;
}

void TOBtlScanCommandWH(BattleMenuWindow *window)
{
    s16 width;
    s16 height;
    s16 labelTextW;
    s16 labelTextH;
    u8 *textBase;
    s32 count;
    int colWidth;
    int maxW = 0;
    int i;

    for (i = 0; i < window->count; i++) {
        s16 commandId = window->items[i];
        BattleActionData *command;

        if (commandId == BTL_ITEM_NONE) {
            continue;
        }
        command = MsGetComData(commandId, &textBase);
        if ((command->menuFlags & COMMAND_MENU_KIND) == COMMAND_MENU_LIST) {
            TOGetSaveWindow(window->owner, command->submenu, &count);
            if (count == 0) {
                continue;
            }
        }
        _TOGetMessageWH(-1, textBase + command->name.parts[0].offset, &width, &height, 0, 0);
        if (maxW < width) {
            maxW = width;
        }
    }
    width = maxW;
    for (i = 0; i < window->nfields; i++) {
        u16 entry = window->fields[i];
        int param = entry & 0xFF;

        switch (entry >> 8) {
        case 3: /* no window has such a part */
            width += BTL_DIGIT_W;
            break;
        case BTL_FIELD_ITEM_COUNT:
        case BTL_FIELD_MP_COST:
            width += param * BTL_DIGIT_W;
            width += BTL_NUMBER_GAP;
            break;
        case BTL_FIELD_ICON:
        case BTL_FIELD_EQUIPMENT_ICON:
            width += BTL_ICON_W;
            break;
        case BTL_FIELD_LABEL: {
            u16 labelW;
            u16 oldWidth;

            /* The labels are counted with the field index too. Only the width of the last one is added.
               Without labels labelTextW is never set, but the only layout with this field has two.
               DEBT(ORDER): do while in an if, and two locals for the sum; with a for loop and one += 4 instructions off */
            i = 0;
            if (window->nlabels > 0) {
                do {
                    _TOGetMessageWH(-1, window->label[i], &labelTextW, &labelTextH, 0, 0);
                    labelW = labelTextW;
                } while (++i < window->nlabels);
            } else {
                labelW = labelTextW;
            }
            oldWidth = width;
            width = oldWidth + labelW;
            break;
        }
        case BTL_FIELD_HP:
        case BTL_FIELD_MP:
            width += param * BTL_DIGIT_W;
            break;
        case BTL_FIELD_NUMBER:
            width += param * BTL_DIGIT_W;
            break;
        }
    }
    colWidth = width;
    window->nameWidth = maxW;
    window->colWidth = colWidth;
    window->rowHeight = 18;
}

void TOBtlPadScrollDown(BattleMenuWindow *window);
void TOBtlPadScrollUp(BattleMenuWindow *window);

/* All four directions, but nothing while two are held. Left and right stop at the ends of the list. */
static inline void btlMoveCursor(BattleMenuWindow *window)
{
    if ((toPad.hold & (OP_PAD_UP | OP_PAD_LEFT)) != (OP_PAD_UP | OP_PAD_LEFT)
        && (toPad.hold & (OP_PAD_UP | OP_PAD_RIGHT)) != (OP_PAD_UP | OP_PAD_RIGHT)
        && (toPad.hold & (OP_PAD_DOWN | OP_PAD_LEFT)) != (OP_PAD_DOWN | OP_PAD_LEFT)
        && (toPad.hold & (OP_PAD_RIGHT | OP_PAD_DOWN)) != (OP_PAD_RIGHT | OP_PAD_DOWN)) {
        if (toPad.repeat == OP_PAD_UP) {
            window->cursor -= window->cols;
        }
        if (toPad.repeat == OP_PAD_DOWN) {
            window->cursor += window->cols;
        }
        if (toPad.repeat == OP_PAD_LEFT) {
            window->cursor--;
        }
        if (toPad.repeat == OP_PAD_RIGHT) {
            window->cursor++;
        }
        if (toPad.repeat == OP_PAD_UP || toPad.repeat == OP_PAD_DOWN) {
            btlWrapCursorRows(window);
        }
        if (toPad.repeat == OP_PAD_LEFT || toPad.repeat == OP_PAD_RIGHT) {
            if (window->cursor < 0) {
                window->cursor = 0;
            }
            if (window->cursor >= window->itemCount) {
                window->cursor = window->itemCount - 1;
            }
        }
    }
}

/* The page follows the cursor by one row; draw then moves it over when the window is drawn next. */
static inline void btlScrollToCursor(BattleMenuWindow *window)
{
    if (window->cursor < window->top) {
        window->top -= window->cols;
        window->draw = TOBtlPadScrollDown;
    }
    if (window->cursor >= window->top + window->rows * window->cols) {
        window->top += window->cols;
        window->draw = TOBtlPadScrollUp;
    }
}

void _TOBtlGetMainPad(BattleMenuWindow *window)
{
    s32 count;
    s16 previousCursor;

    if (g_TOBtlActiveChrMask == 0) {
        return;
    }
    if (window->draw != TOBtlPadScrollNop) {
        return;
    }

    if (toPad.trigger & OP_PAD_TRIANGLE) {
        int command = MsMenuGetChrSkipCommand(window->owner);
        if (command != 0) {
            btlSendSkipCommand(window, command);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
    }

    if (toPad.trigger & OP_PAD_L1) {
        if (MsGetSaveChrSummon(window->owner) != 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        if (TOBtlSetNextAction(window->owner, BTL_COMMAND_SWITCH) == 1) {
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
        return;
    }

    if (toPad.trigger & OP_PAD_LEFT) {
        if (MsCheckLeftWindow(window->owner) > 0) {
            TOBtlSetNextAction(window->owner, BTL_OPEN_LEFT_WINDOW);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
    }

    if (toPad.trigger & OP_PAD_RIGHT) {
        TOGetSaveWindow(window->owner, BTL_WINDOW_RIGHT, &count);
        if (count == 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        TOBtlSetNextAction(window->owner, BTL_OPEN_RIGHT_WINDOW);
        SndPlayClick(BTL_SE_CURSOR);
        return;
    }

    previousCursor = window->cursor;
    if (toPad.repeat & OP_PAD_UP) {
        window->cursor -= window->cols;
    }
    if (toPad.repeat & OP_PAD_DOWN) {
        window->cursor += window->cols;
    }
    btlWrapCursorRows(window);

    btlStoreSelection(window);

    if (toPad.trigger & OP_PAD_CROSS) {
        if (window->selectionIndex > 0) {
            btlStepBackSelection(window);
            MsSetUseItem(0);
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
        if (g_BtlActionDepth > 0) {
            TOBtlSetPrevAction();
            window->state++;
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
        return;
    }

    if (toPad.trigger & OP_PAD_CIRCLE) {
        if (TOCheckBtlCommandUse(window->owner, window->selectedItems[window->selectionIndex]) < 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        btlStoreSelection(window);
        window->selectionIndex++;
        if (window->selectionIndex < window->selectionCount) {
            MsSetUseItem(window->selectedItems[0]);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        if (TOBtlSetNextAction(window->owner, window->items[window->cursor]) == 1) {
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
        return;
    }

    btlScrollToCursor(window);
    if (window->rows * window->cols < window->itemCount) {
        /* count: the last possible top */
        count = ((window->itemCount + window->cols - 1) / window->cols - window->rows) * window->cols;
        window->top = (window->top > count) ? count : (window->top < 0 ? 0 : window->top);
    } else {
        window->top = 0;
    }

    if (window->cursor != previousCursor) {
        window->selectedItem = window->items[window->cursor];
        window->selectedRows[window->selectionIndex] = window->cursor;
        window->selectedItems[window->selectionIndex] = window->items[window->cursor];
        SndPlayClick(BTL_SE_CURSOR);
    }
}

void _TOBtlGetStdPad(BattleMenuWindow *window)
{
    s32 count;
    s16 previousCursor;

    if (g_TOBtlActiveChrMask == 0) {
        return;
    }
    if (window->draw != TOBtlPadScrollNop) {
        return;
    }

    if (g_BtlActionDepth == 0 && (toPad.trigger & OP_PAD_TRIANGLE)) {
        int command = MsMenuGetChrSkipCommand(window->owner);
        if (command != 0) {
            SndPlayClick(BTL_SE_CURSOR);
            btlSendSkipCommand(window, command);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
    }

    if (toPad.trigger & OP_PAD_L1) {
        if (g_BtlActionDepth != 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        if (MsGetSaveChrSummon(window->owner) != 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        if (TOBtlSetNextAction(window->owner, BTL_COMMAND_SWITCH) == 1) {
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
        return;
    }

    if (g_BtlActionDepth == 0) {
        if (toPad.trigger & OP_PAD_LEFT) {
            if (MsCheckLeftWindow(window->owner) > 0) {
                TOBtlSetNextAction(window->owner, BTL_OPEN_LEFT_WINDOW);
                SndPlayClick(BTL_SE_CURSOR);
                return;
            }
        }
        if (toPad.trigger & OP_PAD_RIGHT) {
            TOGetSaveWindow(window->owner, BTL_WINDOW_RIGHT, &count);
            if (count == 0) {
                SndPlayClick(BTL_SE_ERROR);
                return;
            }
            TOBtlSetNextAction(window->owner, BTL_OPEN_RIGHT_WINDOW);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
    }

    previousCursor = window->cursor;
    btlMoveCursor(window);

    btlStoreSelection(window);

    if (toPad.trigger & OP_PAD_CROSS) {
        if (window->selectionIndex > 0) {
            btlStepBackSelection(window);
            MsSetUseItem(0);
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
        if (g_BtlActionDepth > 0) {
            TOBtlSetPrevAction();
            window->state++;
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
        return;
    }

    if (toPad.trigger & OP_PAD_CIRCLE) {
        if (TOCheckBtlCommandUse(window->owner, window->selectedItems[window->selectionIndex]) < 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        btlStoreSelection(window);
        window->selectionIndex++;
        if (window->selectionIndex < window->selectionCount) {
            MsSetUseItem(window->selectedItems[0]);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        if (TOBtlSetNextAction(window->owner, window->items[window->cursor]) == 1) {
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
        return;
    }

    btlScrollToCursor(window);
    if (window->rows * window->cols < window->itemCount) {
        /* count: the last possible top */
        count = ((window->itemCount + window->cols - 1) / window->cols - window->rows) * window->cols;
        window->top = (window->top > count) ? count : (window->top < 0 ? 0 : window->top);
    } else {
        window->top = 0;
    }

    if (window->cursor != previousCursor) {
        window->selectedItem = window->items[window->cursor];
        window->selectedRows[window->selectionIndex] = window->cursor;
        window->selectedItems[window->selectionIndex] = window->items[window->cursor];
        SndPlayClick(BTL_SE_CURSOR);
    }
}

void _TOGetPadStatusPrepare(BattleMenuWindow *window)
{
    s16 previousCursor;

    if (g_TOBtlActiveChrMask == 0) {
        return;
    }
    if (window->draw != TOBtlPadScrollNop) {
        return;
    }

    if (toPad.trigger & OP_PAD_CROSS) {
        if (window->selectionIndex > 0) {
            btlStepBackSelection(window);
            MsSetUseItem(0);
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
        if (g_BtlActionDepth > 0) {
            TOBtlSetPrevAction();
            window->state++;
            SndPlayClick(BTL_SE_CANCEL);
            return;
        }
        return;
    }

    if (toPad.trigger & OP_PAD_CIRCLE) {
        if (TOCheckBtlCommandUse(window->owner, window->items[window->cursor]) < 0) {
            SndPlayClick(BTL_SE_ERROR);
            return;
        }
        btlStoreSelection(window);
        window->selectionIndex++;
        if (window->selectionIndex < window->selectionCount) {
            MsSetUseItem(window->selectedItems[0]);
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        if (TOBtlSetNextAction(window->owner, window->items[window->cursor]) == 1) {
            SndPlayClick(BTL_SE_CURSOR);
            return;
        }
        SndPlayClick(BTL_SE_ERROR);
        return;
    }

    if (toPad.trigger & OP_PAD_L1) {
        SndPlayClick(BTL_SE_ERROR);
        return;
    }

    previousCursor = window->cursor;
    btlMoveCursor(window);

    btlStoreSelection(window);

    btlScrollToCursor(window);
    btlClampTop(window);

    if (window->cursor != previousCursor) {
        window->selectedItem = window->items[window->cursor];
        SndPlayClick(BTL_SE_CURSOR);
    }
}

void func_00216EE8(void)
{
}

void func_00216EF0(void)
{
}

void _TOBtlDrawTargetCursor(void)
{
    s32 x;
    s32 y;
    int chr;

    for (chr = 0; chr < BTL_MON_END; chr++) {
        if ((toTarget.selectedMask >> chr) & 1) {
            MsGetChrTargetPos(chr, &x, &y);
            TOMkpSetEnvWindowSheet();
            if (chr < BTL_MON_TOP) {
                TOMakePktShapeCursor(MENU_CURSOR_PARTY, x, y);
            } else {
                TOMakePktShapeCursor(MENU_CURSOR_ENEMY, x, y);
            }
        }
    }
}
