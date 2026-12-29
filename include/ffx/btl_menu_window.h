#ifndef FFX_BTL_MENU_WINDOW_H
#define FFX_BTL_MENU_WINDOW_H

/* Battle command windows: numbers, and the steps that the pad functions have in common: _TOBtlGetMainPad, _TOBtlGetStdPad,
 * _TOGetPadStatusPrepare (to_btl_menu.c), _TOBtlGetLeftPad and _TOBtlGetRightPad (to_btl_command.c).
 * How they were divided in the original is not known, only that the text is the same. */

#include "ffx/battle_menu_ext.h"
#include "ffx/battle_ids.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_track.h"

#if defined(FFX_MSG_LEGACY) || defined(FFX_TARGET_JP_INTL)
enum { BTL_COMMAND_MESSAGE_ID = 0 };
#else
enum { BTL_COMMAND_MESSAGE_ID = -1 };
#endif

/* The submenu byte on a command selects a list, callbacks and layout.
 * PAL command rows 0x3113..0x3116 and 0x3119..0x311d identify the five
 * command lists. MsGetSaveWindow supplies the other lists. */
enum {
    BTL_WINDOW_MAIN = 0,
    BTL_WINDOW_BLACK_MAGIC = 1, BTL_WINDOW_WHITE_MAGIC = 2,
    BTL_WINDOW_SKILL = 3, BTL_WINDOW_OVERDRIVE = 4,
    BTL_WINDOW_SUMMON = 5,
    BTL_WINDOW_ITEM = 6, BTL_WINDOW_ITEM_2 = 17, /* Item and Use */
    BTL_WINDOW_EQUIPMENT = 7, BTL_WINDOW_EQUIPMENT_2 = 15, /* weapon and armor */
    BTL_WINDOW_CHANGE = 10,
    BTL_WINDOW_LEFT = 12, BTL_WINDOW_RIGHT = 13,
    BTL_WINDOW_SPECIAL = 14,
    BTL_WINDOW_PREPARE = 20,
    BTL_WINDOW_ALLIES = 9, BTL_WINDOW_ENEMIES = 11, BTL_WINDOW_STATUS = 18, /* only lists: the targets and the rows of the status window */
    BTL_WINDOW_GIL = 21, BTL_WINDOW_GIL_2 = 22 /* Spare Change or Bribe, and Pay */
};

/* MsCheckLeftWindow can offer both an event command and an overdrive. */
enum { BTL_LEFT_EVENT = 1, BTL_LEFT_OVERDRIVE = 2 };

enum { BTL_SIDE_ALLY = 0, BTL_SIDE_ENEMY = 1 };
enum { BTL_TARGET_COUNT = BTL_MON_TOP + BTL_MON_COUNT };

/* Allied and enemy Overdrive gauges grow in pixels per frame. */
enum { BTL_GAUGE_FILL_STEP = 6 };

/* Menu text follows the same order as the two status bitfields and the
 * intervening turn counters. Libra uses the same IDs for immunities. */
enum {
    BTL_STATUS_TEXT_FIRST = 0x1006,
    BTL_STATUS_TEXT_TIMED = 0x1012,
    BTL_STATUS_TEXT_SECOND = 0x1020
};

/* Cursor memory is per player, with ten saved steps and up to four choices
 * per step. The live window stack only holds eight steps. */
enum {
    BTL_WINDOW_STACK_DEPTH = 8,
    BTL_WINDOW_SELECTIONS = 4
};

/* TOControlBtlWindow advances the stack one state per frame. A callback
 * can finish immediately by skipping the delay before close. */
enum BattleWindowState {
    BTL_WIN_INACTIVE = 0,
    BTL_WIN_WAIT_INIT = 1,
    BTL_WIN_INIT = 2,
    BTL_WIN_OPEN = 3,
    BTL_WIN_UPDATE = 4,
    BTL_WIN_WAIT_CLOSE = 5,
    BTL_WIN_CLOSE = 6
};

/* TOCheckBtlCommandUse also returns submenu IDs when a selection opens a list. */
enum {
    BTL_CHOICE_HIDDEN = -4,
    BTL_CHOICE_EMPTY = -3,
    BTL_CHOICE_UNAVAILABLE = -2,
    BTL_CHOICE_DISABLED = -1,
    BTL_CHOICE_TARGET = 0xfe,
    BTL_CHOICE_FINISH = 0xff
};

enum {
    BTL_MENU_ROW_PITCH = 20,
    BTL_MENU_COLUMN_GAP = 16,
    BTL_MENU_ICON_WIDTH = 20,
    BTL_MENU_DIGIT_WIDTH = 12
};

/* Number of a character in battle, if there is none. The enemies go from BTL_MON_TOP to BTL_MON_END. */
enum { BTL_CHR_NONE = 0xFF };

/* Names of the states, MsMenuGetText(1, ...): first number of each, a bit number or BattleTimedStatus is added */
enum { BTL_TEXT_STATUS = 0x1006, BTL_TEXT_TIMED_STATUS = 0x1012, BTL_TEXT_STATUS2 = 0x1020 };
/* The same group: stands in place of an ability that a weapon or armor has room for */
enum { BTL_TEXT_EMPTY_SLOT = 0x1005 };
/* Help texts of the overdrive windows, MsGetRomBtlText */
enum {
    BTL_TEXT_TIDUS_LIMIT = 0x3010, BTL_TEXT_AURON_LIMIT = 0x3011, BTL_TEXT_LULU_LIMIT = 0x3012, BTL_TEXT_WAKKA_LIMIT = 0x3013
};

