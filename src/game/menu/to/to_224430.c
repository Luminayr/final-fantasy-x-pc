/* tu_249 0x224430-0x224930: medium; ~TkMenuCtrlWorldMap (config/tu_map.tsv) */
/* The world map screen of the menu, registered as menu 0x17. It reads the map picture from disc, fades it in, and
 * shows it until the player presses cancel, then fades it out. On the picture it draws a marker at the map position
 * given by the event system and the name of the current place. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_popup.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_layout.h"
#include "ffx/op_pad.h"
#include "ffx/gs_psm.h"
#include "ffx/globals.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_sound.h"
#include "ffx/menu_vram.h"
#include "ffx/menu_work_addr.h"
#include "ffx/menu_files.h"

/* Steps of TkMenuCtrlWorldMap */
enum {
    WORLD_MAP_START, WORLD_MAP_DISC_WAIT, WORLD_MAP_READ, WORLD_MAP_READ_WAIT, WORLD_MAP_OPEN, WORLD_MAP_FADE_IN,
    WORLD_MAP_ENTER, WORLD_MAP_SHOWN, WORLD_MAP_LEAVE, WORLD_MAP_FADE_OUT, WORLD_MAP_END
};

void TkMenuCtrlWorldMap(V5Proc *window)
{
    s32 *state = &window->state;
    u16 trigger;

    TOMenuGetControlPad();
    TOMenuGetControlPadRep();
    trigger = TOMenuGetControlPadTrg();
    switch (window->state) {
    case WORLD_MAP_START:
        *state = WORLD_MAP_DISC_WAIT;
        break;
    case WORLD_MAP_DISC_WAIT:
        if (TODVDFileReadPoll() == 0) {
            *state = WORLD_MAP_READ;
        }
        break;
    case WORLD_MAP_READ:
        TODVDFileStartRead(MENU_FILES_MAIN, MENU_FILE_WORLD_MAP_TEX, (void *)EE_ADDR(TO_BUF_WORK_ADDR));
        *state = WORLD_MAP_READ_WAIT;
        break;
    case WORLD_MAP_READ_WAIT:
        if (TODVDFileReadPoll() == 0) {
            TOTransImageHL((void *)EE_ADDR(TO_BUF_WORK_ADDR), TO_VRAM_SUMMON_FACE, SCE_GS_PSMT8, 0, 0, MENU_SCREEN_W, MENU_SCREEN_H);
            *state = WORLD_MAP_OPEN;
        }
        break;
    case WORLD_MAP_OPEN:
        TOMenuOpenWorldMapWindow();
        *state = WORLD_MAP_FADE_IN;
        break;
    case WORLD_MAP_FADE_IN:
        if (TkMenuWorldMapWindowWord64() == 0x80) {
            *state = WORLD_MAP_ENTER;
        }
        break;
    case WORLD_MAP_ENTER:
        *state = WORLD_MAP_SHOWN;
        break;
    case WORLD_MAP_SHOWN:
        if (trigger & OP_PAD_CROSS) {
            PLAY_SE(MENU_SE_CANCEL);
            *state = WORLD_MAP_LEAVE;
        }
        break;
    case WORLD_MAP_LEAVE:
        TOSeqStopScene(SEQ_BANK_MENU, g_TOMenuWorldMapSeqScene30);
        TkMenuWorldMapWindowSetWord68(-6);
        *state = WORLD_MAP_FADE_OUT;
        break;
    case WORLD_MAP_FADE_OUT:
        if (TkMenuWorldMapWindowWord64() == 0) {
            *state = WORLD_MAP_END;
        }
        break;
    case WORLD_MAP_END:
        MenuWorldMap_CloseWindow();
        TkMenuMainSleepMenu(TK_MENU_WORLD_MAP);
        break;
    }
}

void MenuWorldMap_DrawNop(void) {
}

void MenuWorldMap_RegistNop(void) {
}

void MenuWorldMap_ResetStep(V5Proc *window) { window->state = WORLD_MAP_START; }

void MenuWorldMap_SleepNop(void) {
}

void MenuWorldMap_RemoveNop(void) {
}

