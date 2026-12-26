/* tu_257 0x2315e8-0x232c88: medium; ~Tk (config/tu_map.tsv) */
/* Customize screen of the main menu: adds an ability to a weapon or armor and pays with items. The first window lists
 * the owned gear, the second the abilities for the chosen piece with the items they need. Gear whose last ability
 * slot is taken, or that is flagged as unchangeable, is refused with a message. After the change the gear gets its
 * new name, and both names are shown if they differ. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_screens.h"
#include "ffx/message_codes.h"
#include "ffx/menu_texts.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_draw.h"

extern char g_TkMenuKaizouCloseMsg[];
extern char g_TkMenuKaizouSelCounterFmt[];
extern char g_TkMenuKaizouOkCancelMsg[];
extern char g_TkMenuKaizouSndMsg[];
extern char g_TkMenuKaizouNameBufA[];
extern char g_TkMenuKaizouNameBufB[];
void MenuKaizou_OpenListWindow(int index);
void MenuKaizou_RestartItemList(void);
void TkMenuKaizouCloseWindow2(void);

void TkMenuKaizouLoadLayout(void)
{
    TkMn2GetCommonPlate(&g_TkMn2KaizouItemPlate, g_TkMenuKaizouSeqRectKbackplt, g_TkMenuKaizouSeqColShohiplt0, g_TkMenuKaizouSeqColShohiplt1, 0, 0);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKzonmplt, g_TkMenuKaizouIconPos);
    TkMn2SeqGetRect(g_TkMenuKaizouSeqRectKmojiplt1, g_TkMenuKaizouFrameRectA);
    TkMn2SeqGetRect(g_TkMenuKaizouSeqRectKmojiplt2, g_TkMenuKaizouFrameRectB);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKabplt, g_TkMenuKaizouAbilityPos);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKsobiplt, &g_TkMenuKaizouRowsPos);
    TkMn2SeqGetRect(g_TkMenuKaizouSeqRectKscrol, g_TkMenuKaizouScrollBarRect);
    TkMn2SeqGetRect(g_TkMenuKaizouSeqRectKmojiplt3, g_TkMenuKaizouMojiPlate3Rect);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKbackplt, g_TkMn2KaizouReqFrameOfs);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKitmplt, g_TkMn2KaizouReqItemOfs);
    TkMn2SeqGetRect(g_TkMenuKaizouSeqRectKmojiplt4, g_TkMn2KaizouReqMojiPlate4Rect);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKmaru, g_TkMn2KaizouReqIconOfs);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKlshohi, g_TkMn2KaizouReqValueOfs);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKrshohi, g_TkMn2KaizouReqRemainValueOfs);
    TkMn2SeqGetPos(g_TkMenuKaizouSeqPosKsobiplt2, g_TkMenuKaizouWeaponTitlePos);
}

void MenuKaizou_AddAbility(SaveEquipment *equipment, int id) {
    int i;

    for (i = 0; i < equipment->slots; i++) {
        u16 ability = equipment->abilities[i];

        if (ability == 0 || ability == MENU_ABILITY_NONE) {
            equipment->abilities[i] = id;
            break;
        }
    }
    TkMsSetSaveParamAll();
}

void MenuKaizou_BuildItemList(int index)
{
    u8 *name;

    TkMn2BuildItemList_thunk(TK_LIST_KAIZOU, (sptr)MsGetSaveWeapon(g_MenuKaizouWeaponList[index], &name));
}

int MenuEquip_IsSelectable(int id, int viewOnly)
{
    u8 *name[4];
    SaveEquipment *equipment = MsGetSaveWeapon(id, name);

    if (equipment->occupied == 0) {
        return 0;
    }
    if ((equipment->flags >> EQUIPMENT_BIT_HIDDEN) & 1) {
        return 0;
    }
    if (viewOnly != 0) {
        return 1;
    }
    if ((equipment->flags >> EQUIPMENT_BIT_LEGEND) & 1) {
        return 0;
    }
    if ((equipment->flags >> EQUIPMENT_BIT_FIXED) & 1) {
        return 0;
    }
    return TkMn2IsLastAbilitySlotFree(equipment);
}

/* Steps of the window (MenuKaizou_Step), in order from 0: the equipment (LIST), then the ability for it (ITEMS) */
enum {
    KAIZOU_START, KAIZOU_RESTART, KAIZOU_LIST, KAIZOU_REFUSED, KAIZOU_REFUSED_WAIT, KAIZOU_ITEMS_OPEN, KAIZOU_ITEMS_RESTART,
    KAIZOU_ITEMS, KAIZOU_ITEMS_CLOSE, KAIZOU_MESSAGE, KAIZOU_MESSAGE_WAIT, KAIZOU_ASK, KAIZOU_ANSWER, KAIZOU_DO
};

