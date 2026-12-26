/* tu_262 0x2362b8-0x237888: low; ~TOMenuDrawYesNoWindow (config/tu_map.tsv) */
/* Two shared windows of the menu. The first is a centered message box, with two answers to choose from or only a
 * text; its input is handled in menu_235C38.c. The second is the row of commands at the top of a menu screen: left
 * and right move the cursor, L1 and R1 change the character or aeon, and a second row can slide out beside the chosen
 * command. Item, aeon, Overdrive and shop screens use it. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_popup.h"
#include "ffx/op_pad.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_sound.h"
#include "ffx/menu_queue.h"
#include "ffx/message_text.h"

void TOMenuDrawYesNoWindow(Task *window)
{
    s16 w;
    s16 h;
    int textH;
    int iconDX = 0;
    int iconDY = 0;
    int choiceW = 0;
    int textDX;
    int textDY;
    int windowX;
    int windowY;
    int x;
    int y;

    TkVU1SyncPath();
    TOMenuOpenPktBuffTmp();
    _TOGetMessageWH(0, window->message, &w, &h, FONT_MODE_SHADOW, MESSAGE_SCAN_TEXT);
    textH = h;
    if (window->data.prompt.first != 0) {
        u16 firstW; /* DEBT(CAST): read back as s16 below; as an s16 like secondW 9 instructions off */
        s16 secondW;
        h += 0x30;
        firstW = TkMenuDraw1612WidthHeight(window->data.prompt.first, 0);
        secondW = TkMenuDraw1612WidthHeight(window->data.prompt.second, 0);
        choiceW = secondW;
        if (secondW < firstW) {
            choiceW = (s16)firstW;
        }
    }
    textDX = 8;
    textDY = 8;
    w += 0x10;
    h += 0x10;
    if (window->data.prompt.style != PROMPT_PLAIN) {
        w += 0x24;
        iconDX = 8;
        iconDY = 8;
        textDX = 0x2C;
        textDY = 0xD;
        h += 0xA;
        if (h < 0x1E) {
            h = 0x1E;
        }
    }
    windowX = (MENU_SCREEN_W - w) / 2;
    windowY = (MENU_SCREEN_H - h) / 2 + window->data.prompt.offsetY;
    TOMkpWindowPlain(windowX, windowY, w, h);
    x = windowX + iconDX;
    y = windowY + iconDY;
    if (window->data.prompt.style == PROMPT_ICON) {
        TOMkpShapeXY(MENU_SHAPE_NOTICE_A2, x, y);
    }
    if (window->data.prompt.style == PROMPT_SCENE) {
        TOSeqStartScene(SEQ_BANK_MENU, g_TOMenuYesNoSeqScene7);
        TOSeqSetScenePosByName(SEQ_BANK_MENU, g_TOMenuYesNoSeqScene7, windowX, windowY);
    }
    x = windowX + textDX;
    y = windowY + textDY;
    TOMkpBaseMesFontL(0, window->message, x, y);
    if (window->data.prompt.first != 0) {
        x = (MENU_SCREEN_W - choiceW) / 2;
        windowY = y + textH;
        y = windowY + 8;
        TOMkpBaseMesFontPlain(window->data.prompt.first, x, y);
        if (window->selection == ANSWER_YES) {
            TOMakePktShapeCursor(MENU_CURSOR_ARROW, x, y);
        }
        y = windowY + 0x1A;
        TOMkpBaseMesFontPlain(window->data.prompt.second, x, y);
        if (window->selection != ANSWER_YES) {
            TOMakePktShapeCursor(MENU_CURSOR_ARROW, x, y);
        }
    }
    TOMenuDrawKickTmp();
    TkVU1SyncPath();
}

int TOMenuYesNoWindowCanClose(Task *window) { return 1; }

