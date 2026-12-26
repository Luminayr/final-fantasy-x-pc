/* tu_260 0x234a30-0x235c38: low; ~Tk (config/tu_map.tsv) */
/* Config screen of the main menu. Each row has a pair of functions that read and write one option in the save data:
 * sound mode, voice, subtitles, cursor memory, guide map, vibration, hard disk use, English text and others. Which
 * rows are shown depends on the language version and on the hard disk. If the English setting was changed, the screen
 * loads the data of the other language before it closes. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/atel_expansion.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/op_pad.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_layout.h"
#include "ffx/language.h"

/* The shapes of the plate under the name of a row: left end and bar */
enum { CONFIG_SHAPE_PLATE = 0xCC, CONFIG_SHAPE_PLATE_BAR = 0xCD };

void MenuConfig_LoadLayout(void)
{
    if (FFXGetHddEnable() == 1) {
        TkMn2GetCommonPlate(&g_TkMenuConfigRowPlate, g_TkMenuConfigSeqRectCnameplt, g_TkMenuConfigSeqColCnameplt0, g_TkMenuConfigSeqColCnameplt1, CONFIG_SHAPE_PLATE, CONFIG_SHAPE_PLATE_BAR);
        g_TkMenuConfigRowStepY = TkMn2SeqGetNum(g_TkMenuConfigSeqNumCnameplt);
    } else {
        TkMn2GetCommonPlate(&g_TkMenuConfigRowPlate, g_TkMenuConfigSeqRectCnamepltNonHdd, g_TkMenuConfigSeqColCnameplt0, g_TkMenuConfigSeqColCnameplt1, CONFIG_SHAPE_PLATE, CONFIG_SHAPE_PLATE_BAR);
        g_TkMenuConfigRowStepY = TkMn2SeqGetNum(g_TkMenuConfigSeqNumCnamepltNonHdd);
    }
    TkMn2SeqGetRect(g_TkMenuConfigSeqRectCchoplt, g_TkMenuConfigRowRect);
    TkMn2SeqGetRect(g_TkMenuConfigSeqRectCbline, g_TkMenuConfigCbLineRect);
    TkMn2SeqGetRect(g_TkMenuConfigSeqRectCscroll, g_TkMenuConfigScrollRect);
    TkMn2SeqGetPos(g_TkMenuConfigSeqPosCchoplt, g_TkMenuConfigRowPos);
    TkMn2SeqGetPos(g_TkMenuConfigSeqPosCname, g_TkMenuConfigOptionPos);
    TkMn2SeqGetPos(g_TkMenuConfigSeqPosCbline, g_TkMenuConfigCbLinePos);
    g_TkMenuConfigCbLineColor0 = TkMn2SeqGetColor(g_TkMenuConfigSeqColCbline0);
    g_TkMenuConfigCbLineColor1 = TkMn2SeqGetColor(g_TkMenuConfigSeqColCbline1);
    g_TkMenuConfigPlateColorA = TkMn2SeqGetColor(g_TkMenuConfigSeqColHelpplt0);
    g_TkMenuConfigPlateColorB = TkMn2SeqGetColor(g_TkMenuConfigSeqColHelpplt1);
}

void MenuConfig_GetSoundMode(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    item->enabled = 1;
    if (save->options.flags & (1 << SAVE_OPTION_STEREO)) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
    TkRefreshSoundMode();
}

void MenuConfig_SetSoundMode(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    switch (item->selection) {
    case 1:
        save->options.flags &= 0xFFFFFF7F;
        save->options.flags &= ~(1U << SAVE_OPTION_STEREO);
        break;
    case 0:
    default:
        save->options.flags &= 0xFFFFFF7F;
        save->options.flags |= 1 << SAVE_OPTION_STEREO;
        break;
    }
    TkRefreshSoundMode();
}

void MenuConfig_GetBit8(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    item->enabled = 1;
    if ((save->options.flags >> SAVE_OPTION_VOICE) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
}

void MenuConfig_SetOption1(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();
    MenuConfigItem *dependent = MenuConfig_GetRow(1);

    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_VOICE;
        dependent->enabled = 1;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_VOICE);
        dependent->enabled = 0;
    }
}

void MenuConfig_GetBit9(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_VOICE) & 1) {
        item->enabled = 1;
    } else {
        item->enabled = 0;
    }
    if ((save->options.flags >> SAVE_OPTION_SUBTITLE) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
}