/* One step of the menu. A step that goes on at once calls the function again. */
static inline void MenuKaizou_Step(Task *window, s32 *state, int step)
{
    u8 *name;

    switch (step) {
    case KAIZOU_START:
        *state = KAIZOU_LIST;
        MenuKaizou_Step(window, state, KAIZOU_LIST);
        return;
    case KAIZOU_RESTART:
        TkMenuSetHelpMessage(TkMenuMainHelp(TK_OPTION_KAIZOU));
        TkMenuRestartSelFileWindow(window);
        TMn2SetStatusBGDiff(-MENU_RATIO_STEP(12));
        *state = KAIZOU_LIST;
        MenuKaizou_Step(window, state, KAIZOU_LIST);
        return;
    case KAIZOU_LIST:
        /* EE_PROTO in this file: the original probably had no prototype here: the code keeps $v0 free for an int result. */
        EE_PROTO(int (*)(Task *), TkMenuCtrlSelFileWindow)(window);
        if (window->selectionStep > 0) {
            u8 *message;

            if (MenuEquip_IsSelectable(g_MenuKaizouWeaponList[window->selection], 0) != 0) {
                PLAY_SE(MENU_SE_CURSOR);
                MenuKaizou_Step(window, state, KAIZOU_ITEMS_OPEN);
                return;
            } else {
                SaveEquipment *equipment;

                PLAY_SE(MENU_SE_ERROR);
                equipment = MsGetSaveWeapon(g_MenuKaizouWeaponList[window->selection], &message);
                if (((equipment->flags >> EQUIPMENT_BIT_LEGEND) & 1) || ((equipment->flags >> EQUIPMENT_BIT_FIXED) & 1)) {
                    message = TOMenuGetSummonMes(KAIZOU_TEXT_FIXED);
                } else {
                    message = TOMenuGetSummonMes(KAIZOU_TEXT_NO_SLOT);
                }
                TkMenuOpenSubCmdWindow(message, 0, 0);
                TOMenuGetYesNoWindow()->layer = 4;
                MenuKaizou_Step(window, state, KAIZOU_REFUSED);
                return;
            }
        }
        return;
    case KAIZOU_REFUSED:
        *state = KAIZOU_REFUSED_WAIT;
        return;
    case KAIZOU_REFUSED_WAIT: {
        Task *yesNo = TOMenuGetYesNoWindow();

        if (yesNo != 0 && yesNo->selectionStep != 0) {
            EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
            *state = KAIZOU_RESTART;
        }
        return;
    }
    case KAIZOU_ITEMS_OPEN:
        TMn2SetStatusBGDiff(MENU_RATIO_STEP(12));
        MenuKaizou_OpenListWindow(window->selection);
        *state = KAIZOU_ITEMS;
        return;
    case KAIZOU_ITEMS_RESTART:
        MenuKaizou_RestartItemList();
        MenuKaizou_BuildItemList(window->selection);
        *state = KAIZOU_ITEMS;
        return;
    case KAIZOU_ITEMS:
        if (g_MenuKaizouItemWindow->selectionStep < 0) {
            *state = KAIZOU_ITEMS_CLOSE;
            return;
        }
        if (g_MenuKaizouItemWindow->selectionStep != 0) {
            MenuListRow *row = SYS_TBL;
            u8 *message;

            row += g_MenuKaizouItemWindow->selection;
            TkMn2SetMacroParam(1, MACRO_ARG_COMMAND, row->id);
            switch (row->state) {
            case TK_ROW_KAIZOU:
                PLAY_SE(MENU_SE_CURSOR);
                MenuKaizou_Step(window, state, KAIZOU_ASK);
                return;
            case TK_ROW_KAIZOU_TOO_FEW:
                message = TOMenuGetSummonMes(SUMMON_TEXT_TOO_FEW_ITEMS);
                break;
            case TK_ROW_KAIZOU_WEAKER:
                message = TOMenuGetSummonMes(KAIZOU_TEXT_WEAKER);
                break;
            case TK_ROW_KAIZOU_NO_SLOT:
                message = TOMenuGetSummonMes(KAIZOU_TEXT_NO_SLOT);
                break;
            case TK_ROW_KAIZOU_PRESENT:
            case TK_ROW_KAIZOU_13:
            default:
                message = TOMenuGetSummonMes(KAIZOU_TEXT_PRESENT);
                break;
            }
            PLAY_SE(MENU_SE_ERROR);
            TkMenuOpenSubCmdWindow(message, 0, 0);
            TOMenuGetYesNoWindow()->layer = 4;
            MenuKaizou_Step(window, state, KAIZOU_MESSAGE);
            return;
        }
        return;
    case KAIZOU_ITEMS_CLOSE:
        TkMn2SeqStopScene(g_TkMenuKaizouSeqScene23);
        TkMenuKaizouCloseWindow2();
        TkMn2InitStatusBG();
        *state = KAIZOU_RESTART;
        return;
    case KAIZOU_MESSAGE:
        *state = KAIZOU_MESSAGE_WAIT;
        return;
    case KAIZOU_MESSAGE_WAIT: {
        Task *yesNo = TOMenuGetYesNoWindow();

        if (yesNo != 0 && yesNo->selectionStep != 0) {
            EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
            *state = KAIZOU_ITEMS_RESTART;
        }
        return;
    }
    case KAIZOU_ASK: {
        u8 *message = TOMenuGetSummonMes(KAIZOU_TEXT_ASK);
        u8 *yes = TOMenuGetSummonMes(SUMMON_TEXT_YES);
        u8 *no = TOMenuGetSummonMes(SUMMON_TEXT_NO);
        Task *yesNo;

        TkMenuOpenSubCmdWindow(message, yes, no);
        yesNo = TOMenuGetYesNoWindow();
        yesNo->layer = 4;
        yesNo->playSound = 0;
        *state = KAIZOU_ANSWER;
        return;
    }
    case KAIZOU_ANSWER: {
        Task *yesNo = TOMenuGetYesNoWindow();

        if (yesNo->selectionStep < 0) {
            printf(g_TkMenuKaizouCloseMsg);
            printf(g_TkMenuKaizouSelCounterFmt, yesNo->selectionStep);
            EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
            *state = KAIZOU_ITEMS_RESTART;
        } else if (yesNo->selectionStep != 0) {
            int selection;

            printf(g_TkMenuKaizouSelCounterFmt, yesNo->selectionStep);
            selection = yesNo->selection;
            TOMenuCloseYesNoWindow();
            if (selection == ANSWER_YES) {
                MenuKaizou_Step(window, state, KAIZOU_DO);
                return;
            }
            PLAY_SE(MENU_SE_CURSOR);
            printf(g_TkMenuKaizouOkCancelMsg);
            *state = KAIZOU_ITEMS_RESTART;
        }
        return;
    }
    case KAIZOU_DO: {
        MenuListRow *row = SYS_TBL;
        BattleUpgrade *upgrade;
        SaveEquipment *equipment;
        u8 *message;

        row += g_MenuKaizouItemWindow->selection;
        upgrade = &TkMn2GetKaizou()[row->u.upgradeIndex];
        equipment = MsGetSaveWeapon(g_MenuKaizouWeaponList[g_MenuKaizouWeaponWindow->selection], &name);
        strcpy(g_TkMenuKaizouNameBufA, (char *)name);
        MenuKaizou_AddAbility(equipment, row->id);
        MsSetWeaponName(equipment);
        MsSaveItemUse(upgrade->materialId, -upgrade->amount);
        printf(g_TkMenuKaizouSndMsg);
        SndSepPlaySimple(MENU_SE_KAIZOU);
        MsGetSaveWeapon(g_MenuKaizouWeaponList[g_MenuKaizouWeaponWindow->selection], &name);
        strcpy(g_TkMenuKaizouNameBufB, (char *)name);
        if (strcmp(g_TkMenuKaizouNameBufB, g_TkMenuKaizouNameBufA) == 0) {
            message = TOMenuGetSummonMes(KAIZOU_TEXT_DONE);
        } else {
            message = TOMenuGetSummonMes(KAIZOU_TEXT_DONE_RENAMED);
        }
        TkMn2SetMacroParam(0, MACRO_ARG_TEXT, (sptr)g_TkMenuKaizouNameBufA);
        TkMn2SetMacroParam(2, MACRO_ARG_TEXT, (sptr)g_TkMenuKaizouNameBufB);
        TkMenuOpenSubCmdWindow(message, 0, 0);
        TOMenuGetYesNoWindow()->layer = 4;
        *state = KAIZOU_MESSAGE_WAIT;
        return;
    }
    default:
        return;
    }
}

