/* tu_254 0x22b9f8-0x22ce70: high; ~Tk (config/tu_map.tsv) */
/* Equip screen of the main menu. It shows the weapon or the armor of the current character with its abilities, and
 * lists the gear that can replace it. When the change lowers the current HP or MP, the player must confirm it first.
 * The file also holds the background job that loads new weapon and armor models onto the characters in the field;
 * this screen, the customize screen and the weapon shop queue it when they close. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_popup.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_screens.h"
#include "ffx/menu_shop.h"
#include "ffx/op_pad.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_draw.h"

extern s32 g_TkMenuEquipKeptHP[];
extern s32 g_TkMenuEquipKeptMP[];
extern s32 g_TkMenuEquipFadeStep;
extern char g_TkMenuEquipKeepHpFmt[];
extern char g_TkMenuEquipNowHpFmt[];
extern char g_TkMenuEquipMaskFmt[];
extern char g_TkMenuEquipNoWindowMsg[];
extern char g_TkMenuEquipModelQueueName[];

void TkMenuEquipLoadLayout(void)
{
    TkMn2SeqGetRect(g_TkMenuEquipSeqRectSomojiplt, g_TkMenuEquipFrameRectA);
    TkMn2SeqGetPos(g_TkMenuEquipSeqPosSobiplt, g_TkMenuEquipListPos);
    TkMn2SeqGetRect(g_TkMenuEquipSeqRectSomojiplt2, g_TkMenuEquipFrameRectB);
    TkMn2SeqGetPos(g_TkMenuEquipSeqPosSoabplt, g_TkMenuEquipAbilityPos);
    TkMn2SeqGetRect(g_TkMenuEquipSeqRectSoscrol, g_TkMenuEquipScrollBarRect);
}

void MenuWeapon_BuildKindList(int player, int isArmor)
{
    TkMn2BuildItemList_thunk(TK_LIST_EQUIP, isArmor);
    g_TkMenuWeaponKindCount = TkMn2GetListMax();
}

void MenuEquip_DrawWeaponAbilities(void)
{
    u8 *name;
    int i;
    SaveEquipment *weapon;
    int x;
    int y;

    if (g_TkMenuEquipAbilityGear != MENU_GEAR_NONE) {
        i = 0;
        weapon = MsGetSaveWeapon(g_TkMenuEquipAbilityGear, &name);
        x = g_TkMenuEquipAbilityPos[0];
        y = g_TkMenuEquipAbilityPos[1];
        for (; i < weapon->slots; i++, y += MENU_LIST_ROW_H) {
            TkMn2DrawShapeByKind(x, y, MENU_ROW_ABILITY);
            TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
        }
        x = g_TkMenuEquipAbilityPos[0];
        y = g_TkMenuEquipAbilityPos[1];
        for (i = 0; i < 4; i++, y += MENU_LIST_ROW_H) {
            int id = weapon->abilities[i];

            if (id != 0 && id != MENU_ABILITY_NONE) {
                TkMenuDrawMenuAbility(id, x, y, 0);
            }
        }
    }
}

int TkMenuEquip_DrawCursor(void)
{
    s16 pos[2];

    if (g_TkMenuEquipFade >= MENU_RATIO_ONE) {
        TkMn2GetStatusWeaponMesPos(pos, g_TkMenuEquipIsArmor);
        TkMn2DrawHandCursor(pos[0], pos[1], g_TkMenuEquipListOpen);
    }
    NO_RESULT;
}

void MenuWeapon_DrawRow(Task *window, int x, int y, int index, int mode)
{
    u8 *name;

    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index >= 0 && index < window->itemCount) {
        MenuListRow *row = SYS_TBL;

        row += index;
        TkMn2DrawShapeByKind(x, y, MENU_ROW_EQUIP);
        TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
        if (row->id != 0) {
            MsGetSaveWeapon(row->id, &name);
            TkMn2DrawMenuWeapon(row->id, x, y, 0);
        }
    }
}

void MenuWeapon_DrawListCursor(Task *window, int x, int y) { TkMn2DrawHandCursor(x, y + ((window->selection - window->firstRow) << 5), 0); }

void MenuWeapon_DrawRows(Task *window, int mode, int firstRow, int x, int y)
{
    int i;

    x += g_TkMenuEquipListPos[0];
    y += g_TkMenuEquipListPos[1];
    for (i = -1; i < 6; i++) {
        MenuWeapon_DrawRow(window, x, y, i + firstRow, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
    }
}

void MenuWeapon_DrawList(Task *window)
{
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(g_TkMenuEquipListPos[1], 5 * MENU_LIST_ROW_H, TK_WIPE_NONE, window->transition);
        MenuWeapon_DrawRows(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(g_TkMenuEquipListPos[1], 5 * MENU_LIST_ROW_H, TK_WIPE_IN, window->transition);
        MenuWeapon_DrawRows(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(g_TkMenuEquipListPos[1], 5 * MENU_LIST_ROW_H, TK_WIPE_OUT, window->transition);
        MenuWeapon_DrawRows(window, TK_WIPE_OUT, window->targetRow, 0, (-(window->transition * 5 * MENU_LIST_ROW_H)) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    MenuWeapon_DrawListCursor(window, g_TkMenuEquipListPos[0] + 0xC, g_TkMenuEquipListPos[1] + 1);
    TkMn2DrawVertBar(g_TkMenuEquipScrollBarRect[0], g_TkMenuEquipScrollBarRect[1], g_TkMenuEquipScrollBarRect[2], g_TkMenuEquipScrollBarRect[3], window->firstRow, window->extent, window->itemCount);
    TkMn2DrawKickSyncPacket();
}

int MenuEquip_WeaponWindowCanClose(Task *window) { return 1; }

void MenuEquip_WeaponWindowInit(Task *window) { window->state = 0; }

int MenuEquip_WeaponSelectionCheck(Task *window, int index, int action) { return 1; }

void MenuEquip_OpenWeaponWindow(int player, int isArmor)
{
    Task *window = TkMenuMainAllocWindow();

    MenuWeapon_BuildKindList(player, isArmor);
    window->owner = 2;
    window->layer = 1;
    window->requiredSelections = 1;
    window->update = TkMenuCtrlSelFileWindow;
    window->draw = MenuWeapon_DrawList;
    window->canClose = MenuEquip_WeaponWindowCanClose;
    window->check = MenuEquip_WeaponSelectionCheck;
    window->onRegister = MenuEquip_WeaponWindowInit;
    window->itemCount = g_TkMenuWeaponKindCount;
    window->selection = 0;
    window->firstRow = 0;
    window->targetRow = 0;
    window->group = 3;
    window->extent = 5;
    window->x = 0x1D;
    window->y = 0x32;
    window->playSound = 0;
    TkMenuMainRegistWindow(window);
    g_TkMenuEquipWeaponWindow = window;
}

void TkMenuEquipClearWindow(void)
{
    if (g_TkMenuEquipWeaponWindow != 0) {
        g_TkMenuEquipWeaponWindow->selectionStep = 0;
        g_TkMenuEquipWeaponWindow->state = 0;
    }
}

void TkMenuEquipCloseWindow(void)
{
    if (g_TkMenuEquipWeaponWindow != 0) {
        g_TkMenuEquipWeaponWindow->closeRequested = 1;
        g_TkMenuEquipWeaponWindow = 0;
    }
}

s32 MenuEquip_IsArmorMode(void)
{
    return g_TkMenuEquipIsArmor != 0;
}

void MenuEquip_PickItem(void)
{
    MenuListRow *row = SYS_TBL;

    row += g_TkMenuEquipWeaponWindow->selection;
    if (row->id != 0) {
        g_TkMenuEquipAbilityGear = row->id;
    } else {
        g_TkMenuEquipAbilityGear = MENU_GEAR_NONE;
    }
}

/* Steps of MenuEquip_RefreshModelsStep: for each character on the map first the weapon, then the armor */
enum {
    ARMS_REFRESH_START, ARMS_REFRESH_FIRST, ARMS_REFRESH_WEAPON, ARMS_REFRESH_WEAPON_READ, ARMS_REFRESH_WEAPON_WAIT,
    ARMS_REFRESH_WEAPON_SET, ARMS_REFRESH_ARMOR_READ, ARMS_REFRESH_ARMOR_WAIT, ARMS_REFRESH_ARMOR_SET, ARMS_REFRESH_NEXT,
    ARMS_REFRESH_DONE
};