void MenuConfig_SetBit9(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_VOICE) & 1) {
        item->enabled = 1;
    } else {
        item->enabled = 0;
    }
    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_SUBTITLE;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_SUBTITLE);
    }
}

void MenuConfig_GetBit5(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_CREDIT_NAME) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
    item->enabled = 1;
    if (((save->options.flags >> SAVE_OPTION_VOICE) & 1) == 0) {
        item->enabled = 0;
    }
}

void MenuConfig_SetBit5(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_CREDIT_NAME;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_CREDIT_NAME);
    }
}

void MenuConfig_GetBit1(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_CURSOR_SAVE) & 1) {
        item->selection = 1;
    } else {
        item->selection = 0;
    }
}

void MenuConfig_SetBit1(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if (item->selection == 0) {
        save->options.flags &= ~(1U << SAVE_OPTION_CURSOR_SAVE);
    } else {
        save->options.flags |= 1 << SAVE_OPTION_CURSOR_SAVE;
    }
}

void MenuConfig_GetBit10(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_BATTLE_HELP) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
}

void MenuConfig_SetBit10(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_BATTLE_HELP;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_BATTLE_HELP);
    }
}

void MenuConfig_GetBit11(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_FULL_MAGIC_EFFECT) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
}

void MenuConfig_SetBit11(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_FULL_MAGIC_EFFECT;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_FULL_MAGIC_EFFECT);
    }
}

void MenuConfig_GetBit6(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_GUIDE_MAP) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
}

void MenuConfig_SetBit6(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_GUIDE_MAP;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_GUIDE_MAP);
    }
}

void MenuConfig_GetVibration(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_VIBRATE) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
    TkSetControlerActuatorMode();
    if (TkGetControlerActuatorCount(0, 0) == 0) {
        item->enabled = 0;
    } else {
        item->enabled = 1;
    }
}

void MenuConfig_SetVibration(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if (item->selection == 0) {
        save->options.flags |= 1 << SAVE_OPTION_VIBRATE;
    } else {
        save->options.flags &= ~(1U << SAVE_OPTION_VIBRATE);
    }
    TkSetControlerActuatorMode();
}

