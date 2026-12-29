/* tu_061 0x135510-0x135b90: low; unk_135510 (config/tu_map.tsv) */
/* The last Atel script functions of table 0, which the script interpreter calls by opcode; most change settings of
 * the game. They allow or forbid pause and soft reset, read the hard disk state, set the kind of sphere grid in the
 * save options and build the grid new, set the message speed, and switch the texts to English or back. One other
 * resets the save data to the start of a new game and reads the battle data. */
#include "common.h"
#include "ffx/atel_expansion.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/inventory_ids.h"
#include "ffx/menu_queue.h"

int Native_023a_SetDolby(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int mode = AtelPopStackInteger(a, ctx);
    AtelSetDolby(mode);
    return 1;
}

/* Later releases also wait for the initial battle data here. */
int Native_023d_SetStartGame(void) {
    MsSetSaveStartGame();
    MsBattleReadData();
    TkCdReadSync(0);
    return 1;
}

int Native_023e_SepLock(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int lock = AtelPopStackInteger(a, ctx);

    SndSepLock(lock);
    return lock;
}

int Native_023f_SetShapeEnable(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int enable = AtelPopStackInteger(a, ctx);

    AtelSetShapeEnable(enable);
    return enable;
}

int Native_0240_SetWeaponInvisible(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int hide = AtelPopStackInteger(a, ctx);
    int character = AtelPopStackInteger(a, ctx);

    if (hide != 0) {
        hide = 1;
    }
    MsChangeWeaponInvisible(character, hide);
    return hide;
}

int Native_0241_SetPauseEnable(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int on = AtelPopStackInteger(a, ctx) != 0;
    EvGameState *g = AtelGetCurCtrlWork();

    g->eventFlags.w = (g->eventFlags.w & ~ATEL_PAUSE_ENABLE) | (on << ATEL_PAUSE_ENABLE_SHIFT);
    return on;
}

int Native_024d_SetSoftResetEnable(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int on = AtelPopStackInteger(a, ctx) != 0;
    EvGameState *g = AtelGetCurCtrlWork();

    g->eventFlags.w = (g->eventFlags.w & ~ATEL_RESET_ENABLE) | (on << ATEL_RESET_ENABLE_SHIFT);
    return on;
}

int Native_0242_GetHddStatus(void) {
    return get_hdd_inst_info();
}

int Native_0243_GetHddInstallError(void) {
    return hdd_install_error_get();
}

int Native_0244_ChrFieldModeUpdate(void) {
    op_et_chr_field_mode_update();
    return 1;
}

int Native_0245_EtBindDefaultSetBit11(void) {
    EtBindDefault_setFieldMode();
    return 1;
}

int Native_0246_EtBindDefaultClearBit13(void) {
    EtBindDefault_clearBit13();
    return 1;
}

int Native_0247_EtBindDefaultSetBit13(void) {
    EtBindDefault_setBit13();
    return 1;
}

int Native_0248_EtBindDefaultClearBit12(void) {
    EtBindDefault_clearBit12();
    return 1;
}

int Native_0249_EtBindDefaultSetBit12(void) {
    EtBindDefault_setBit12();
    return 1;
}

int Native_024a_SetHddConfig(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    u32 *flags = &MsGetSaveMenu()->options.mask;
    int on = AtelPopStackInteger(a, ctx) != 0;

    *flags = (*flags & ~(1 << SAVE_OPTION_HDD)) | (on << SAVE_OPTION_HDD);
    TkRefreshHDD();
    return on;
}

int Native_024b_ChrSetHideEvent(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int hide = AtelPopStackInteger(a, ctx);
    int slot = AtelPopStackInteger(a, ctx);

    if (hide != 0) {
        hide = 1;
    }
    if (((a->attachmentMask >> slot) & 1) && a->attachments.modelIds[slot] != SLOT_EMPTY) {
        if (a->attachments.characters[slot] != 0) {
            Ch_SetHideEvent(a->attachments.characters[slot], hide);
        }
    }
    return hide;
}

int Native_024c_ForceDisableHide(Actor *a) {
    a->flags38.raw |= ATEL_BATTLE_END_FORCE_SHOW;
    return 1;
}

int Native_0253_GetLang(void) {
    return FFXGetLang();
}

int Native_0255_GetSphereGridType(void) {
    SaveMenu *menu = MsGetSaveMenu();

    return (menu->options.flags >> SAVE_OPTION_SPHERE_GRID) & SAVE_OPTION_SPHERE_GRID_MASK;
}

/* Rebuild the Sphere Grid immediately. Return the original script value. */
int Native_0254_SetSphereGridType(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    u32 *flags = &MsGetSaveMenu()->options.mask;
    int grid = AtelPopStackInteger(a, ctx);

    *flags = (*flags & ~(SAVE_OPTION_SPHERE_GRID_MASK << SAVE_OPTION_SPHERE_GRID)) |
             ((grid & SAVE_OPTION_SPHERE_GRID_MASK) << SAVE_OPTION_SPHERE_GRID);
    AbmapBuildInitialSave(g_SaveAbilityMap);
    return grid;
}

int Native_0256_MsgWinSetItalic(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int window = AtelPopStackInteger(a, ctx);

#ifndef FFX_ATEL_SHORT_WINDOW
    AtelGetMesWinWork(window)->extraTypeFlags = TO_MSG_ITALIC;
#endif
    return window;
}

int Native_0257_MsgWinClearExtraFlags(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int window = AtelPopStackInteger(a, ctx);

#ifndef FFX_ATEL_SHORT_WINDOW
    AtelGetMesWinWork(window)->extraTypeFlags = 0;
#endif
    return window;
}

enum { LANGUAGE_SWAP_IDLE = -1, LANGUAGE_SWAP_PENDING = 0 };
void Native_0258_SetEnglishMode(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    int on = AtelPopStackInteger(a, ctx) != 0;

    if (on != TkGetSaveConfigEnglish()) {
        op->args.v0 = LANGUAGE_SWAP_PENDING;
        MsSetSaveConfigEnglish(on);
        TOSwapInternationalEnvInit(TkGetSaveConfigEnglish());
    } else {
        op->args.v0 = LANGUAGE_SWAP_IDLE;
    }
}

int Native_0258_SetEnglishMode_Poll(Actor *a, AtelOpState *op) {
    int result = 0;

    if (op->args.v0 == LANGUAGE_SWAP_PENDING) {
        if (TOSwapInternationalEnvExec()) {
            result = ATEL_POLL_DONE | ATEL_POLL_CONTINUE;
            op->args.v0 = LANGUAGE_SWAP_IDLE;
        }
    } else {
        result = ATEL_POLL_DONE | ATEL_POLL_CONTINUE;
    }
    return result;
}

float Native_0259_SetMessageSpeed(Actor *a, AtelOpState *op, ScriptCtx *ctx) {
    float speed = AtelPopStackFloat(a, ctx);
    int language = AtelPopStackInteger(a, ctx);

    TkSetMessageSpeed(language, speed);
    return speed;
}

int Native_025a_GetAsiaMode(void) {
    return TkGetAsiaMode();
}