/* One step of loading the weapon and armor models. A step that goes on at once calls the function again. */
static inline int MenuEquip_RefreshModelsStep(int *state, int step, EvGameState *prevCtrl, int total, int ret)
{
    switch (step) {
    case ARMS_REFRESH_START:
        g_TkMn2ArmsRefreshIndex = -1;
        /* fallthrough */
    case ARMS_REFRESH_FIRST:
        *state = ARMS_REFRESH_NEXT;
        /* fallthrough */
    case ARMS_REFRESH_NEXT:
        g_TkMn2ArmsRefreshIndex++;
        if (g_TkMn2ArmsRefreshIndex < total) {
            Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
            int id = AtelGetBoundPcId(actor);
            int isMember = 0;

            if (actor->bindingType == ATEL_BIND_CHARACTER && actor->character != 0) {
                isMember = 1;
                if (id < 0 || id >= 7) {
                    isMember = 0;
                }
            }
            if (isMember) {
                *state = ARMS_REFRESH_WEAPON;
                return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_WEAPON, prevCtrl, total, ret);
            } else {
                return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_NEXT, prevCtrl, total, ret);
            }
        } else {
            return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_DONE, prevCtrl, total, ret);
        }
    case ARMS_REFRESH_WEAPON:
        return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_WEAPON_READ, prevCtrl, total, ret);
    case ARMS_REFRESH_WEAPON_READ: {
        Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
        int id = AtelGetBoundPcId(actor);
        if (!(actor->attachmentMask & 1) || g_TkMenuEquipCharWeaponIds[id] == TkMenuGetWeapon(id)) {
            return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_ARMOR_READ, prevCtrl, total, ret);
        }
        if (actor->attachments.bindings.parts.characters[0] != 0) {
            TkCh_Dispose(actor->attachments.bindings.parts.characters[0]);
        }
        ChN_DataDispose(actor->attachments.modelIds[0], 0);
        actor->attachments.bindings.parts.characters[0] = 0;
        actor->attachments.modelIds[0] = MsGetSaveChrWeaponModel(id);
        Ch_DataRead(actor->attachments.modelIds[0]);
        *state = ARMS_REFRESH_WEAPON_WAIT;
    }
    case ARMS_REFRESH_WEAPON_WAIT: {
        Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
        if (Ch_DataReadSync(actor->attachments.modelIds[0]) == 1) {
            break;
        }
        return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_WEAPON_SET, prevCtrl, total, ret);
    }
    case ARMS_REFRESH_WEAPON_SET: {
        Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
        Chr *model = TkCh_Allocate(actor->attachments.modelIds[0]);
        actor->attachments.bindings.parts.characters[0] = model;
        Ch_SoundSetId(model, 0xF);
        TkCh_BindToElem(actor->bindingId, actor->attachments.bindings.parts.characters[0], actor->character, actor->attachments.bindings.parts.elementIds[0], 0);
        Ch_EnClip(actor->attachments.bindings.parts.characters[0], actor->attachments.clipFlags[0].enabled);
        Ch_Vu1SetClipmode(actor->attachments.bindings.parts.characters[0], actor->attachments.clipFlags[0].mode);
        return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_ARMOR_READ, prevCtrl, total, ret);
    }
    case ARMS_REFRESH_ARMOR_READ: {
        Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
        int id = AtelGetBoundPcId(actor);
        if (actor->attachmentMask & 2) {
            if (g_TkMenuEquipCharArmorIds[id] != TkMenuGetArmor(id)) {
                if (actor->attachments.bindings.parts.characters[1] != 0) {
                    TkCh_Dispose(actor->attachments.bindings.parts.characters[1]);
                }
                if (actor->attachments.modelIds[1] != 0) {
                    ChN_DataDispose(actor->attachments.modelIds[1], 0);
                }
                actor->attachments.bindings.parts.characters[1] = 0;
                actor->attachments.modelIds[1] = MsGetSaveChrArmorModel(id);
                if (actor->attachments.modelIds[1] != 0) {
                    Ch_DataRead(actor->attachments.modelIds[1]);
                    *state = ARMS_REFRESH_ARMOR_WAIT;
                    break;
                }
            }
        }
        return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_NEXT, prevCtrl, total, ret);
    }
    case ARMS_REFRESH_ARMOR_WAIT: {
        Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
        if (Ch_DataReadSync(actor->attachments.modelIds[1]) == 1) {
            break;
        }
        return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_ARMOR_SET, prevCtrl, total, ret);
    }
    case ARMS_REFRESH_ARMOR_SET: {
        Actor *actor = AtelGetBasicWork(g_TkMn2ArmsRefreshIndex);
        Chr *model = TkCh_Allocate(actor->attachments.modelIds[1]);
        actor->attachments.bindings.parts.characters[1] = model;
        Ch_SoundSetId(model, 0xF);
        TkCh_BindToElem(actor->bindingId, actor->attachments.bindings.parts.characters[1], actor->character, actor->attachments.bindings.parts.elementIds[1], 1);
        Ch_EnClip(actor->attachments.bindings.parts.characters[1], actor->attachments.clipFlags[1].enabled);
        Ch_Vu1SetClipmode(actor->attachments.bindings.parts.characters[1], actor->attachments.clipFlags[1].mode);
        return MenuEquip_RefreshModelsStep(state, ARMS_REFRESH_NEXT, prevCtrl, total, ret);
    }
    case ARMS_REFRESH_DONE:
        ret = 1;
        break;
    }
    AtelSetCurrentCtrl(prevCtrl);
    return ret;
}