void UpdateGearCustomizationMenuState(Task *window)
{
    TkMn2CalcStatusBGRatio();
    MenuKaizou_Step(window, &g_MenuKaizouState, g_MenuKaizouState);
}
int MenuKaizou_WeaponOwner(Task *window)
{
    u8 *name;
    SaveEquipment *equipment = MsGetSaveWeapon(g_MenuKaizouWeaponList[window->selection], &name);

    if (equipment->occupied == 0) {
        return -1;
    }
    return equipment->owner;
}

void MenuKaizou_DrawStatusBG(int level)
{
    int alpha = level >> 5;
    u32 color0;
    u32 color1;

    alpha <<= 24;
    if (alpha) {
        color0 = (g_TkMn2StatusBGColor0 & 0xFFFFFF) | alpha;
        color1 = (g_TkMn2StatusBGColor1 & 0xFFFFFF) | alpha;
        TkMn2DrawRect(0, g_TkMenuKaizouIconPos[1], MENU_SCREEN_W, MENU_SCREEN_H - g_TkMenuKaizouIconPos[1], color0, color1);
    }
}

void MenuKaizou_DrawRow(Task *window, int x, int y, int index, int mode)
{
    u8 *name[4];
    SaveEquipment *equipment;
    int dim;

    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index < 0 || index >= window->itemCount) {
        return;
    }
    TkMn2DrawShapeByKind(x, y, MENU_ROW_EQUIP);
    TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
    equipment = MsGetSaveWeapon(g_MenuKaizouWeaponList[index], name);
    if (equipment->occupied == 0) {
        return;
    }
    if ((equipment->flags >> EQUIPMENT_BIT_HIDDEN) & 1) {
        return;
    }
    dim = MenuEquip_IsSelectable(g_MenuKaizouWeaponList[index], 0) == 0;
    TkMn2DrawMenuWeapon(g_MenuKaizouWeaponList[index], x, y, dim);
}