Task *MenuSubCmd_OpenMain(u8 *text, u8 *first, u8 *second, int offsetY)
{
    Task *window = TkMenuMainAllocWindow();

    g_TOMenuYesNoWindow = window;
    window->onRegister = 0;
    window->check = 0;
    window->update = TOMenuCtrlYesNoWindow;
    window->draw = TOMenuDrawYesNoWindow;
    window->canClose = TOMenuYesNoWindowCanClose;
    window->itemCount = 2;
    window->selection = ANSWER_NO;
    window->requiredSelections = 1;
    window->extent = 2;
    window->playSound = 1;
    if (first != 0) {
        window->layer = 2;
    } else {
        window->layer = 3;
    }
    window->message = text;
    window->data.prompt.first = first;
    window->data.prompt.second = second;
    window->data.prompt.offsetY = offsetY;
    window->data.prompt.waitForInput = 1;
    window->data.prompt.style = PROMPT_ICON;
    TkMenuMainRegistWindow(window);
    return window;
}

Task *MenuSubCmd_OpenMainA(u8 *text, u8 *first, u8 *second, int offsetY)
{
    Task *window = TkMenuMainAllocWindow();

    g_TOMenuYesNoWindow = window;
    window->onRegister = 0;
    window->check = 0;
    window->update = TOMenuCtrlYesNoWindow;
    window->draw = TOMenuDrawYesNoWindow;
    window->canClose = TOMenuYesNoWindowCanClose;
    window->itemCount = 2;
    window->selection = ANSWER_NO;
    window->extent = 2;
    window->requiredSelections = 1;
    if (first != 0) {
        window->layer = 2;
    } else {
        window->layer = 3;
    }
    window->message = text;
    window->data.prompt.first = first;
    window->data.prompt.second = second;
    window->data.prompt.offsetY = offsetY;
    window->data.prompt.waitForInput = 0;
    window->data.prompt.style = PROMPT_ICON;
    TkMenuMainRegistWindow(window);
    return window;
}

Task *MenuSubCmd_OpenMainB(u8 *text, u8 *first, u8 *second, int offsetY)
{
    Task *window = TkMenuMainAllocWindow();

    g_TOMenuYesNoWindow = window;
    window->onRegister = 0;
    window->check = 0;
    window->update = TOMenuCtrlYesNoWindow;
    window->draw = TOMenuDrawYesNoWindow;
    window->canClose = TOMenuYesNoWindowCanClose;
    window->itemCount = 2;
    window->selection = ANSWER_NO;
    window->requiredSelections = 1;
    window->extent = 2;
    window->playSound = 1;
    if (first != 0) {
        window->layer = 2;
    } else {
        window->layer = 3;
    }
    window->message = text;
    window->data.prompt.first = first;
    window->data.prompt.second = second;
    window->data.prompt.offsetY = offsetY;
    window->data.prompt.waitForInput = 1;
    window->data.prompt.style = PROMPT_SCENE;
    TkMenuMainRegistWindow(window);
    return window;
}

Task *MenuSubCmd_OpenMainC(u8 *text, u8 *first, u8 *second, int offsetY)
{
    Task *window = TkMenuMainAllocWindow();

    g_TOMenuYesNoWindow = window;
    window->onRegister = 0;
    window->check = 0;
    window->update = TOMenuCtrlYesNoWindow;
    window->draw = TOMenuDrawYesNoWindow;
    window->canClose = TOMenuYesNoWindowCanClose;
    window->itemCount = 2;
    window->selection = ANSWER_NO;
    window->requiredSelections = 1;
    window->extent = 2;
    window->playSound = 1;
    if (first != 0) {
        window->layer = 2;
    } else {
        window->layer = 3;
    }
    window->message = text;
    window->data.prompt.first = first;
    window->data.prompt.second = second;
    window->data.prompt.offsetY = offsetY;
    window->data.prompt.waitForInput = 0;
    window->data.prompt.style = PROMPT_SCENE;
    TkMenuMainRegistWindow(window);
    return window;
}

void TOMenuCloseYesNoWindow(void)
{
    if (g_TOMenuYesNoWindow != 0) {
        if (g_TOMenuYesNoWindow->data.prompt.style == PROMPT_SCENE) {
            TOSeqStopScene(SEQ_BANK_MENU, g_TOMenuYesNoSeqScene7);
        }
        g_TOMenuYesNoWindow->closeRequested = 1;
        g_TOMenuYesNoWindow = 0;
    }
}

Task *TkMenuOpenSubCmdWindow(u8 *text, u8 *first, u8 *second) { return MenuSubCmd_OpenMain(text, first, second, 0); }