Task * TOMenuOpenWorldMapWindow(void)
{
    Task *window = TkMenuMainAllocWindow();

    g_TOMenuWorldMapTask = window;
    window->canClose = 0;
    window->check = 0;
    MENU_MAP(window)->alpha = 0;
    window->onRegister = MenuWorldMap_WindowInitNop;
    window->update = Menu_FadeStep;
    window->draw = TOMenuDrawWorldMapWindow;
    window->layer = 0x7;
    MENU_MAP(window)->color[0] = 0x80;
    MENU_MAP(window)->color[1] = 0x80;
    MENU_MAP(window)->color[2] = 0x80;
    MENU_MAP(window)->alphaStep = 0x6;
    TkMenuMainRegistWindow(window);
    return window;
}

void MenuWorldMap_CloseWindow(void)
{
    if (g_TOMenuWorldMapTask != 0) {
        g_TOMenuWorldMapTask->closeRequested = 1;
        g_TOMenuWorldMapTask = 0;
    }
}

void MenuWorldMap_WindowInitNop(Task *window) {
}

void Menu_FadeStep(Task *window) {
    MENU_MAP(window)->alpha += MENU_MAP(window)->alphaStep;
    if (MENU_MAP(window)->alpha < 0) {
        MENU_MAP(window)->alpha = 0;
    }
    if (MENU_MAP(window)->alpha > 0x80) {
        MENU_MAP(window)->alpha = 0x80;
    }
}

void TOMenuDrawWorldMapWindow(Task *window)
{
    int rgba;

    TOMenuOpenPktBuffTmp();
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    rgba = (window->data.map.alpha << 24) | 0x808080;
    TOMkpUIPicture(0, 0, rgba, rgba);
    if (window->data.map.alpha == 0x80) {
        int mapX = AtelGetItemMapX();
        int mapY = AtelGetItemMapY();
        int minX;
        int rightA;
        int rightB;
        int place;

        if (mapX != 0 || mapY != 0) {
            mapX /= 2;
            mapY = mapY / 2 - 0x10;
            TOSeqStartScene(SEQ_BANK_MENU, g_TOMenuWorldMapSeqScene30);
            TOSeqSetScenePosByName(SEQ_BANK_MENU, g_TOMenuWorldMapSeqScene30, mapX, mapY);
        }
        if (g_TkMenuMainPlateAX < g_TkMenuMainPlateBX) {
            minX = g_TkMenuMainPlateAX;
        } else {
            minX = g_TkMenuMainPlateBX;
        }
        rightA = g_TkMenuMainPlateAX + g_TkMenuMainPlateAW;
        rightB = g_TkMenuMainPlateBX + g_TkMenuMainPlateBW;
        minX = (MENU_SCREEN_W - (((rightA < rightB) ? rightA : rightB) - minX)) / 2 - minX;
        TOMkpShapePair(MENU_SHAPE_PLACE_SUB_PLATE_A2, MENU_SHAPE_PLACE_SUB_PLATE_BAR_A2, g_TkMenuMainPlateAX + minX, g_TkMenuMainPlateAY, g_TkMenuMainPlateAW, g_TkMenuMainPlateAColor0, g_TkMenuMainPlateAColor1);
        TOMkpShapePair(MENU_SHAPE_PLACE_PLATE_A2, MENU_SHAPE_PLACE_PLATE_BAR_A2, g_TkMenuMainPlateBX + minX, g_TkMenuMainPlateBY, g_TkMenuMainPlateBW, g_TkMenuMainPlateBColor0, g_TkMenuMainPlateBColor1);
        TOMkpShapeXY(MENU_SHAPE_A2(MENU_SHAPE_PLACE), g_TkMenuMainPlateBX + g_TkMenuMainPlateBIconOfsX + minX, g_TkMenuMainPlateBY + g_TkMenuMainPlateBIconOfsY);
        place = AtelGetPlaceId();
        TODrawPlainTextDefault(AtelGetSaveDicName(place, MsGetSaveConfigEnglish()), g_TkMenuMainPlateBX + g_TkMenuMainPlateBTextOfsX + minX, g_TkMenuMainPlateBY + g_TkMenuMainPlateBTextOfsY);
    }
    TOMenuDrawKickTmp();
}

s32 TkMenuWorldMapWindowWord64(void)
{
    return MENU_MAP(g_TOMenuWorldMapTask)->alpha;
}

void TkMenuWorldMapWindowSetWord68(s32 step)
{
    MENU_MAP(g_TOMenuWorldMapTask)->alphaStep = step;
}