/* BattleMenuWindow.state, TOControlBtlWindow */
enum {
    BTL_STATE_FREE = 0,
    BTL_STATE_NEW = 1,        /* one frame, then on to the next state */
    BTL_STATE_INITIALIZE = 2, /* also a window that is open again after a step back */
    BTL_STATE_OPENING = 3,
    BTL_STATE_OPEN = 4,
    BTL_STATE_LEFT = 5,       /* closed by a step back: one frame, then on to the next state */
    BTL_STATE_CLOSING = 6
};

/* An empty place in a list of commands or items, or in a finished command */
enum { BTL_ITEM_NONE = 0xFF };

/* Commands that the pad functions and the window stack treat on their own */
enum {
    BTL_COMMAND_DOUBLECAST = 0x3029,
    /* Passed on after every choice of a target. TOBtlSetNextAction uses it only if another command follows, that is for
     * the list of the second spell. */
    BTL_COMMAND_DOUBLECAST_SECOND = 0x3115,
    BTL_COMMAND_MIX = 0x311E
};

/* g_TOBtlTwoSelectMode */
enum {
    BTL_TWO_SELECT_NONE = 0,
    BTL_TWO_SELECT_ITEMS = 0x100,     /* Mix: two items in one window */
    BTL_TWO_SELECT_COMMANDS = 0x10000 /* Doublecast: two commands, each with its target */
};

/* What TOCheckBtlCommandUse returns: BTL_WINDOW_... for a command that opens a submenu, or one of these */
enum {
    BTL_NEXT_TARGET = 0xFE,
    BTL_NEXT_FINISH = 0xFF,
    BTL_NEXT_LOCKED = -1,     /* MsGetCommandUse */
    BTL_NEXT_NOT_USABLE = -2, /* an empty place, or what MsCheckUseCommand refuses: MP, overdrive, curse, silence */
    BTL_NEXT_EMPTY = -3,      /* nothing in the submenu */
    BTL_NEXT_HIDDEN = -4      /* the same, and the command is not shown */
};

/* Sizes in the lists, in pixels */
enum {
    BTL_ROW_H = 20, BTL_COLUMN_GAP = 16,
    BTL_DIGIT_W = 12, BTL_ICON_W = 20,
    BTL_NUMBER_GAP = 5 /* before the number of items or the MP */
};

/* Numbers for TOBtlSetNextAction that are no commands but open a window */
enum {
    BTL_OPEN_MAIN_WINDOW = 0xFE, BTL_OPEN_RIGHT_WINDOW = 0xFFFE, BTL_OPEN_LEFT_WINDOW = 0xFFFF
};

/* Parts of a row (window->fields), from left to right: the kind in the high byte, the number of digits in the low byte */
enum {
    BTL_FIELD_ICON = 1, BTL_FIELD_ITEM_COUNT = 2, BTL_FIELD_MP_COST = 4, BTL_FIELD_HP = 5, BTL_FIELD_MP = 6,
    BTL_FIELD_EQUIPMENT_ICON = 7, BTL_FIELD_NAME = 16, BTL_FIELD_LABEL = 17, BTL_FIELD_NUMBER = 18
};
#define BTL_FIELD(kind, digits) ((kind) << 8 | (digits))

HOST_ONLY(void TOSeqInitAllScene(int bank);) /* one of the units calls it without a prototype */

/* Gives command to the character itself (triangle: it passes its turn) and closes the menu. */
static inline void btlSendSkipCommand(BattleMenuWindow *window, int command)
{
    g_TOBtlPendingCommand.id = window->owner;
    g_TOBtlPendingCommand.actionCount = 1;
    g_TOBtlPendingCommand.actions[0].commandIds[0] = command;
    g_TOBtlPendingCommand.actions[0].commandIds[1] = SLOT_EMPTY;
    toTarget.selectedMask = 1 << window->owner;
    g_TOBtlPendingCommand.actions[0].targets = 1 << window->owner;
    MsSetBtlCommand(&g_TOBtlPendingCommand, 0, 0);
    TOClearBtlActiveChr(g_TOBtlActiveChrIdx);
    TOBtlCloseHelpWin();
    TOSeqInitAllScene(TO_SEQ_BATTLE);
    g_TOBtlActiveChrIdx = BTL_NO_ACTOR;
}

/* Takes back the last of several selections in one window. */
static inline void btlStepBackSelection(BattleMenuWindow *window)
{
    window->selectedItems[window->selectionIndex] = SLOT_EMPTY;
    window->selectedRows[window->selectionIndex] = SLOT_EMPTY;
    window->selectionIndex--;
    window->cursor = window->selectedRows[window->selectionIndex];
    window->selectedItem = window->selectedItems[window->selectionIndex];
}

/* The item under the cursor becomes the present selection. */
static inline void btlStoreSelection(BattleMenuWindow *window)
{
    window->selectedItems[window->selectionIndex] = window->items[window->cursor];
    window->selectedRows[window->selectionIndex] = window->cursor;
}

/* After a step up or down: back to the first or last row, or to the last item if the last row is shorter. */
static inline void btlWrapCursorRows(BattleMenuWindow *window)
{
    if (window->cursor < 0) {
        window->cursor += window->cols;
    }
    if (window->cursor >= window->itemCount) {
        if (window->cursor / window->cols > (window->itemCount - 1) / window->cols) {
            window->cursor -= window->cols;
        } else {
            window->cursor = window->itemCount - 1;
        }
    }
}

/* Keeps the first visible item between 0 and that of the last full page. */
static inline void btlClampTop(BattleMenuWindow *window)
{
    if (window->itemCount > window->rows * window->cols) {
        int maxTop = ((window->itemCount + window->cols - 1) / window->cols - window->rows) * window->cols;
        window->top = (window->top > maxTop) ? maxTop : (window->top < 0 ? 0 : window->top);
    } else {
        window->top = 0;
    }
}

#endif /* FFX_BTL_MENU_WINDOW_H */