void MenuConfig_GetEnglish(MenuConfigItem *item) {
    if (MsGetSaveConfigEnglish() == 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
}

void MenuConfig_SetEnglish(MenuConfigItem *item) {
    if (item->selection == 0) {
        MsSetSaveConfigEnglish(1);
    } else {
        MsSetSaveConfigEnglish(0);
    }
}

void MenuConfig_GetHdd(MenuConfigItem *item) {
    SaveMenu *save = MsGetSaveMenu();

    if ((save->options.flags >> SAVE_OPTION_HDD) & 1) {
        item->selection = 0;
    } else {
        item->selection = 1;
    }
    if (hdd_install_error_get() == 3) {
        item->enabled = 0;
    } else {
        int installed = get_hdd_inst_info();

        if (installed == 1) {
            item->enabled = installed;
        } else {
            item->enabled = 0;
        }
    }
}

void MenuConfig_SetHdd(MenuConfigItem *item)
{
    SaveMenu *save = MsGetSaveMenu();
    int enabled;

    TkGetFFXCofingAdrs();
    enabled = item->selection == 0;
    save->options.flags = (save->options.flags & ~(1U << SAVE_OPTION_HDD)) | (enabled << SAVE_OPTION_HDD);
    TkRefreshHDD();
}

MenuConfigItem *MenuConfig_GetRow(int row) {
    return g_TkMenuConfigRowList[row];
}

void MenuConfig_CursorPrev(void)
{
    do {
        g_TkMenuConfigCursor--;
        if (g_TkMenuConfigCursor < 0) {
            g_TkMenuConfigCursor = g_TkMenuConfigRows - 1;
        }
    } while (g_TkMenuConfigRowList[g_TkMenuConfigCursor]->enabled != 1);
}

void MenuConfig_CursorNext(void)
{
    do {
        g_TkMenuConfigCursor++;
        if (g_TkMenuConfigCursor >= g_TkMenuConfigRows) {
            g_TkMenuConfigCursor = 0;
        }
    } while (g_TkMenuConfigRowList[g_TkMenuConfigCursor]->enabled != 1);
}

/* Steps of TkMenuCtrlConfig, in order from 0; another language is loaded at the end */
enum {
    CONFIG_START, CONFIG_START_2, CONFIG_START_3, CONFIG_INPUT, CONFIG_LEAVE, CONFIG_LEAVE_2, CONFIG_LANGUAGE_OPEN,
    CONFIG_LANGUAGE_WAIT, CONFIG_LANGUAGE_MENU, CONFIG_LANGUAGE_MENU_WAIT, CONFIG_LANGUAGE_CLOSE, CONFIG_END
};

void TkMenuCtrlConfig(V5Proc *task)
{
    u32 rep;
    u32 trg;

    TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    if (TkGetControlerActuatorCount(0, 0) == 0) {
        g_TkMenuConfigVibrationItemEnabled = 0;
        MenuConfig_CursorNext();
        MenuConfig_CursorPrev();
    } else {
        g_TkMenuConfigVibrationItemEnabled = 1;
    }
    {
        s32 *step = &task->state;
        switch (*step) {
        case CONFIG_START:
            *step = CONFIG_START_2;
            break;
        case CONFIG_START_2:
            *step = CONFIG_START_3;
            break;
        case CONFIG_START_3:
            *step = CONFIG_INPUT;
            break;
        case CONFIG_INPUT:
            if (rep & OP_PAD_UP) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                MenuConfig_CursorPrev();
            } else if (rep & OP_PAD_DOWN) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                MenuConfig_CursorNext();
            } else {
                if (trg & OP_PAD_LEFT) {
                    MenuConfigItem *item;
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    item = g_TkMenuConfigRowList[g_TkMenuConfigCursor];
                    if (--item->selection < 0) {
                        item->selection = item->count - 1;
                    }
                    item->apply(item);
                }
                if (trg & OP_PAD_RIGHT) {
                    MenuConfigItem *item;
                    SndSepPlaySimple(MENU_SE_CURSOR);
                    item = g_TkMenuConfigRowList[g_TkMenuConfigCursor];
                    if (++item->selection >= item->count) {
                        item->selection = 0;
                    }
                    item->apply(item);
                }
                if (trg & OP_PAD_CROSS) {
                    *step = CONFIG_LEAVE;
                }
            }
            break;
        case CONFIG_LEAVE:
            if (g_TkMenuConfigEnglish != MsGetSaveConfigEnglish()) {
                *step = CONFIG_LANGUAGE_OPEN;
            } else {
                SndSepPlaySimple(MENU_SE_CANCEL);
                *step = CONFIG_LEAVE_2;
            }
            break;
        case CONFIG_LEAVE_2:
            *step = CONFIG_END;
            break;
        case CONFIG_LANGUAGE_OPEN: {
            Task **window = &g_TkMenuConfigWindows;
            *window = MenuSubCmd_OpenC(TkMenuConfigMes(0x22), 0, 0);
            TOSwapInternationalEnvInit(MsGetSaveConfigEnglish());
            *step = CONFIG_LANGUAGE_WAIT;
            break;
        }
        case CONFIG_LANGUAGE_WAIT:
            if (TOSwapInternationalEnvExecNonBlock() == 1) {
                *step = CONFIG_LANGUAGE_MENU;
            }
            break;
        case CONFIG_LANGUAGE_MENU:
            TOSwapInternationalEnvInitMenu(MsGetSaveConfigEnglish());
            *step = CONFIG_LANGUAGE_MENU_WAIT;
            break;
        case CONFIG_LANGUAGE_MENU_WAIT:
            if (TOSwapInternationalEnvExecMenu() == 1) {
                *step = CONFIG_LANGUAGE_CLOSE;
            }
            break;
        case CONFIG_LANGUAGE_CLOSE:
            /* EE_PROTO: the original probably had no prototype here: the code keeps $v0 free for an int result. */
            EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
            *step = CONFIG_END;
            break;
        case CONFIG_END:
            TkMenuMainSleepMenu(TK_MENU_CONFIG);
            TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
            TOClearAllEntries();
            break;
        }
    }
}

void MenuConfig_DrawCursor(int x, int y, int blink) { TkMn2DrawHandCursor(x, y, blink); }

