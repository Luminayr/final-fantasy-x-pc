/* tu_242 0x2180a0-0x218a78: low; ~TOBtlCtrlHelpWin (config/tu_map.tsv) */
/* The help line at the top of the battle menu. It shows the help text of the selected command, the name of the
 * selected target, or the name of the party member or aeon to bring in; the select button switches it on and off in
 * the options. The last functions open and close the window with the data of the targeted enemy, which to_218A78.c
 * draws: it opens for a scanned enemy, or when a party member has Sensor and the enemy does not block it. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_popup.h"
#include "ffx/battle_menu_ext.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/op_pad.h"
#include "ffx/text.h"
#include "ffx/menu_screens.h"
#include "ffx/battle_codes.h"
#include "ffx/menu_track.h"
#include "ffx/btl_menu_window.h"
#include "ffx/language.h"
#include "ffx/message_codes.h"

void TOBtlOpenHelpWin(void);
void TOBtlSetCommandHelpMes(u16 id);
void TOBtlSetTargetHelpMes(int id);
void TOBtlSetChangeHelpMes(unsigned int id);
void TOBtlSetDirectHelpMes(char *text);

void TOBtlClearHelpText(void)
{
    g_TOBtlHelpWinOpenFlag = 0;
    memset(g_TOBtlHelpMesText, 0, 0x80);
}

static inline BattleMenuWindow *TOBtlCurrentWindow(void)
{
    return &g_TOBtlMenuWindowStack[g_BtlActionDepth];
}

void TOBtlCtrlHelpWin(void)
{
    if (g_TOBtlActiveChrIdx == BTL_CHR_NONE) {
        TOBtlCloseHelpWin();
        return;
    }
    if (g_TOMenuPadTrigger & OP_PAD_SELECT) {
        if (((MsGetSaveMenu()->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) == 0) {
            MsGetSaveMenu()->options.flags = MsGetSaveMenu()->options.flags | (1 << SAVE_OPTION_BATTLE_HELP);
        } else {
            MsGetSaveMenu()->options.flags = MsGetSaveMenu()->options.flags & ~(1U << SAVE_OPTION_BATTLE_HELP);
        }
    }
    if (TOBtlCurrentWindow()->isTarget == 0) {
        switch (TOBtlCurrentWindow()->commandId) {
        case BTL_COMMAND_SWITCH:
        case BTL_COMMAND_SUMMON:
        case BTL_COMMAND_GRAND_SUMMON: {
            s16 id = TOBtlCurrentWindow()->items[TOBtlCurrentWindow()->cursor];
            if (id == BTL_ITEM_NONE) {
                TOBtlCloseHelpWin();
                return;
            }
            TOBtlSetChangeHelpMes(id);
            break;
        }
        case BTL_COMMAND_SPARE_CHANGE:
        case BTL_COMMAND_BRIBE:
        case BTL_COMMAND_PAY:
            TOBtlSetDirectHelpMes(MsGetRomBtlText(BTL_TEXT_HOW_MUCH, 0));
            break;
        default: {
            if (TOBtlCurrentWindow()->items[TOBtlCurrentWindow()->cursor] == BTL_ITEM_NONE) {
                TOBtlCloseHelpWin();
                return;
            }
            TOBtlSetCommandHelpMes(TOBtlCurrentWindow()->items[TOBtlCurrentWindow()->cursor]);
            break;
        }
        }
        TOBtlOpenHelpWin();
        return;
    }
    if (TOBtlCurrentWindow()->isTarget == 1) {
        if (TOBtlCurrentWindow()->commandId == BTL_COMMAND_DISMISS) {
            if (toTarget.selectedMask & (1 << SUMMON_ID_CINDY | 1 << SUMMON_ID_SANDY | 1 << SUMMON_ID_MINDY)) {
                u8 *base;
                BattleText *command = MsGetComData(BTL_COMMAND_MAGUS_SISTERS, &base);
                TOBtlSetDirectHelpMes((char *)base + command->name.parts[0].offset);
            } else {
                TOBtlSetTargetHelpMes(toTarget.selectedId);
            }
            TOBtlOpenHelpWin();
            return;
        }
        if (toTarget.groupMode == TARGET_MODE_SINGLE || toTarget.groupMode == TARGET_MODE_SELF) {
            TOBtlSetTargetHelpMes(toTarget.selectedId);
            TOBtlOpenHelpWin();
            return;
        }
    }
    TOBtlCloseHelpWin();
}

void TOBtlDrawHelpWin(void)
{
    if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) {
        TOSeqStartSceneNoErase(SEQ_BANK_BATTLE, g_TOBtlHelpWinSeqBhline);
    } else {
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlHelpWinSeqBhline);
    }
    if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) {
        if (g_TOBtlHelpWinOpenFlag == 1) {
            TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
            TODrawMenuPlateXYWC2_Rfix(MENU_SHAPE_HELP_WINDOW_BAR, MENU_SHAPE_HELP_WINDOW_END, g_TOHelpWinX, g_TOHelpWinY, g_TOHelpWinW, g_TOHelpWinColor0, g_TOHelpWinColor1);
            TODrawMenuPlateXYWC2_Rfix(MENU_SHAPE_HELP_PLATE_BAR, MENU_SHAPE_HELP_PLATE_END, g_TOHelpPlateX, g_TOHelpPlateY, g_TOHelpPlateW, 0x40000000, 0x40000000);
            TOMkpShapeXY(MENU_SHAPE_HELP_LABEL, g_TOHelpWinX + 0x50, g_TOHelpWinY);
            TOMkpBaseMesFontLClut(0, g_TOBtlHelpMesText, 0x28, 0xC, 0);
        }
    }
}

void TOBtlOpenHelpWin(void)
{
    g_TOBtlHelpWinOpenFlag = 1;
    if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) {
        TOSeqStartSceneNoErase(SEQ_BANK_BATTLE, g_TOBtlHelpWinSeqBhline);
    }
}

void TOBtlCloseHelpWin(void)
{
    g_TOBtlHelpWinOpenFlag = 0;
    if ((MsGetSaveMenu()->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) {
        TOSeqStopScene(SEQ_BANK_BATTLE, g_TOBtlHelpWinSeqBhline);
    }
}

void TOBtlSetCommandHelpMes(u16 id)
{
    u8 *base;
    char *text;

    BattleText *command = MsGetComData(id, &base);
    text = (char *)(base + command->help.parts[0].offset);
    _TOGetMessageWH(0, (u8 *)text, g_TOBtlHelpMesWH, &g_TOBtlHelpMesHeight, 0, 0);
    memset(g_TOBtlHelpMesText, 0, 0x80);
    strcpy(g_TOBtlHelpMesText, text);
    _TOGetMessageWH(0, g_TOBtlHelpMesText, g_TOBtlHelpMesWH, &g_TOBtlHelpMesHeight, 0, 0);
}

void TOBtlSetTargetHelpMes(int id)
{
    char boss[0x10];
    char numberText[0x10];
    char separator[0x10];
    char *name;

    if (id == BTL_CHR_NONE) {
        return;
    }
    strcpy(boss, (char *)MsMenuGetText(MENU_TEXT_MENU1, BTL_TEXT_BOSS, 0));
    strcpy(numberText, (char *)MsMenuGetText(MENU_TEXT_MENU1, BTL_TEXT_BOSS_NUMBER, 0));
    strcpy(separator, (char *)MsMenuGetText(MENU_TEXT_MENU1, BTL_TEXT_NAME_SEPARATOR, 0));
    memset(g_TOBtlHelpMesText, 0, 0x80);
    name = MsGetRamChrName(id);
    if (id >= BTL_MON_TOP) {
        int kind = MsGetRamChrIconType(id);

        if (kind == ENEMY_ICON_LETTER) {
            int number = MsGetRamChrIconNumber(id);

            if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
                g_TOBtlHelpMesText[0] = MESSAGE_SHEET_MAIN;
                g_TOBtlHelpMesText[1] = number + MESSAGE_CHARACTER_FIRST;
                g_TOBtlHelpMesText[2] = 0;
            } else {
                g_TOBtlHelpMesText[0] = number + MESSAGE_CHARACTER_A;
                g_TOBtlHelpMesText[1] = 0;
            }
            strcat(g_TOBtlHelpMesText, separator);
        }
        if (kind == ENEMY_ICON_BOSS) {
            strcpy(g_TOBtlHelpMesText, boss);
            strcat(g_TOBtlHelpMesText, separator);
        }
        if (kind == ENEMY_ICON_BOSS_NUMBER) {
            numberText[1] += MsGetRamChrIconNumber(id);
            strcpy(g_TOBtlHelpMesText, boss);
            strcat(g_TOBtlHelpMesText, numberText);
            strcat(g_TOBtlHelpMesText, separator);
        }
    }
    strcat(g_TOBtlHelpMesText, name);
    _TOGetMessageWH(0, g_TOBtlHelpMesText, g_TOBtlHelpMesWH, &g_TOBtlHelpMesHeight, 0, 0);
}

void TOBtlSetChangeHelpMes(unsigned int id)
{
    u8 *base;
    char *text;

    if (id < SUMMON_ID_END || id == BTL_COMMAND_MAGUS_SISTERS) {
        memset(g_TOBtlHelpMesText, 0, 0x80);
        if (id < SUMMON_ID_FIRST) {
            text = MsGetMenuChrInfo(id, 0);
        }
        if (id - SUMMON_ID_FIRST < SUMMON_ID_END - SUMMON_ID_FIRST) {
            text = MsGetMenuChrInfo(id, 0);
        }
        if (id == BTL_COMMAND_MAGUS_SISTERS) {
            BattleActionData *command = MsGetComData(BTL_COMMAND_MAGUS_SISTERS, &base);

            text = (char *)base + command->help.parts[0].offset;
        }
        strcpy((char *)g_TOBtlHelpMesText, text);
        _TOGetMessageWH(0, g_TOBtlHelpMesText, &g_TOBtlHelpMesWH[0], &g_TOBtlHelpMesHeight, 0, 0);
    }
}

void TOBtlSetDirectHelpMes(char *text)
{
    if (text != 0) {
        memset(g_TOBtlHelpMesText, 0, 0x80);
        strcpy(g_TOBtlHelpMesText, text);
        _TOGetMessageWH(0, g_TOBtlHelpMesText, g_TOBtlHelpMesWH, &g_TOBtlHelpMesHeight, 0, 0);
    }
}

void TOBtlInitInfoWin(void)
{
    g_TOBtlInfoWinOpen = 0;
    g_TOBtlInfoWinLastTarget = BTL_CHR_NONE;
}

void TOBtlCtrlInfoWin(void)
{
    if (g_TOBtlMenuWindowStack[g_BtlActionDepth].isTarget != 1) {
        g_TOBtlInfoWinOpen = 0;
        return;
    }
    if (MsMenuCheckLook() == -1 && (toTarget.selectedId >= BTL_MON_TOP && toTarget.selectedId < BTL_MON_END)
        && MsMenuCheckChrLook(toTarget.selectedId) == 1) {
        if (g_TOBtlInfoWinLastTarget != toTarget.selectedId) {
            TOBtlSetInfoWinParam(toTarget.selectedId);
            g_TOBtlInfoWinLastTarget = toTarget.selectedId;
        }
        g_TOBtlInfoWinOpen = 1;
    } else {
        g_TOBtlInfoWinOpen = 0;
    }
    if (MsMenuCheckChrLive(toTarget.selectedId) == 1) {
        if (toTarget.selectedId >= BTL_MON_TOP && toTarget.selectedId < BTL_MON_END) {
            if (g_TOBtlInfoWinLastTarget != toTarget.selectedId) {
                TOBtlSetInfoWinParam(toTarget.selectedId);
                g_TOBtlInfoWinLastTarget = toTarget.selectedId;
            }
            g_TOBtlInfoWinOpen = 1;
        }
    }
}