int TkMn2ArmsRefreshArms(int *state)
{
    int ret = 0;
    EvGameState *prevCtrl = AtelChangeCurrentCtrl(0);
    int total = AtelGetTotalActorNumber2();

    return MenuEquip_RefreshModelsStep(state, *state, prevCtrl, total, ret);
}
extern int g_TkMenuEquipOldGear;

/* Texts for TkMn2ArmsMes, named after their use here */
enum {
    EQUIP_TEXT_LOSES_HP = 0xE, EQUIP_TEXT_LOSES_MP = 0xF, EQUIP_TEXT_LOSES_BOTH = 0x10, EQUIP_TEXT_YES = 0x11, EQUIP_TEXT_NO = 0x12
};

/* Steps of TkMenuCtrlEquip, in order from 0: first weapon or armor (KIND), then the piece (LIST). Those with a number do little or nothing before the next one. */
enum {
    EQUIP_MENU_START, EQUIP_MENU_FADE_IN, EQUIP_MENU_WAIT_MODELS, EQUIP_MENU_BEGIN, EQUIP_MENU_RESTART_COMMAND,
    EQUIP_MENU_BEGIN_2, EQUIP_MENU_BEGIN_3, EQUIP_MENU_BACK, EQUIP_MENU_KIND_ENTER, EQUIP_MENU_KIND_ENTER_2, EQUIP_MENU_KIND,
    EQUIP_MENU_KIND_CHOSEN, EQUIP_MENU_KIND_CHOSEN_2, EQUIP_MENU_KIND_LEFT, EQUIP_MENU_KIND_LEFT_2, EQUIP_MENU_LIST_OPEN,
    EQUIP_MENU_LIST_RESTART, EQUIP_MENU_LIST_ENTER, EQUIP_MENU_LIST_ENTER_2, EQUIP_MENU_LIST, EQUIP_MENU_LIST_CHOSEN,
    EQUIP_MENU_ASK, EQUIP_MENU_ANSWER, EQUIP_MENU_DO, EQUIP_MENU_EQUIPPED, EQUIP_MENU_EQUIPPED_2, EQUIP_MENU_LIST_LEFT,
    EQUIP_MENU_LIST_LEFT_2, EQUIP_MENU_CLOSE, EQUIP_MENU_CLOSE_2, EQUIP_MENU_END
};