Task *MenuSubCmd_OpenA(u8 *text, u8 *first, u8 *second) { return MenuSubCmd_OpenMainA(text, first, second, 0); }

Task *MenuSubCmd_OpenB(u8 *text, u8 *first, u8 *second) { return MenuSubCmd_OpenMainB(text, first, second, 0); }

Task *MenuSubCmd_OpenC(u8 *text, u8 *first, u8 *second) { return MenuSubCmd_OpenMainC(text, first, second, 0); }

Task *TkMenuOpenSubCmdWindow2(u8 *text, u8 *first, u8 *second, int offsetY) { return MenuSubCmd_OpenMain(text, first, second, offsetY); }

Task *TOMenuGetYesNoWindow(void) {
    return g_TOMenuYesNoWindow;
}

/* Steps of MenuSubCmd_FlipWindowCtrl */
enum {
    SUBCMD_OPEN, SUBCMD_AGAIN,
    SUBCMD_PAUSE_1, SUBCMD_PAUSE_2, SUBCMD_PAUSE_3, /* a frame each */
    SUBCMD_CHOOSE,
    SUBCMD_ANSWER, SUBCMD_ANSWERED,
    SUBCMD_CANCEL, SUBCMD_CANCEL_1, SUBCMD_CANCEL_2, SUBCMD_CANCELLED,
    SUBCMD_STEP_12, SUBCMD_STEP_13, /* nothing sets them */
    SUBCMD_UNUSED_1, SUBCMD_UNUSED_2, SUBCMD_UNUSED_3 /* nothing sets the first of them */
};

/* Place and width of the row, and the space between and around its commands */
enum { SUBCMD_X = 0x11, SUBCMD_Y = 0x25, SUBCMD_WIDTH = 0x17D, SUBCMD_WIDTH_MAX = 0x1F0 };
enum { SUBCMD_GAP_MIN = 0x20, SUBCMD_GAP_MAX = 0x80 };
/* Folded to the chosen command the row shows its text and _END at both sides. Unfolded the first command begins at _LABEL_X, with as
 * much space after the last. */
enum { SUBCMD_END = 0xC, SUBCMD_LABEL_X = 0x30, SUBCMD_LABEL_Y = 2, SUBCMD_MARGINS = 2 * SUBCMD_LABEL_X };
enum { SUBCMD_ENTRY = 15 }; /* the bar at the chosen command, element of g_TOWindowEntries */

/* Index the non-leading fields in words so EE GCC adds the field offset
 * before scaling the index, as in the original list renderer. */
#define CHOICE_HELP(window, index) ((window)->data.list.choices.words[(index) * MENU_CHOICE_STRIDE + MENU_CHOICE_HELP].text)
#define CHOICE_WIDTH(window, index) ((window)->data.list.choices.words[(index) * MENU_CHOICE_STRIDE + MENU_CHOICE_WIDTH].width)

int TkMenuRefreshSubCmdHelp(void)
{
    Task *window = g_TkMenuSubCmdWindow0;

    if (window != 0) {
        TkMenuSetHelpMessage(CHOICE_HELP(window, window->selection));
    }
    NO_RESULT;
}