void MenuKaizou_DrawRows(Task *window, int mode, int firstRow, int x, int y)
{
    int i;

    x += g_TkMenuKaizouRowsPos.x;
    y += g_TkMenuKaizouRowsPos.y;
    for (i = -1; i < 10; i++) {
        MenuKaizou_DrawRow(window, x, y, i + firstRow, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
    }
}

void MenuKaizou_DrawWeaponAbilities(int index)
{
    u8 *name[4];
    SaveEquipment *equipment = MsGetSaveWeapon(g_MenuKaizouWeaponList[index], name);
    int x;
    int y;
    int slot;

    if (equipment->occupied == 0) {
        return;
    }
    x = g_TkMenuKaizouAbilityPos[0];
    y = g_TkMenuKaizouAbilityPos[1];
    for (slot = 0; slot < equipment->slots; slot++, y += MENU_LIST_ROW_H) {
        TkMn2DrawShapeByKind(x, y, MENU_ROW_ABILITY);
        TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
    }
    x = g_TkMenuKaizouAbilityPos[0];
    y = g_TkMenuKaizouAbilityPos[1];
    for (slot = 0; slot < 4; slot++, y += MENU_LIST_ROW_H) {
        u16 id = equipment->abilities[slot];

        if (id != 0 && id != MENU_ABILITY_NONE) {
            TkMenuDrawMenuAbility(id, x, y, 0);
        }
    }
}

void MenuKaizou_DrawCursor(Task *window, int x, int y) { TkMn2DrawHandCursor(x, y + ((window->selection - window->firstRow) << 5), 0); }

void MenuKaizou_Draw(Task *window)
{
    s16 y;

    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMenuGetCurrentPlayer();
    y = g_TkMenuKaizouRowsPos.y;
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_NONE, window->transition);
        MenuKaizou_DrawRows(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_IN, window->transition);
        MenuKaizou_DrawRows(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_OUT, window->transition);
        MenuKaizou_DrawRows(window, TK_WIPE_OUT, window->targetRow, 0, -(window->transition * 9 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    y = g_TkMenuKaizouRowsPos.y;
    MenuKaizou_DrawCursor(window, g_TkMenuKaizouRowsPos.x + 0xC, y + 1);
    TkMn2DrawVertBar(g_TkMenuKaizouScrollBarRect[0], g_TkMenuKaizouScrollBarRect[1], g_TkMenuKaizouScrollBarRect[2], g_TkMenuKaizouScrollBarRect[3], window->firstRow, window->extent, window->itemCount);
    TkMn2DrawSheetCellPlate(g_TkMenuKaizouFrameRectB[0], g_TkMenuKaizouFrameRectB[1], MENU_HEAD_ABILITY);
    TkMn2DrawSheetCellPlate(g_TkMenuKaizouFrameRectA[0], g_TkMenuKaizouFrameRectA[1], MENU_HEAD_EQUIP);
    MenuKaizou_DrawStatusBG(TkMn2GetStatusBG());
    MenuKaizou_DrawWeaponAbilities(window->selection);
    TkMn2DrawChrStatusPlate(g_TkMenuKaizouIconPos[0], g_TkMenuKaizouIconPos[1], MenuKaizou_WeaponOwner(window));
    TkMn2DrawKickSyncPacket();
}

int MenuKaizou_WindowCanClose(Task *window) { return 1; }

void MenuKaizou_ResetState(Task *window) {
    g_MenuKaizouState = KAIZOU_START;
}

int MenuKaizou_IsSelectable(Task *window, int index, int action) {
    return MenuEquip_IsSelectable(g_MenuKaizouWeaponList[index], 1) != 0;
}

void MenuKaizou_OpenWindow(void)
{
    Task *window = TkMenuMainAllocWindow();

    window->layer = 1;
    window->selection = 0;
    window->firstRow = 0;
    window->targetRow = 0;
    window->onRegister = MenuKaizou_ResetState;
    window->update = UpdateGearCustomizationMenuState;
    window->draw = MenuKaizou_Draw;
    window->canClose = MenuKaizou_WindowCanClose;
    window->check = MenuKaizou_IsSelectable;
    window->owner = 1;
    window->requiredSelections = 1;
    window->itemCount = g_MenuKaizouWeaponCount;
    window->group = 3;
    window->playSound = 0;
    window->extent = 9;
    TkMenuMainRegistWindow(window);
    g_MenuKaizouWeaponWindow = window;
}

void MenuKaizou_RestartWeaponList(void) {
    if (g_MenuKaizouWeaponWindow) {
        TkMenuRestartSelFileWindow(g_MenuKaizouWeaponWindow);
    }
}

void TkMenuKaizouCloseWindow(void) {
    if (g_MenuKaizouWeaponWindow) {
        g_MenuKaizouWeaponWindow->closeRequested = 1;
        g_MenuKaizouWeaponWindow = 0;
    }
}

void MenuKaizou_ListWindowCtrl(Task *window) {
    TkMenuCtrlSelFileWindow(window);
    TkMn2DrawSelItemsHelp(window);
}

int MenuKaizou_ItemUsable(Task *window, int index, int action)
{
    MenuListRow *row = SYS_TBL;

    row += index;
    return row->u.upgradeIndex != MENU_UPGRADE_NONE;
}
void MenuKaizou_DrawWeaponTitle(int x, int y, int index)
{
    u8 *name[4];

    MsGetSaveWeapon(g_MenuKaizouWeaponList[index], name);
    TkMn2DrawShapeByKind(x, y, MENU_ROW_EQUIP);
    TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
    TkMn2DrawMesL(x + 0x1D, y + 1, name[0], 0);
}

void MenuKaizouItem_DrawRow(Task *window, int x, int y, int index, int mode)
{
    if (mode == TK_WIPE_NONE) {
        y -= window->transition / (MENU_RATIO_ONE / MENU_LIST_ROW_H);
    }
    if (index >= 0 && index < window->itemCount) {
        MenuListRow *row = SYS_TBL;

        row += index;
        TkMn2DrawShapeByKind(x, y, MENU_ROW_ABILITY);
        TkMn2DrawShapeXY(x + g_TkMenuWeaponAbilityIconOfs[0] + 0x58, y + g_TkMenuWeaponAbilityIconOfs[1], MENU_SHAPE_ROW_LINE_A2);
        if (row->u.upgradeIndex != MENU_UPGRADE_NONE) {
            int dim;
            int type = row->state;

            dim = 1;
            if (type >= 9) {
                dim = 0;
                if (type != TK_ROW_KAIZOU) {
                    dim = 1;
                }
            }
            TkMenuDrawMenuAbility(row->id, x, y, dim);
        }
    }
}

void MenuKaizouItem_DrawCursor(Task *window, int x, int y) { TkMn2DrawHandCursor(x, y + ((window->selection - window->firstRow) << 5), 0); }

void MenuKaizouItem_DrawRows(Task *window, int mode, int firstRow, int x, int y)
{
    int i;

    x += g_TkMenuKaizouRowsPos.x;
    y += g_TkMenuKaizouRowsPos.y;
    for (i = -1; i < 10; i++) {
        MenuKaizouItem_DrawRow(window, x, y, i + firstRow, mode);
        TkMn2DrawKickSyncPacket2();
        y += MENU_LIST_ROW_H;
    }
}

void DrawGearCustomizationMenu(Task *window)
{
    MenuListRow *list = SYS_TBL;
    MenuListRow *row;
    int item, cost;
    int y;

    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    row = &list[window->selection];
    if (row->u.upgradeIndex != MENU_UPGRADE_NONE) {
        BattleUpgrade *upgrade = &TkMn2GetKaizou()[row->u.upgradeIndex];
        item = upgrade->materialId;
        cost = upgrade->amount;
    } else {
        item = -1;
        cost = 100;
    }
    if (item >= 0) {
        TkMn2ItemRequireWindow(g_TkMn2KaizouItemPlate.rect[0], g_TkMn2KaizouItemPlate.rect[1], item, cost, 0);
        TkMn2DrawSheetCellPlate(g_TkMenuKaizouMojiPlate3Rect[0], g_TkMenuKaizouMojiPlate3Rect[1], MENU_HEAD_NEEDED_ITEM);
    }
    TkMenuGetCurrentPlayer();
    TkMn2DrawSheetCellPlate(g_TkMenuKaizouFrameRectA[0], g_TkMenuKaizouFrameRectA[1], MENU_HEAD_ABILITY);
    y = g_TkMenuKaizouRowsPos.y;
    if (window->firstRow == window->targetRow) {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_NONE, window->transition);
        MenuKaizouItem_DrawRows(window, TK_WIPE_NONE, window->firstRow, 0, -MENU_LIST_ROW_H);
    } else {
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_IN, window->transition);
        MenuKaizouItem_DrawRows(window, TK_WIPE_IN, window->firstRow, 0, -MENU_LIST_ROW_H);
        TkMn2DrawScissorWipeY(y, 9 * MENU_LIST_ROW_H, TK_WIPE_OUT, window->transition);
        MenuKaizouItem_DrawRows(window, TK_WIPE_OUT, window->targetRow, 0, -(window->transition * 9 * MENU_LIST_ROW_H) / MENU_RATIO_ONE - MENU_LIST_ROW_H);
    }
    TkMn2DrawScissorClear();
    y = g_TkMenuKaizouRowsPos.y;
    MenuKaizouItem_DrawCursor(window, g_TkMenuKaizouRowsPos.x + 0xC, y + 1);
    TkMn2DrawVertBar(g_TkMenuKaizouScrollBarRect[0], g_TkMenuKaizouScrollBarRect[1], g_TkMenuKaizouScrollBarRect[2], g_TkMenuKaizouScrollBarRect[3], window->firstRow, window->extent, window->itemCount);
    MenuKaizou_DrawWeaponTitle(g_TkMenuKaizouWeaponTitlePos[0], g_TkMenuKaizouWeaponTitlePos[1], g_MenuKaizouWeaponWindow->selection);
    TkMn2DrawKickSyncPacket();
}