/* The character on the screen puts on what is chosen in the list. */
static inline void equipChosenGear(void)
{
    int chr = TkMenuGetCurrentPlayer();
    int isArmor = MenuEquip_IsArmorMode();
    MenuListRow *row = SYS_TBL;
    int item;

    row += g_TkMenuEquipWeaponWindow->results[0];
    item = (row->id != 0) ? row->id : MENU_GEAR_NONE;
    MsEquipSaveWeapon(chr, isArmor, item);
    TkMsSetSaveParam(chr);
    g_TkMenuEquipKeptHP[chr] = TkMenuGetHP(chr);
    g_TkMenuEquipKeptMP[chr] = TkMenuGetMP(chr);
}

void TkMenuCtrlEquip(V5Proc *task)
{
    int pad;
    int trg;
    int rep;
    int *state;
    int step;

    pad = TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    Menu_CursorEase(0, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos);
    g_TkMenuEquipFade += g_TkMenuEquipFadeStep;
    if (g_TkMenuEquipFade > MENU_RATIO_ONE) {
        g_TkMenuEquipFade = MENU_RATIO_ONE;
    }
    if (g_TkMenuEquipFade < 0) {
        g_TkMenuEquipFade = 0;
    }
    step = task->state;
    state = &task->state;
again:
    switch (step) {
    case EQUIP_MENU_START:
        if (g_TkMenuEquipIsArmor != 0) {
            g_TkMenuEquipAbilityGear = TkMenuGetArmor(TkMenuGetCurrentPlayer());
        } else {
            g_TkMenuEquipAbilityGear = TkMenuGetWeapon(TkMenuGetCurrentPlayer());
        }
        step = EQUIP_MENU_FADE_IN;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case EQUIP_MENU_FADE_IN:
        if (g_TkMenuEquipFade < MENU_RATIO_ONE) {
            break;
        }
        *state = EQUIP_MENU_WAIT_MODELS;
        break;
    case EQUIP_MENU_WAIT_MODELS:
        if (AtelCheckCallbackQue(0) != 0) {
            break;
        }
        *state = EQUIP_MENU_BEGIN;
        step = EQUIP_MENU_BEGIN;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case EQUIP_MENU_RESTART_COMMAND:
        TkMenuRestartSubCmdWindow2();
        *state = EQUIP_MENU_BEGIN_2;
        break;
    case EQUIP_MENU_BEGIN:
        *state = EQUIP_MENU_BEGIN_2;
        break;
    case EQUIP_MENU_BEGIN_2:
        *state = EQUIP_MENU_BEGIN_3;
        break;
    case EQUIP_MENU_BACK:
        TkMenuSetHelpMessage(TkMenuMainHelp(TK_OPTION_EQUIP));
        *state = EQUIP_MENU_KIND_ENTER;
        break;
    case EQUIP_MENU_BEGIN_3:
        *state = EQUIP_MENU_KIND_ENTER;
        break;
    case EQUIP_MENU_KIND_ENTER:
        *state = EQUIP_MENU_KIND_ENTER_2;
        break;
    case EQUIP_MENU_KIND_ENTER_2:
        *state = EQUIP_MENU_KIND;
        break;
    case EQUIP_MENU_KIND:
        if (g_TkMenuEquipIsArmor != 0) {
            g_TkMenuEquipAbilityGear = TkMenuGetArmor(TkMenuGetCurrentPlayer());
        } else {
            g_TkMenuEquipAbilityGear = TkMenuGetWeapon(TkMenuGetCurrentPlayer());
        }
        if (trg & OP_PAD_CROSS) {
            PLAY_SE(MENU_SE_CANCEL);
            *state = EQUIP_MENU_KIND_LEFT;
            break;
        }
        if (trg & OP_PAD_CIRCLE) {
            PLAY_SE(MENU_SE_CURSOR);
            *state = EQUIP_MENU_KIND_CHOSEN;
            break;
        }
        if (rep & (OP_PAD_UP | OP_PAD_DOWN)) {
            PLAY_SE(MENU_SE_CURSOR);
            g_TkMenuEquipIsArmor = (g_TkMenuEquipIsArmor == 0);
            break;
        }
        if (TkMenuGetPlayerListMax() < 2) {
            break;
        }
        if (TkMenuGetPlayerSwitchEnabled() == 0) {
            break;
        }
        if ((rep & OP_PAD_L1) && pad == OP_PAD_L1) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkMenuSetPrevPlayer();
            break;
        }
        if ((rep & OP_PAD_R1) && pad == OP_PAD_R1) {
            SndSepPlaySimple(MENU_SE_CANCEL);
            TkMenuSetNextPlayer();
            break;
        }
        break;
    case EQUIP_MENU_KIND_CHOSEN:
        *state = EQUIP_MENU_KIND_CHOSEN_2;
        /* fallthrough */
    case EQUIP_MENU_KIND_CHOSEN_2:
        *state = EQUIP_MENU_LIST_OPEN;
        break;
    case EQUIP_MENU_KIND_LEFT:
        *state = EQUIP_MENU_KIND_LEFT_2;
        break;
    case EQUIP_MENU_KIND_LEFT_2:
        *state = EQUIP_MENU_CLOSE;
        break;
    case EQUIP_MENU_LIST_OPEN: {
        int isArmor = MenuEquip_IsArmorMode();
        MenuEquip_OpenWeaponWindow(TkMenuGetCurrentPlayer(), isArmor);
        g_TkMenuEquipListOpen = 1;
        *state = EQUIP_MENU_LIST_ENTER;
        break;
    }
    case EQUIP_MENU_LIST_RESTART:
        TkMenuEquipClearWindow();
        *state = EQUIP_MENU_LIST_ENTER;
        break;
    case EQUIP_MENU_LIST_ENTER:
        *state = EQUIP_MENU_LIST_ENTER_2;
        break;
    case EQUIP_MENU_LIST_ENTER_2:
        *state = EQUIP_MENU_LIST;
        break;
    case EQUIP_MENU_LIST:
        MenuEquip_PickItem();
        if (g_TkMenuEquipWeaponWindow->selectionStep > 0) {
            *state = EQUIP_MENU_LIST_CHOSEN;
            break;
        }
        if (g_TkMenuEquipWeaponWindow->selectionStep < 0) {
            *state = EQUIP_MENU_LIST_LEFT;
        }
        break;
    case EQUIP_MENU_LIST_CHOSEN: {
        int chr = TkMenuGetCurrentPlayer();
        int isArmor;
        int item;
        int loss;
        u8 *yes;
        u8 *no;
        u8 *message;
        MenuListRow *row;

        switch (g_TkMenuEquipIsArmor) {
        case 0:
            g_TkMenuEquipOldGear = TkMenuGetWeapon(chr);
            break;
        case 1:
            g_TkMenuEquipOldGear = TkMenuGetArmor(chr);
            break;
        }
        isArmor = MenuEquip_IsArmorMode();
        row = SYS_TBL;
        row += g_TkMenuEquipWeaponWindow->results[0];
        item = (row->id != 0) ? row->id : MENU_GEAR_NONE;
        MsEquipSaveWeapon(chr, isArmor, item);
        TkMsSetSaveParam(chr);
        printf(g_TkMenuEquipKeepHpFmt, g_TkMenuEquipKeptHP[chr]);
        printf(g_TkMenuEquipNowHpFmt, TkMenuGetHP(chr));
        loss = 0;
        if (g_TkMenuEquipKeptHP[chr] > TkMenuGetHP(chr)) {
            loss |= EQUIP_LOSES_HP;
        }
        if (g_TkMenuEquipKeptMP[chr] > TkMenuGetMP(chr)) {
            loss |= EQUIP_LOSES_MP;
        }
        printf(g_TkMenuEquipMaskFmt, loss);
        yes = TkMn2ArmsMes(EQUIP_TEXT_YES);
        no = TkMn2ArmsMes(EQUIP_TEXT_NO);
        switch (loss) {
        case EQUIP_LOSES_HP:
            message = TkMn2ArmsMes(EQUIP_TEXT_LOSES_HP);
            break;
        case EQUIP_LOSES_MP:
            message = TkMn2ArmsMes(EQUIP_TEXT_LOSES_MP);
            break;
        case EQUIP_LOSES_HP | EQUIP_LOSES_MP:
            message = TkMn2ArmsMes(EQUIP_TEXT_LOSES_BOTH);
            break;
        default:
            step = EQUIP_MENU_DO;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        MsEquipSaveWeapon(chr, isArmor, g_TkMenuEquipOldGear);
        TkMsSetSaveParam(chr);
        TkMenuSetHP(chr, g_TkMenuEquipKeptHP[chr]);
        TkMenuSetMP(chr, g_TkMenuEquipKeptMP[chr]);
        TkMenuOpenSubCmdWindow(message, yes, no);
        step = EQUIP_MENU_ASK;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    }
    case EQUIP_MENU_ASK:
        *state = EQUIP_MENU_ANSWER;
        /* fallthrough */
    case EQUIP_MENU_ANSWER: {
        Task *yesNo = TOMenuGetYesNoWindow();
        if (yesNo != 0) {
            if (yesNo->selectionStep < 0) {
                TOMenuCloseYesNoWindow();
                step = EQUIP_MENU_LIST_RESTART;
                goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            if (yesNo->selectionStep != 0) {
                int choice = yesNo->results[0];
                TOMenuCloseYesNoWindow();
                switch (choice) {
                case ANSWER_YES:
                    step = EQUIP_MENU_DO;
                    goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
                case ANSWER_NO:
                    step = EQUIP_MENU_LIST_RESTART;
                    goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
                }
            }
            break;
        }
        printf(g_TkMenuEquipNoWindowMsg);
        break;
    }
    case EQUIP_MENU_DO:
        equipChosenGear();
        step = EQUIP_MENU_EQUIPPED;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case EQUIP_MENU_EQUIPPED:
        SndSepPlaySimple(MENU_SE_EQUIP);
        TkMenuEquipCloseWindow();
        *state = EQUIP_MENU_EQUIPPED_2;
        break;
    case EQUIP_MENU_LIST_LEFT:
        TkMenuEquipCloseWindow();
        *state = EQUIP_MENU_LIST_LEFT_2;
        break;
    case EQUIP_MENU_EQUIPPED_2:
        g_TkMenuEquipListOpen = 0;
        *state = EQUIP_MENU_BACK;
        break;
    case EQUIP_MENU_LIST_LEFT_2:
        g_TkMenuEquipListOpen = 0;
        *state = EQUIP_MENU_BACK;
        break;
    case EQUIP_MENU_CLOSE:
        *state = EQUIP_MENU_CLOSE_2;
        break;
    case EQUIP_MENU_CLOSE_2:
        *state = EQUIP_MENU_END;
        break;
    case EQUIP_MENU_END:
        TkMsSetSaveParamAll();
        AtelRegistCallbackQue2(0, TkMn2ArmsRefreshArms, g_TkMenuEquipModelQueueName);
        TkMenuMainSleepMenu(TK_MENU_EQUIP);
        TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
        break;
    }
}

void MenuEquip_Draw(void)
{
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    MenuStatus_DrawPage(0, 0, TkMenuGetCurrentPlayer(), 0, &g_TkMenuFaceSlideRatio, &g_TkMenuFaceSlideFromPos, &g_TkMenuFaceSlideToPos, &g_TkMenuFacePlayerPos, g_TkMenuEquipFade);
    TkMn2DrawSheetCellPlate(g_TkMenuEquipFrameRectA[0], g_TkMenuEquipFrameRectA[1], MENU_HEAD_EQUIP);
    TkMn2DrawSheetCellPlate(g_TkMenuEquipFrameRectB[0], g_TkMenuEquipFrameRectB[1], MENU_HEAD_ABILITY);
    TkMenuEquip_DrawCursor();
    MenuEquip_DrawWeaponAbilities();
    TkMn2DrawKickSyncPacket();
}

void TkMenuEquipInitScene(void) { TkMenuEquipLoadLayout(); }

void MenuEquip_Open(V5Proc *task)
{
    int i;
    int player;

    task->state = EQUIP_MENU_START;
    g_TkMenuEquipListOpen = 0;
    g_TkMenuEquipAbilityGear = MENU_GEAR_NONE;
    g_TkMenuFaceSlideRatio = 0;
    g_TkMenuFaceSlideFromPos = TkMenuGetCurrentPlayerPos();
    g_TkMenuFaceSlideToPos = TkMenuGetCurrentPlayerPos();
    g_TkMenuFacePlayerPos = TkMenuGetCurrentPlayerPos();
    for (i = 0; i < 7; i++) {
        g_TkMenuEquipCharArmorIds[i] = TkMenuGetArmor(i);
        g_TkMenuEquipCharWeaponIds[i] = TkMenuGetWeapon(i);
        g_TkMenuEquipKeptHP[i] = TkMenuGetHP(i);
        g_TkMenuEquipKeptMP[i] = TkMenuGetMP(i);
    }
    g_TkMenuEquipIsArmor = 0;
    player = TkMenuGetCurrentPlayer();
    MenuWeapon_BuildKindList(player, MenuEquip_IsArmorMode());
    g_TkMenuEquipFadeStep = MENU_RATIO_STEP(12);
    g_TkMenuEquipFade = 0;
    TkMn2SeqStartScene(g_TkMenuEquipSeqScene0);
    TkMn2SeqStartScene(g_TkMenuEquipSeqScene11);
    TkMn2SeqStartScene(g_TkMenuEquipSeqScene20);
}

void TkMenuEquipStopScenes(void)
{
    TkMn2SeqStopScene(g_TkMenuEquipSeqScene0);
    TkMn2SeqStopScene(g_TkMenuEquipSeqScene11);
    TkMn2SeqStopScene(g_TkMenuEquipSeqScene20);
}

void MenuEquip_RemoveNop(void) {
}