void MenuSubCmd_FlipWindowCtrl(Task *window)
{
    s32 *statePtr;
    u16 hold;
    u16 repeat;
    u16 trigger;
    int state;
    int accepted;

    hold = TOMenuGetControlPad();
    repeat = TOMenuGetControlPadRep();
    trigger = TOMenuGetControlPadTrg();
    window->transition += window->transitionStep;
    if (window->transition > MENU_RATIO_ONE) {
        window->transition = MENU_RATIO_ONE;
    }
    if (window->transition < 0) {
        window->transition = 0;
    }
    state = window->state;
    statePtr = &window->state;
again:
    {
        switch (state) {
        case SUBCMD_OPEN:
            TkMenuSetHelpMessage(CHOICE_HELP(window, window->selection));
            *statePtr = SUBCMD_PAUSE_1;
            break;
        case SUBCMD_AGAIN:
            TkMenuSetHelpMessage(CHOICE_HELP(window, window->selection));
            *statePtr = SUBCMD_PAUSE_1;
            break;
        case SUBCMD_PAUSE_1:
            *statePtr = SUBCMD_PAUSE_2;
            break;
        case SUBCMD_PAUSE_2:
            *statePtr = SUBCMD_CHOOSE;
            break;
        case SUBCMD_PAUSE_3:
            *statePtr = SUBCMD_CHOOSE;
            break;
        case SUBCMD_CHOOSE:
            if (window->transition != MENU_RATIO_ONE) {
                return;
            }
            if (trigger & OP_PAD_CIRCLE) {
                if (window->check != 0) {
                    accepted = window->check(window, window->selection, window->selectionStep);
                } else {
                    accepted = 1;
                }
                if (accepted != 0) {
                    PLAY_SE(MENU_SE_CURSOR);
                    *statePtr = SUBCMD_ANSWER;
                    break;
                }
                SndSepPlaySimple(MENU_SE_ERROR);
                return;
            } else if (trigger & OP_PAD_CROSS) {
                PLAY_SE(MENU_SE_CANCEL);
                *statePtr = SUBCMD_CANCEL;
                break;
            } else if (window->itemCount >= 2) {
                if (repeat & OP_PAD_LEFT) {
                    PLAY_SE(MENU_SE_CURSOR);
                    window->selection -= 1;
                    if (window->selection < 0) {
                        window->selection = window->itemCount - 1;
                    }
                    TkMenuSetHelpMessage(CHOICE_HELP(window, window->selection));
                    return;
                } else if (repeat & OP_PAD_RIGHT) {
                    PLAY_SE(MENU_SE_CURSOR);
                    window->selection += 1;
                    if (window->selection >= window->itemCount) {
                        window->selection = 0;
                    }
                    TkMenuSetHelpMessage(CHOICE_HELP(window, window->selection));
                    return;
                }
            }
            if (window->switchMode == SUBCMD_SWITCH_PLAYER) {
                if (TkMenuGetPlayerListMax() < 2) {
                    return;
                }
                if (TkMenuGetPlayerSwitchEnabled() == 0) {
                    break;
                }
                if ((repeat & OP_PAD_L1) && hold == OP_PAD_L1) {
                    PLAY_SE(MENU_SE_CANCEL);
                    TkMenuSetPrevPlayer();
                    return;
                } else if ((repeat & OP_PAD_R1) && hold == OP_PAD_R1) {
                    PLAY_SE(MENU_SE_CANCEL);
                    TkMenuSetNextPlayer();
                    return;
                }
            } else if (window->switchMode == SUBCMD_SWITCH_SUMMON) {
                if (TkMenuGetSummonListMax() < 2) {
                    return;
                }
                if (TkMenuGetPlayerSwitchEnabled() == 0) {
                    break;
                }
                if ((repeat & OP_PAD_L1) && hold == OP_PAD_L1) {
                    PLAY_SE(MENU_SE_CANCEL);
                    TkMenuSetPrevSummon();
                    return;
                } else if ((repeat & OP_PAD_R1) && hold == OP_PAD_R1) {
                    PLAY_SE(MENU_SE_CANCEL);
                    TkMenuSetNextSummon();
                    return;
                }
            }
            break;
        case SUBCMD_ANSWER:
            window->selectionStep = 1;
            window->results[0] = window->selection;
            *statePtr = SUBCMD_ANSWERED;
            break;
        case SUBCMD_CANCEL:
            window->selectionStep = -1;
            *statePtr = SUBCMD_CANCEL_1;
        case SUBCMD_CANCEL_1:
            state = SUBCMD_CANCEL_2;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        case SUBCMD_CANCEL_2:
            *statePtr = SUBCMD_CANCELLED;
            break;
        case SUBCMD_UNUSED_1:
            *statePtr = SUBCMD_UNUSED_2;
            break;
        case SUBCMD_UNUSED_2:
            *statePtr = SUBCMD_UNUSED_3;
            break;
        case SUBCMD_UNUSED_3:
            *statePtr = SUBCMD_PAUSE_3;
            break;
        case SUBCMD_ANSWERED:
        case SUBCMD_CANCELLED:
        case SUBCMD_STEP_12:
        case SUBCMD_STEP_13:
        default:
            break;
        }
    }
}

