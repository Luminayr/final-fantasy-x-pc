/* tu_274 0x250d00-0x250f68: low; ~Tk (config/tu_map.tsv) */
/* Callbacks of the Help screen, menu number 11 in the process table of the menu (tk_242040.c). It waits until the
 * menu data is loaded, starts the help pages with the wanted page set and then runs and draws them every frame
 * through function pointers; the pages themselves are in to_1691C8.c. When the player leaves, the main menu comes
 * back if Help was opened from there. HddMenuEnter and HddMenuFunc go to the same menu for the installation on the
 * hard disk. */
#include "common.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/status_history.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_sound.h"
#include "ffx/menu_screens.h"

extern void (*g_MenuHelpStartFunc)(int);
extern void (*g_MenuHelpStepFunc)(void);

/* Steps of TkMenuCtrlHelp */
enum { HELP_START, HELP_WAIT_DATA, HELP_RUN_ENTER, HELP_RUN };

void TkMenuCtrlHelp(V5Proc *task)
{
    s32 *state = &task->state;

    TOMenuGetControlPad();
    TOMenuGetControlPadRep();
    TOMenuGetControlPadTrg();
    switch (task->state) {
    case HELP_START:
        *state = HELP_WAIT_DATA;
    case HELP_WAIT_DATA:
        if (TOMenuGetFirstReadEndFlag() != 0) {
            if (g_TkMenuHelpParam == 0) {
                g_MenuHelpStartFunc(1);
                g_TkMenuHelpAppliedParam = 0;
            } else {
                g_MenuHelpStartFunc(g_TkMenuHelpParam);
                g_TkMenuHelpAppliedParam = g_TkMenuHelpParam;
            }
            *state = HELP_RUN_ENTER;
        }
        break;
    case HELP_RUN_ENTER:
        *state = HELP_RUN;
    case HELP_RUN:
        g_MenuHelpStepFunc();
        break;
    }
}

void TkMenuHelpDrawExt(void) {
    TkVU1SyncPath();
    TOMenuOpenPktBuffTmp();
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TODrawBoxXYWHC2(0, 0, MENU_SCREEN_W, MENU_SCREEN_H, 0x80000000, 0x80000000);
    TOMenuDrawKickTmp();
    TkVU1SyncPath();
    g_MenuHelpDrawFunc();
    TkVU1SyncPath();
    TODapsDraw();
}

void HddMenuEnter(void)
{
    g_TkMenuHelpAppliedParam = 0;
    g_TkMenuHelpParamLow = 0;
    g_HddMenuEnterFunc();
}

void TkMenuHelpSetParam(V5Proc *task, int param) {
    g_TkMenuHelpParam = param & 0xFFFF;
    g_TkMenuHelpParamLow = param & 0xFFF;
    task->state = HELP_START;
}

void HddMenuFunc(void)
{
    g_HddMenuFunc();
}

void TOMenuTermHelp(void)
{
    if (g_TkMenuHelpParamLow == 3) {
        SndSepPlaySimple(0x8000006C);
    } else {
        SndSepPlaySimple(MENU_SE_CANCEL);
    }
    TkMenuMainSleepMenu(TK_MENU_HELP);
    if (g_TkMenuHelpAppliedParam == 0) {
        TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
    }
    g_TkMenuHelpParamLow = 0;
}