void MenuConfig_DrawOptionRow(int x, int y, int row)
{
    FlagRec plate;
    MenuConfigItem *item;
    int textX;
    int textY;
    int dim;
    int i;

    item = MenuConfig_GetRow(row);
    plate = g_TkMenuConfigRowPlate;
    plate.rect[1] += y;
    plate.rect[0] += x;
    plate.rect[1] += row * (g_TkMenuConfigRowStepY - 5);
    TkMn2DrawCommonPlateR(&plate);
    textX = plate.rect[0] + g_TkMenuConfigOptionPos[0];
    textY = plate.rect[1] + g_TkMenuConfigOptionPos[1];
    TkMn2DrawMesL(textX, textY, TkMenuConfigMes(item->title), 0);
    if (row == g_TkMenuConfigCursor) {
        MenuConfig_DrawCursor(textX, textY, 0);
    }
    plate.rect[0] += g_TkMenuConfigRowPos[0];
    plate.rect[1] += g_TkMenuConfigRowPos[1];
    plate.rect[2] = g_TkMenuConfigRowRect[2];
    plate.rect[3] = g_TkMenuConfigRowRect[3];
    plate.color0 = g_TkMenuConfigPlateColorA;
    plate.color1 = g_TkMenuConfigPlateColorB;
    plate.shapeLeft = MENU_SHAPE_PLACE_PLATE_A2;
    plate.shapeRight = MENU_SHAPE_PLACE_PLATE_BAR_A2;
    TkMn2DrawCommonWindow(&plate);
    dim = item->enabled == 0;
    for (i = 0; i < item->count; i++) {
        u16 message = item->options[i].msg;
        void *text;
        int width;

        textX = plate.rect[0] + (i + 1) * g_TkMenuConfigRowRect[2] / (item->count + 1);
        textY = plate.rect[1] + g_TkMenuConfigRowPos[1];
        text = TkMenuConfigMes(message);
        width = TkMn2StringWidth(text);
        textX -= width / 2;
        TkMn2DrawMesL(textX, textY, text, dim);
        if (i == item->selection && item->enabled != 0) {
            TkMn2DrawEntryBar(row, textX, textY, width);
        }
        if (row == g_TkMenuConfigCursor && i == item->selection) {
            TkMenuSetHelpMessage(TkMenuConfigHelp(message));
        }
    }
}

void MenuConfig_DrawRows(V5Proc *task)
{
    int i;

    for (i = 0; i < g_TkMenuConfigRows; i++) {
        MenuConfig_DrawOptionRow(0, 0, i);
        TkMn2DrawKickSyncPacket2();
    }
}

void MenuConfig_Draw(V5Proc *task) {
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    MenuConfig_DrawRows(task);
    TkMn2DrawKickSyncPacket();
}

void MenuConfig_SelectRowList(void) {
    if (TOGetFFXLang() == TO_LANG_JP) {
        if (FFXGetHddEnable() == 1) {
            g_TkMenuConfigRows = 10;
            g_TkMenuConfigRowList = g_TkMenuConfigRowListJpHdd;
        } else {
            g_TkMenuConfigRows = 9;
            g_TkMenuConfigRowList = g_TkMenuConfigRowListJpNoHdd;
        }
    } else {
        if (FFXGetHddEnable() == 1) {
            g_TkMenuConfigRows = 9;
            g_TkMenuConfigRowList = g_TkMenuConfigRowListOtherLangHdd;
        } else {
            g_TkMenuConfigRows = 8;
            g_TkMenuConfigRowList = g_TkMenuConfigRowListOtherLangNoHdd;
        }
    }
    MenuConfig_LoadLayout();
}

void MenuConfig_Open(V5Proc *task) {
    int row = 0;

    g_TkMenuConfigEnglish = MsGetSaveConfigEnglish();
    task->state = CONFIG_START;
    g_TkMenuConfigCursor = 0;
    for (; row < g_TkMenuConfigRows; row++) {
        MenuConfigItem *item = g_TkMenuConfigRowList[row];
        item->initialize(item);
    }
    TkMn2SeqStartScene("scene4");
    TkMn2SeqStartScene("scene17");
}

void MenuConfig_StopScenes(void) {
    TkMn2SeqStopScene(&g_TkMenuConfigSeqScene4);
    TkMn2SeqStopScene(&g_TkMenuConfigSeqScene17);
}

void MenuConfig_RemoveNop(void) {
}