void MenuSubCmd_DrawRow(Task *window)
{
    int spacing;
    int last;
    int windowX;
    int windowY;
    int open;
    int startX;
    int x;
    int barW;
    int clipX;
    int clipW;
    int y;
    int skipped;
    int i;

    TkVU1SyncPath();
    TOMenuOpenPktBuffTmp();
    windowX = window->x;
    windowY = window->y;
    spacing = window->choiceSpacing;
    open = window->transition;
    skipped = 0;
    barW = (window->width * open + (CHOICE_WIDTH(window, window->selection) + 2 * SUBCMD_END) * (MENU_RATIO_ONE - open)) / MENU_RATIO_ONE;
    last = window->itemCount - 1;
    for (i = 0; i < window->selection; i++) {
        skipped += CHOICE_WIDTH(window, i) + spacing;
    }
    clipW = barW - 2 * SUBCMD_END;
    clipX = windowX + SUBCMD_END;
    y = windowY + SUBCMD_LABEL_Y;
    startX = (windowX * open + (windowX - skipped - (SUBCMD_LABEL_X - SUBCMD_END)) * (MENU_RATIO_ONE - open)) / MENU_RATIO_ONE;
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    if (window->data.list.hidePlate != 1) {
        TOMkpShapePair(MENU_SHAPE_PLACE_PLATE_A2, MENU_SHAPE_PLACE_PLATE_BAR_A2, windowX, windowY, window->width, 0x80101010, 0x80101010);
    }
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    x = startX + SUBCMD_LABEL_X;
    for (i = 0; i <= last; i++) {
        int w;
        u8 *label;
        int enabled;
        int clut;

        w = CHOICE_WIDTH(window, i);
        label = window->data.list.choices.records[i].label;
        if (window->check != 0) {
            enabled = window->check(window, i, 0);
        } else {
            enabled = 1;
        }
        clut = (enabled == 0);
        TODrawScissorXYWH(clipX, 0, clipW, MENU_SCREEN_H - 1);
        TOMkpBaseMesFont(label, x, y, clut);
        /* EE_PROTO in this file: the original probably had no prototype here: the code keeps $v0 free for an int result. */
        EE_PROTO(int (*)(int, int, int, int), TODrawScissorXYWH)(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
        if (i == window->selection) {
            if (window->selectionStep <= 0) {
                TOMakePktShapeCursor(MENU_CURSOR_ARROW, x, y);
                TOClearEntry(window->data.list.cursorOffset + SUBCMD_ENTRY);
            } else {
                int labelW = TkMn2StringWidth(label);
                TOMoveEntry(window->data.list.cursorOffset + SUBCMD_ENTRY, x, y, labelW);
                TOMenuSet(window->data.list.cursorOffset + SUBCMD_ENTRY, 1);
                TOMkpWindowEntryBar(window->data.list.cursorOffset + SUBCMD_ENTRY);
            }
        }
        x += w + spacing;
    }
    TOMenuDrawKickTmp();
    TkVU1SyncPath();
}

void MenuSubCmd_DrawItems(Task *window)
{
    Task *parent;
    int last;
    int spacing;
    int x;
    int y;
    int i;

    TkVU1SyncPath();
    TOMenuOpenPktBuffTmp();
    parent = g_TkMenuSubCmdWindow0;
    last = window->itemCount - 1;
    spacing = window->choiceSpacing;
    y = parent->y + SUBCMD_LABEL_Y;
    x = parent->x + (parent->width * parent->transition + (CHOICE_WIDTH(parent, parent->selection) + 2 * SUBCMD_END) * (MENU_RATIO_ONE - parent->transition)) / MENU_RATIO_ONE + SUBCMD_LABEL_X;
    for (i = 0; i <= last; i++) {
        int w;
        u8 *label;
        int enabled;

        TODrawScissorXYWH(window->x, 0, window->width, MENU_SCREEN_H - 1);
        w = CHOICE_WIDTH(window, i);
        label = window->data.list.choices.records[i].label;
        if (window->check != 0) {
            enabled = window->check(window, i, 0);
        } else {
            enabled = 1;
        }
        TOMkpBaseMesFont(label, x, y, enabled == 0);
        EE_PROTO(int (*)(int, int, int, int), TODrawScissorXYWH)(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
        if (i == window->selection) {
            if (window->selectionStep <= 0) {
                if (window->transition == MENU_RATIO_ONE) {
                    TOMakePktShapeCursor(MENU_CURSOR_ARROW, x, y);
                    TOClearEntry(window->data.list.cursorOffset + SUBCMD_ENTRY);
                }
            } else {
                int labelW = TkMn2StringWidth(label);
                TOMoveEntry(window->data.list.cursorOffset + SUBCMD_ENTRY, x, y, labelW);
                TOMenuSet(window->data.list.cursorOffset + SUBCMD_ENTRY, 1);
                TOMkpWindowEntryBar(window->data.list.cursorOffset + SUBCMD_ENTRY);
            }
        }
        x += w + spacing;
    }
    TOMenuDrawKickTmp();
    TkVU1SyncPath();
}

void MenuSubCmd_WindowInitNop(Task *window) {
}

int MenuSubCmd_SetBrush(Task *window) {
    TOMenuSet(window->data.list.cursorOffset + SUBCMD_ENTRY, 0);
    return 1;
}

int MenuSubCmd_CursorAtTop(Task *window) { return window->transition < 1; }

Task *TkMenuOpenSubCmdWindowMain(MenuSelectionCheck check, u8 **labels, u8 **help, s32 count, s32 width, s32 mode)
{
    Task *window;
    s32 i;
    s32 total;
    s32 gaps;

    total = 0;
    window = TkMenuMainAllocWindow();
    window->onRegister = MenuSubCmd_WindowInitNop;
    window->update = MenuSubCmd_FlipWindowCtrl;
    window->draw = MenuSubCmd_DrawRow;
    window->canClose = MenuSubCmd_SetBrush;
    window->check = check;
    window->width = width;
    window->transition = MENU_RATIO_ONE;
    window->layer = 2;
    window->group = 3;
    window->switchMode = mode;
    window->itemCount = count;
    window->selection = 0;
    window->requiredSelections = 1;
    window->playSound = 1;
    window->transitionStep = 0;

    for (i = 0; i < count; i++) {
        u8 *label = *labels++;
        u8 *helpText = *help++;
        s32 labelW = TkMn2StringWidth(label);
        total += labelW;
        window->data.list.choices.records[i].label = label;
        CHOICE_HELP(window, i) = helpText;
        CHOICE_WIDTH(window, i) = labelW;
    }

    window->data.list.cursorOffset = 0;
    window->extent = total;
    gaps = (count - 1) * SUBCMD_GAP_MIN + SUBCMD_MARGINS;
    if (window->width < total + gaps) {
        window->width = total + gaps;
        if (window->width > SUBCMD_WIDTH_MAX) {
            window->width = SUBCMD_WIDTH_MAX;
        }
    }

    if (count >= 2) {
        int used = total + SUBCMD_MARGINS;

        window->choiceSpacing = (window->width - used) / (count - 1);
        window->choiceSpacing = window->choiceSpacing < SUBCMD_GAP_MIN ? SUBCMD_GAP_MIN : window->choiceSpacing > SUBCMD_GAP_MAX ? SUBCMD_GAP_MAX : window->choiceSpacing;
    } else {
        window->choiceSpacing = 0;
    }
    TkMenuMainRegistWindow(window);
    return window;
}

void TkMenuOpenSubCmdWindowStdWidth(MenuSelectionCheck check, u8 **labels, u8 **help, int count, int mode)
{
    g_TkMenuSubCmdWindow0 = TkMenuOpenSubCmdWindowMain(check, labels, help, count, SUBCMD_WIDTH, mode);
    g_TkMenuSubCmdWindow0->x = SUBCMD_X;
    g_TkMenuSubCmdWindow0->y = SUBCMD_Y;
}

Task *TkMenuOpenSubCmdWindowRect(MenuSelectionCheck check, u8 **labels, u8 **help, int count, int mode, int width)
{
    g_TkMenuSubCmdWindow0 = TkMenuOpenSubCmdWindowMain(check, labels, help, count, width, mode);
    g_TkMenuSubCmdWindow0->x = SUBCMD_X;
    g_TkMenuSubCmdWindow0->y = SUBCMD_Y;
    return g_TkMenuSubCmdWindow0;
}

void MenuSubCmd_CenterX(Task *window) { window->x = (MENU_SCREEN_W - window->width) / 2; }

void MenuSubCmd_CenterOpen(void) {
    if (g_TkMenuSubCmdWindow0) {
        MenuSubCmd_CenterX(g_TkMenuSubCmdWindow0);
    }
}

Task *TkMenuOpenSubCmdWindowBeside(MenuSelectionCheck check, u8 **labels, u8 **help, int count, int mode)
{
    int width = SUBCMD_WIDTH - 2 * SUBCMD_END;
    int x;

    if (g_TkMenuSubCmdWindow0 != 0) {
        width = g_TkMenuSubCmdWindow0->width;
        width -= 2 * SUBCMD_END;
        width -= CHOICE_WIDTH(g_TkMenuSubCmdWindow0, g_TkMenuSubCmdWindow0->selection);
    }
    g_TkMenuSubCmdWindow1 = TkMenuOpenSubCmdWindowMain(check, labels, help, count, width, mode);
    g_TkMenuSubCmdWindow1->transition = 0;
    g_TkMenuSubCmdWindow1->layer = 3;
    g_TkMenuSubCmdWindow1->owner = 0;
    g_TkMenuSubCmdWindow1->canClose = MenuSubCmd_CursorAtTop;
    g_TkMenuSubCmdWindow1->draw = MenuSubCmd_DrawItems;
    if (g_TkMenuSubCmdWindow0 != 0) {
        x = g_TkMenuSubCmdWindow0->x + g_TkMenuSubCmdWindow0->width - g_TkMenuSubCmdWindow1->width;
    } else {
        x = SUBCMD_LABEL_X;
    }
    g_TkMenuSubCmdWindow1->data.list.hidePlate = 1;
    g_TkMenuSubCmdWindow1->x = x;
    g_TkMenuSubCmdWindow1->y = SUBCMD_Y;
    g_TkMenuSubCmdWindow1->data.list.cursorOffset = -1;
    return g_TkMenuSubCmdWindow1;
}

void TkMenuSetSubCmdWindowCursor(int index) {
    if (g_TkMenuSubCmdWindow0) {
        g_TkMenuSubCmdWindow0->selectionStep = 1;
        g_TkMenuSubCmdWindow0->results[0] = index;
        g_TkMenuSubCmdWindow0->selection = index;
        g_TkMenuSubCmdWindow0->state = SUBCMD_ANSWER;
    }
}

void TkMenuRestartSubCmdWindow2(void) {
    if (g_TkMenuSubCmdWindow0) {
        g_TkMenuSubCmdWindow0->selectionStep = 0;
        g_TkMenuSubCmdWindow0->state = SUBCMD_AGAIN;
    }
}

void TkMenuRestartSubCmdWindow1(void) {
    if (g_TkMenuSubCmdWindow1) {
        g_TkMenuSubCmdWindow1->selectionStep = 0;
        g_TkMenuSubCmdWindow1->state = SUBCMD_AGAIN;
    }
}

void TkMenuCloseSubCmdWindow(void) {
    if (g_TkMenuSubCmdWindow0) {
        g_TkMenuSubCmdWindow0->closeRequested = 1;
        g_TkMenuSubCmdWindow0 = 0;
    }
}

void TkMenuCloseSubCmdWindow1(void) {
    if (g_TkMenuSubCmdWindow1) {
        g_TkMenuSubCmdWindow1->closeRequested = 1;
        g_TkMenuSubCmdWindow1 = 0;
    }
}

int MenuSubCmd_SetValue(int step) {
    if (g_TkMenuSubCmdWindow0) {
        g_TkMenuSubCmdWindow0->transitionStep = step;
    }
    NO_RESULT;
}

int MenuSubCmd_SetValue2(int step) {
    if (g_TkMenuSubCmdWindow1) {
        g_TkMenuSubCmdWindow1->transitionStep = step;
    }
    NO_RESULT;
}