int MenuKaizou_ListWindowCanClose(Task *window) { return 1; }

void MenuKaizou_ListWindowInit(Task *window) { window->state = 0; }

void MenuKaizou_OpenListWindow(int index)
{
    Task *window = TkMenuMainAllocWindow();

    MenuKaizou_BuildItemList(index);
    window->data.upgradeList.index = index;
    window->layer = 3;
    window->selection = 0;
    window->firstRow = 0;
    window->targetRow = 0;
    window->onRegister = MenuKaizou_ListWindowInit;
    window->update = MenuKaizou_ListWindowCtrl;
    window->draw = DrawGearCustomizationMenu;
    window->canClose = MenuKaizou_ListWindowCanClose;
    window->check = MenuKaizou_ItemUsable;
    window->owner = 2;
    window->requiredSelections = 1;
    window->itemCount = TkMn2GetListCount();
    window->group = 3;
    window->playSound = 0;
    window->extent = 9;
    TkMenuMainRegistWindow(window);
    TkMn2SeqStartScene(g_TkMenuKaizouSeqScene23);
    g_MenuKaizouItemWindow = window;
}

void MenuKaizou_RestartItemList(void) {
    if (g_MenuKaizouItemWindow) {
        TkMenuRestartSelFileWindow(g_MenuKaizouItemWindow);
    }
}

void TkMenuKaizouCloseWindow2(void) {
    if (g_MenuKaizouItemWindow) {
        g_MenuKaizouItemWindow->closeRequested = 1;
        g_MenuKaizouItemWindow = 0;
    }
}

/* Steps of TkMenuCtrlKaizou, in order from 0; the work is done in the window */
enum {
    KAIZOU_MENU_OPEN, KAIZOU_MENU_RUN, KAIZOU_MENU_CLOSE, KAIZOU_MENU_CLOSE_2, KAIZOU_MENU_END
};

void TkMenuCtrlKaizou(V5Proc *task)
{
    s32 *state = &task->state;

    TOMenuGetControlPad();
    TOMenuGetControlPadRep();
    TOMenuGetControlPadTrg();
    switch (*state) {
    case KAIZOU_MENU_OPEN:
        MenuKaizou_OpenWindow();
        *state = KAIZOU_MENU_RUN;
    case KAIZOU_MENU_RUN:
        if (g_MenuKaizouWeaponWindow->selectionStep < 0) {
            *state = KAIZOU_MENU_CLOSE;
        }
        break;
    case KAIZOU_MENU_CLOSE:
        *state = KAIZOU_MENU_CLOSE_2;
    case KAIZOU_MENU_CLOSE_2:
        *state = KAIZOU_MENU_END;
    case KAIZOU_MENU_END:
        TkMenuMainSleepMenu(TK_MENU_KAIZOU);
        TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
        break;
    }
}

void MenuKaizou_DrawEmptyPacket(void) { TkVU1SyncPath_thunk(); TkMn2DrawInitPacket(); TkMn2DrawKickSyncPacket(); }

void MenuKaizou_InitScene(void) { TkMenuKaizouLoadLayout(); }

void MenuKaizou_InitList(V5Proc *task)
{
    s32 count;
    u8 *name;
    int i;

    task->state = KAIZOU_MENU_OPEN;
    g_MenuKaizouWeaponList = MsGetSaveWeaponList(-1, -1, 0, &count);
    for (i = count - 1; i > 0; i--) {
        if (MsGetSaveWeapon(g_MenuKaizouWeaponList[i], &name)->occupied != 0) {
            i++;
            break;
        }
    }
    g_MenuKaizouWeaponCount = i;
    TkMn2InitStatusBG();
    TkMn2SeqStartScene(g_TkMenuKaizouSeqScene0);
    TkMn2SeqStartScene(g_TkMenuKaizouSeqScene21);
}

void MenuKaizou_Exit(void) {
    TkMsSetSaveParamAll();
    TkMenuKaizouCloseWindow();
    AtelRegistCallbackQue2(0, TkMn2ArmsRefreshArms, g_TkMenuKaizouModelQueueName);
    TkMn2InitStatusBG();
    TkMn2SeqStopScene(g_TkMenuKaizouSeqScene0);
    TkMn2SeqStopScene(g_TkMenuKaizouSeqScene21);
    TkMn2SeqStopScene(g_TkMenuKaizouSeqScene23);
}

void MenuKaizou_RemoveNop(void) {
}

int func_00232C80(void) { return 1; }
