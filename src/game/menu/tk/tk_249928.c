/* tu_272 0x249928-0x24b828: low; ~Tk (config/tu_map.tsv) */
/* Main menu screen: party list with HP, MP and sphere level, gil, play time and place name, and the option window.
 * The controller moves the option cursor, lets the player pick or swap characters and opens the chosen screen; which
 * options are listed depends on story progress. For shops, naming, load and save the option window shows only one
 * title. The end of the file runs the Sphere Grid screen of the menu. */
#include "common.h"
#include "ffx/menu_packet.h"
#include "ffx/menu_transition.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_screens.h"
#include "ffx/status_history.h"
#include "ffx/particle_tables.h"
#include "ffx/menu_aeon.h"
#include "ffx/tk_sprite.h"
#include "ffx/menu_layout.h"
#include "ffx/globals.h"
#include "ffx/op_pad.h"
#include "ffx/menu_queue.h"

typedef struct {
    s8 c[2];
} ColonStr;

extern ColonStr g_TOMenuTimerColonStr;
extern char g_TOMenuTimerMinutesFmt[];
extern char g_TOMenuTimerHoursFmt[];
extern s16 g_TkMenuMainRowDelay[];
extern s16 g_TkMenuMainRowSlide[];
extern s16 g_TkMenuMainRowSlideDone;
void MenuMain_DrawOptionRow(int index, int x, int y, int stepY, int ratio);

u8 *TkMenuGetCommandHelp(int id) {
    u8 *pos;
    int hiragana = AtelGetSaveConfigHiragana() != 0;
    PlayerCommandData *command = MsGetRomPlyCommand(id, &pos);

    pos += command->action.help.parts[hiragana].offset;
    return pos;
}

void TkMenuDrawShapeXY(int x, int y, int shape) {
    GsAdPacket *packet = g_TkMenuPacketPtr;

    g_TkMenuPacketPtr = packet + 1;
    g_TkMenuPacketPtr = TOAddPktShapeXY(packet + 1, shape, x, y);
    tkFinishPacket(packet, g_TkMenuPacketPtr);
}

int TkMenuMainGetCmdSlide(void) {
    return g_TkMenuMainCmdSlide;
}

void TkMn2GetMainPos(void)
{
    TkMn2SeqGetRect(g_TkMn2SeqRectNoActive, g_TkMn2MainPlateRect);
    TkMn2SeqGetPos(g_TkMn2SeqPosNoActive, &g_TkMn2MainPlatePos);
    TkMn2SeqGetPos(g_TkMn2SeqPosNmBlkLine, g_TkMn2MainPos);
    TkMn2SeqGetRect(g_TkMn2SeqRectNmBlkLine, g_TkMn2MainRect);
    g_TkMn2MainPlateColor0 = TkMn2SeqGetColor(g_TkMn2SeqColNoActive0);
    g_TkMn2MainPlateColor1 = TkMn2SeqGetColor(g_TkMn2SeqColNoActive1);
}

int TkMenuMainOpenOption(int option)
{
    int menu;

    g_TkMenuMainCursorPlayer = -1;
    menu = TkMenuMainGetOptionMenu(option);
    switch (menu) {
    case TK_OPTION_LOAD:
        TkMenuMainActiveMenu(TK_MENU_LOAD, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_HDD:
        TkMenuMainActiveMenu(TK_MENU_HDD, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_STATUS:
        TkMenuMainActiveMenu(TK_MENU_STATUS, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_EQUIP:
        TkMenuMainActiveMenu(TK_MENU_EQUIP, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_ITEM:
        TkMenuMainActiveMenu(TK_MENU_ITEM, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_SUMMON:
        TkMenuMainActiveMenu(TK_MENU_SUMMON, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_ABILITY:
        TkMenuMainActiveMenu(TK_MENU_ABILITY, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_CONFIG:
        TkMenuMainActiveMenu(TK_MENU_CONFIG, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_LIMIT:
        TkMenuMainActiveMenu(TK_MENU_LIMIT, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    case TK_OPTION_KAIZOU:
        TkMenuMainActiveMenu(TK_MENU_KAIZOU, 0);
        TkMenuMainSleepMenu(TK_MENU_MAIN);
        break;
    }
    return menu;
}

int TkMenuMainGetOptionEnabled(int option);
int MenuMain_OptionPlayerSelect(int option);
int TkMenuMainGetMaxOptions(void);
void TkMenuSetCurrentPlayerPos(int pos);
void TkMenuSetPrevPlayer2(void);
void TkMenuSetNextPlayer2(void);
void TkMenuExchangePlayerPos(int first, int target);
int TkMenuGetDrawShadeRatio(void);

/* Steps of TkMenuCtrlMain, in order from 0 */
enum {
    MAIN_START,
    MAIN_WAIT_OPEN, /* until the picture and the rows are there */
    MAIN_RESTART,
    MAIN_SWAP_DONE,
    MAIN_OPTION_ENTER,
    MAIN_OPTION, /* the cursor is on the options */
    MAIN_PLAYER_ENTER,
    MAIN_PLAYER, /* choice of the character for the option */
    MAIN_PLAYER_CANCEL,
    MAIN_PLAYER_CANCEL_2,
    MAIN_SWAP_START, /* two characters change places */
    MAIN_SWAP_AGAIN,
    MAIN_SWAP_FIRST_ENTER,
    MAIN_SWAP_FIRST_ENTER_2,
    MAIN_SWAP_FIRST,
    MAIN_SWAP_LEAVE,
    MAIN_SWAP_LEAVE_2,
    MAIN_SWAP_SECOND_ENTER,
    MAIN_SWAP_SECOND_ENTER_2,
    MAIN_SWAP_SECOND_ENTER_3,
    MAIN_SWAP_SECOND,
    MAIN_SWAP_EXCHANGE,
    MAIN_SWAP_EXCHANGE_2,
    MAIN_SWAP_SECOND_CANCEL,
    MAIN_SWAP_SECOND_CANCEL_2,
    MAIN_MENU_OPEN, /* a menu took the place of this one, which goes on when it is active again */
    MAIN_MENU_WAIT,
    MAIN_ABILITY_MAP_SHADE, /* the Sphere Grid and the help open behind a dark picture */
    MAIN_ABILITY_MAP_OPEN,
    MAIN_ABILITY_MAP_WAIT,
    MAIN_ABILITY_MAP_UNSHADE,
    MAIN_HELP_SHADE,
    MAIN_HELP_OPEN,
    MAIN_HELP_WAIT,
    MAIN_HELP_UNSHADE,
    MAIN_CLOSE,
    MAIN_CLOSE_WAIT_READ,
    MAIN_CLOSE_WAIT_FRAME, /* until the picture of the game covers the menu */
    MAIN_END
};

/* TkMenuMainOption.playerSelect */
enum {
    PLAYER_SELECT_NONE = 0,
    PLAYER_SELECT_PARTY = 1,
    PLAYER_SELECT_ALL = 2 /* also members who joined once but are not in the party now */
};

/* Opens the menu of the selected main menu entry, stores the matching state and returns it. */
static inline int TkMenuMainOpenSelected(s32 *state)
{
    int menu = TkMenuMainOpenOption(g_TkMenuMainOptionCursor);

    if (menu == TK_OPTION_ABILITY_MAP) {
        *state = MAIN_ABILITY_MAP_SHADE;
        return MAIN_ABILITY_MAP_SHADE;
    }
    if (menu == TK_OPTION_HELP) {
        *state = MAIN_HELP_SHADE;
        return MAIN_HELP_SHADE;
    }
    *state = MAIN_MENU_OPEN;
    return MAIN_MENU_OPEN;
}

void TkMenuCtrlMain(V5Proc *task)
{
    s32 *state;
    int st;
    int rep;
    int trg;

    TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    g_TkMenuMainFade += 0xAA;
    if (g_TkMenuMainFade >= MENU_RATIO_ONE) {
        g_TkMenuMainFade = MENU_RATIO_ONE;
    }
    st = task->state;
    state = &task->state;
again:
    switch (st) {
    case MAIN_START:
        MENU_CALL_AND_SET_STATE(TkMn2SetMainFrameRatioDiff(-0x10), state, MAIN_WAIT_OPEN);
        break;
    case MAIN_WAIT_OPEN:
        if (g_TkMenuMainFade >= 0x1000 && g_TkMenuMainRowSlideDone == 0) {
            *state = MAIN_RESTART;
        }
        break;
    case MAIN_RESTART:
    case MAIN_SWAP_DONE:
        TkMenuMainSetIgnoreJoinFlag(0);
        *state = MAIN_OPTION_ENTER;
        break;
    case MAIN_OPTION_ENTER:
        *state = MAIN_OPTION;
    case MAIN_OPTION:
        if (trg & OP_PAD_CIRCLE) {
            if (TkMenuMainGetOptionEnabled(g_TkMenuMainOptionCursor) != 0) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                if (TkMenuMainGetOptionMenu(g_TkMenuMainOptionCursor) == TK_OPTION_FORMATION) {
                    st = MAIN_SWAP_START;
                } else if (MenuMain_OptionPlayerSelect(g_TkMenuMainOptionCursor) == PLAYER_SELECT_NONE) {
                    st = TkMenuMainOpenSelected(state);
                } else {
                    if (MenuMain_OptionPlayerSelect(g_TkMenuMainOptionCursor) == PLAYER_SELECT_ALL) {
                        TkMenuMainSetIgnoreJoinFlag(1);
                    } else {
                        TkMenuMainSetIgnoreJoinFlag(0);
                        if (TkMenuGetCurrentPlayerPos() >= TkMenuGetPlayerListMax()) {
                            TkMenuSetCurrentPlayerPos(TkMenuGetPlayerListMax() - 1);
                        }
                    }
                    *state = MAIN_PLAYER_ENTER;
                    break;
                }
                goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            } else {
                SndSepPlaySimple(MENU_SE_ERROR);
            }
        } else if (trg & OP_PAD_CROSS) {
            /* EE_PROTO in this file: the original probably had no prototype here: the code keeps $v0 free for an int result. */
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CANCEL);
            *state = MAIN_CLOSE;
        } else if (rep & OP_PAD_UP) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            g_TkMenuMainOptionCursor--;
            if (g_TkMenuMainOptionCursor < 0) {
                g_TkMenuMainOptionCursor = TkMenuMainGetMaxOptions() - 1;
            }
            TkMenuSetHelpMessage(TkMenuMainHelp(TkMenuMainGetOptionMenu(g_TkMenuMainOptionCursor)));
        } else if (rep & OP_PAD_DOWN) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            g_TkMenuMainOptionCursor++;
            if (g_TkMenuMainOptionCursor >= TkMenuMainGetMaxOptions()) {
                g_TkMenuMainOptionCursor = 0;
            }
            TkMenuSetHelpMessage(TkMenuMainHelp(TkMenuMainGetOptionMenu(g_TkMenuMainOptionCursor)));
        }
        break;
    case MAIN_PLAYER_ENTER:
        g_TkMenuMainCursorPlayer = TkMenuGetCurrentPlayer();
        *state = MAIN_PLAYER;
    case MAIN_PLAYER:
        if (trg & OP_PAD_CIRCLE) {
            if (TkMenuGetCurrentPlayerPos() < TkMenuGetPlayerListMax()) {
                EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
                st = TkMenuMainOpenSelected(state);
                goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            SndSepPlaySimple(MENU_SE_ERROR);
        } else if (trg & OP_PAD_CROSS) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CANCEL);
            *state = MAIN_PLAYER_CANCEL;
        } else if (TkMenuGetPlayerListMax2() >= 2) {
            if (rep & OP_PAD_UP) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                TkMenuSetPrevPlayer2();
            } else if (rep & OP_PAD_DOWN) {
                SndSepPlaySimple(MENU_SE_CURSOR);
                TkMenuSetNextPlayer2();
            } else {
                break;
            }
            g_TkMenuMainCursorPlayer = TkMenuGetCurrentPlayer();
        }
        break;
    case MAIN_PLAYER_CANCEL:
        g_TkMenuMainCursorPlayer = -1;
        *state = MAIN_PLAYER_CANCEL_2;
    case MAIN_PLAYER_CANCEL_2:
        *state = MAIN_RESTART;
        break;
    case MAIN_SWAP_START:
        g_TkMenuMainSwapRows[0] = TkMenuGetCurrentPlayerPos();
        g_TkMenuMainSwapRows[1] = -1;
        *state = MAIN_SWAP_FIRST_ENTER;
        break;
    case MAIN_SWAP_AGAIN:
        g_TkMenuMainSwapRows[1] = -1;
        *state = MAIN_SWAP_FIRST_ENTER;
        break;
    case MAIN_SWAP_FIRST_ENTER:
        *state = MAIN_SWAP_FIRST_ENTER_2;
        break;
    case MAIN_SWAP_FIRST_ENTER_2:
        *state = MAIN_SWAP_FIRST;
        break;
    case MAIN_SWAP_FIRST:
        if (trg & OP_PAD_CIRCLE) {
            if (MsGetSavePlyJoin(TkMenuGetPlayerFromIndex2(g_TkMenuMainSwapRows[0])) != 0) {
                EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
                *state = MAIN_SWAP_SECOND_ENTER;
            } else {
                SndSepPlaySimple(MENU_SE_ERROR);
            }
        } else if (trg & OP_PAD_CROSS) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CANCEL);
            *state = MAIN_SWAP_LEAVE;
        } else if (rep & OP_PAD_DOWN) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            g_TkMenuMainSwapRows[0]++;
            if (g_TkMenuMainSwapRows[0] >= TkMenuGetPlayerListMax2()) {
                g_TkMenuMainSwapRows[0] = 0;
            }
        } else if (rep & OP_PAD_UP) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            g_TkMenuMainSwapRows[0]--;
            if (g_TkMenuMainSwapRows[0] < 0) {
                g_TkMenuMainSwapRows[0] = TkMenuGetPlayerListMax2() - 1;
            }
        }
        break;
    case MAIN_SWAP_LEAVE:
        g_TkMenuMainSwapRows[0] = -1;
        g_TkMenuMainSwapRows[1] = -1;
        *state = MAIN_SWAP_LEAVE_2;
    case MAIN_SWAP_LEAVE_2:
        TkMsSetSaveParamAll();
        *state = MAIN_SWAP_DONE;
        break;
    case MAIN_SWAP_SECOND_ENTER:
        g_TkMenuMainSwapRows[1] = g_TkMenuMainSwapRows[0];
        *state = MAIN_SWAP_SECOND_ENTER_2;
    case MAIN_SWAP_SECOND_ENTER_2:
        *state = MAIN_SWAP_SECOND_ENTER_3;
        break;
    case MAIN_SWAP_SECOND_ENTER_3:
        *state = MAIN_SWAP_SECOND;
    case MAIN_SWAP_SECOND:
        if (trg & OP_PAD_CIRCLE) {
            if (g_TkMenuMainSwapRows[0] != g_TkMenuMainSwapRows[1] &&
                MsGetSavePlyJoin(TkMenuGetPlayerFromIndex2(g_TkMenuMainSwapRows[1])) != 0) {
                EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
                *state = MAIN_SWAP_EXCHANGE;
            } else {
                SndSepPlaySimple(MENU_SE_ERROR);
            }
        } else if (trg & OP_PAD_CROSS) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CANCEL);
            *state = MAIN_SWAP_SECOND_CANCEL;
        } else if (rep & OP_PAD_UP) {
            SndSepPlaySimple(MENU_SE_CURSOR);
            g_TkMenuMainSwapRows[1]--;
            if (g_TkMenuMainSwapRows[1] < 0) {
                g_TkMenuMainSwapRows[1] = TkMenuGetPlayerListMax2() - 1;
            }
        } else if (rep & OP_PAD_DOWN) {
            EE_PROTO(int (*)(int), SndSepPlaySimple)(MENU_SE_CURSOR);
            g_TkMenuMainSwapRows[1]++;
            if (g_TkMenuMainSwapRows[1] >= TkMenuGetPlayerListMax2()) {
                g_TkMenuMainSwapRows[1] = 0;
            }
        }
        break;
    case MAIN_SWAP_EXCHANGE:
        TkMenuExchangePlayerPos(g_TkMenuMainSwapRows[0], g_TkMenuMainSwapRows[1]);
        g_TkMenuMainSwapRows[0] = g_TkMenuMainSwapRows[1];
        g_TkMenuMainSwapRows[1] = -1;
        *state = MAIN_SWAP_EXCHANGE_2;
    case MAIN_SWAP_EXCHANGE_2:
        *state = MAIN_SWAP_AGAIN;
        break;
    case MAIN_SWAP_SECOND_CANCEL:
        *state = MAIN_SWAP_SECOND_CANCEL_2;
    case MAIN_SWAP_SECOND_CANCEL_2:
        *state = MAIN_SWAP_AGAIN;
        break;
    case MAIN_MENU_OPEN:
        TkMsSetSaveParamAll();
        *state = MAIN_MENU_WAIT;
        break;
    case MAIN_MENU_WAIT:
        if (g_TkMenuMainCmdDone != 0) {
            TkMenuMainFreeWindowGroup(0);
            TkMenuMainFreeWindowGroup(3);
            *state = MAIN_RESTART;
        }
        break;
    case MAIN_ABILITY_MAP_SHADE:
        MENU_CALL_AND_SET_STATE(TkMenuSetDrawShadeRatioStep(0xA), state, MAIN_ABILITY_MAP_OPEN);
        break;
    case MAIN_ABILITY_MAP_OPEN:
        if (TkMenuGetDrawShadeRatio() >= 0x80) {
            TkMenuMainActiveMenu(TK_MENU_ABILITY_MAP, 0);
            TkMenuMainSleepMenu(TK_MENU_MAIN);
            *state = MAIN_ABILITY_MAP_WAIT;
        }
        break;
    case MAIN_ABILITY_MAP_WAIT:
        if (g_TkMenuMainCmdDone != 0) {
            TkMenuMainFreeWindowGroup(0);
            TkMenuMainFreeWindowGroup(3);
            MENU_CALL_AND_SET_STATE(TkMenuSetDrawShadeRatioStep(-0xA), state, MAIN_ABILITY_MAP_UNSHADE);
        }
        break;
    case MAIN_HELP_SHADE:
        MENU_CALL_AND_SET_STATE(TkMenuSetDrawShadeRatioStep(0xA), state, MAIN_HELP_OPEN);
        break;
    case MAIN_HELP_OPEN:
        if (TkMenuGetDrawShadeRatio() >= 0x80) {
            TkMenuMainActiveMenu(TK_MENU_HELP, 0);
            TkMenuMainSleepMenu(TK_MENU_MAIN);
            *state = MAIN_HELP_WAIT;
        }
        break;
    case MAIN_HELP_WAIT:
        if (g_TkMenuMainCmdDone != 0) {
            TkMenuMainFreeWindowGroup(0);
            TkMenuMainFreeWindowGroup(3);
            MENU_CALL_AND_SET_STATE(TkMenuSetDrawShadeRatioStep(-0xA), state, MAIN_HELP_UNSHADE);
        }
        break;
    case MAIN_ABILITY_MAP_UNSHADE:
    case MAIN_HELP_UNSHADE:
        if (TkMenuGetDrawShadeRatio() > 0) {
            break;
        }
        *state = MAIN_RESTART;
        break;
    case MAIN_CLOSE:
        *state = MAIN_CLOSE_WAIT_READ;
    case MAIN_CLOSE_WAIT_READ:
        if (TOMenuGetFirstReadEndFlag() != 0) {
            MENU_CALL_AND_SET_STATE(TkMn2SetMainFrameRatioDiff(0x10), state, MAIN_CLOSE_WAIT_FRAME);
        }
        break;
    case MAIN_CLOSE_WAIT_FRAME:
        if (TkMn2GetMainFrameRatio() >= 0x80) {
            *state = MAIN_END;
        }
        break;
    case MAIN_END:
        TkMenuMainRemoveMenu(TK_MENU_MAIN);
        break;
    }
}

extern s32 g_TkMenuMainPlateAColor0;
extern s32 g_TkMenuMainPlateAColor1;
extern s32 g_TkMenuMainPlateBColor0;
extern s32 g_TkMenuMainPlateBColor1;
extern char g_TkMenuMainHpFmt[];
extern char g_TkMenuMainMpFmt[];
extern char g_TkMenuMainSeqPosGilStr[];
extern char g_TkMenuMainSeqPosTimeStr[];
extern char g_TkMenuMainSeqPosGilShape[];
extern char g_TkMenuMainSeqPosGilShape2[];
int TkMenuGetInPartyCount(void);
int MenuPlayer_DamageClass2(int id);
int TkMenuGetFrameCount(void);

void TkMenuDrawMain(void)
{
    char buf[16];
    /* Bug of the original, as in TkMn2DrawGillPlate: TOSeqGetPoint writes an s16, the whole word is read (lw) and nothing was stored
     * in its upper half before. The GS takes only the lower 16 bits of a coordinate, so it does not show. The host makes a whole
     * number of each, right for negative ones too. With s16 variables 74 instructions are off. */
    s32 x1, y1, x2, y2, x3, y3;
    int baseX;
    int plateWidth;
    int playerCount;
    int i;
    s16 py;

    playerCount = TkMenuGetPlayerListMax2();
    TkVU1SyncPath();
    TOMenuOpenPktBuffTmp();
    baseX = g_TkMenuMainBaseX;
    py = g_TkMenuMainBaseY; /* DEBT(FAKE): nobody reads this start value, every row sets py again. Something in the original
                             * named g_TkMenuMainBaseY a second time; that it was this line is a guess. */
    plateWidth = g_TOChrPlateWidth;
    g_TkMenuMainRowStep = 0x2C;
    g_MenuMainOptionRowStep = 0x20;
    for (i = 0; i < playerCount; i++) {
        if (g_TkMenuMainRowSlide[i] != 0) {
            int dx = -(Math_ExpEaseLookupReverse(g_TkMenuMainRowSlide[i]) << 10) / 0x3000;
            int chr = TkMenuGetPlayerFromIndex2(i);

            py = g_TkMenuMainBaseY + i * g_TkMenuMainRowStep;
            if (i < TkMenuGetInPartyCount()) {
                TODrawBoxXYWHC2(dx + baseX + g_TkMn2MainPlatePos.x, py + g_TkMn2MainPlatePos.y,
                              g_TkMn2MainPlateRect[2], g_TkMn2MainPlateRect[3], g_TkMn2MainPlateColor0, g_TkMn2MainPlateColor1);
            }
            TODrawMenuPlateXYWC2_Rfix(MENU_SHAPE_CHR_PLATE_BAR, MENU_SHAPE_CHR_PLATE_END, dx + baseX, py, plateWidth, g_TOChrPlateColor0, g_TOChrPlateColor1);
            TOMkpShapeXYWHC2(0x16, dx + baseX + g_TkMn2MainPos[0], py + g_TkMn2MainPos[1],
                          g_TkMn2MainRect[2], 0, 0x80808080, 0x80808080);
            TOMkpBaseMesFont(TOGetSaveChrName(chr), dx + baseX + g_TOChrPlateNameX, py + g_TOChrPlateNameY,
                          MenuPlayer_DamageClass2(chr));
            TOMkpShapeXY(MENU_SHAPE_HP, dx + baseX + g_TOChrPlateHpIconX, py + g_TOChrPlateHpIconY);
            sprintf(buf, g_TkMenuMainHpFmt, TkMenuGetHP(chr), TkMenuGetMaxHP(chr));
            TOMkpFont3d80StringColour(buf, dx + baseX + g_TOChrPlateHpX, py + g_TOChrPlateHpY, MENU_VALUE_CLUT);
            TOMkpShapeXY(MENU_SHAPE_MP, dx + baseX + g_TOChrPlateMpIconX, py + g_TOChrPlateMpIconY);
            sprintf(buf, g_TkMenuMainMpFmt, TkMenuGetMP(chr), TkMenuGetMaxMP(chr));
            TOMkpFont3d80StringColour(buf, dx + baseX + g_TOChrPlateMpX, py + g_TOChrPlateMpY, MENU_VALUE_CLUT);
            TOMkpShapeXY(0x3D, dx + baseX + g_TOChrPlateApBaseX, py + g_TOChrPlateApBaseY);
            TOMkpValueFontMClutRight(TkMenuGetSP(chr),
                              dx + baseX + g_TOChrPlateApBaseX + g_TOChrPlateSLvValueDX,
                              py + g_TOChrPlateApBaseY + g_TOChrPlateSLvValueDY, 0);
            if (g_TkMenuMainCursorPlayer == chr) {
                TOMakePktShapeCursor(0, dx + baseX + g_TOChrPlateNameX, py + g_TOChrPlateNameY);
            }
            if (g_TkMenuMainSwapRows[0] >= 0 && TkMenuGetPlayerFromIndex2(g_TkMenuMainSwapRows[0]) == chr) {
                if (g_TkMenuMainSwapRows[1] < 0) {
                    TOMakePktShapeCursor(0, dx + baseX + g_TOChrPlateNameX, py + g_TOChrPlateNameY);
                } else {
                    if ((TkMenuGetFrameCount() / 2) & 1) {
                        TOMakePktShapeCursor(0, dx + baseX + g_TOChrPlateNameX - 10, py + g_TOChrPlateNameY - 2);
                    }
                }
            }
            if (g_TkMenuMainSwapRows[1] >= 0 && TkMenuGetPlayerFromIndex2(g_TkMenuMainSwapRows[1]) == chr) {
                TOMakePktShapeCursor(0, dx + baseX + g_TOChrPlateNameX, py + g_TOChrPlateNameY);
            }
        }
    }
    TOSeqGetPoint(SEQ_BANK_MENU, g_TkMenuMainSeqPosGilStr, (s16 *)&x1, (s16 *)&y1);
    HOST_ONLY(x1 = (s16)x1; y1 = (s16)y1;)
    TOMkpValueFont3d80(TkMenuGetGil(), x1, y1, MENU_VALUE_CLUT);
    {
        u32 time = TkMenuGetTime();
        TOSeqGetPoint(SEQ_BANK_MENU, g_TkMenuMainSeqPosTimeStr, (s16 *)&x2, (s16 *)&y2);
        HOST_ONLY(x2 = (s16)x2; y2 = (s16)y2;)
        TOMenuDrawTimer(time, x2, y2, 0x25, (time & 1) ? 0x25 : 1);
    }
    TOSeqGetPoint(SEQ_BANK_MENU, g_TkMenuMainSeqPosGilShape, (s16 *)&x3, (s16 *)&y3);
    HOST_ONLY(x3 = (s16)x3; y3 = (s16)y3;)
    TOSeqGetPoint(SEQ_BANK_MENU, g_TkMenuMainSeqPosGilShape2, (s16 *)&x2, (s16 *)&y2);
    HOST_ONLY(x2 = (s16)x2; y2 = (s16)y2;)
    TOMkpShapeXY(MENU_SHAPE_GIL_PLATE_A2, x3, y3);
    TOMkpShapeXY(MENU_SHAPE_GIL_A2, x3 + x2, y3 + y2);
    TOMkpShapePair(MENU_SHAPE_PLACE_SUB_PLATE_A2, MENU_SHAPE_PLACE_SUB_PLATE_BAR_A2, g_TkMenuMainPlateAX, g_TkMenuMainPlateAY, g_TkMenuMainPlateAW, g_TkMenuMainPlateAColor0, g_TkMenuMainPlateAColor1);
    TOMkpShapePair(MENU_SHAPE_PLACE_PLATE_A2, MENU_SHAPE_PLACE_PLATE_BAR_A2, g_TkMenuMainPlateBX, g_TkMenuMainPlateBY, g_TkMenuMainPlateBW, g_TkMenuMainPlateBColor0, g_TkMenuMainPlateBColor1);
    TOMkpShapeXY(MENU_SHAPE_PLACE, g_TkMenuMainPlateBX + g_TkMenuMainPlateBIconOfsX, g_TkMenuMainPlateBY + g_TkMenuMainPlateBIconOfsY);
    {
        u8 *placeName = AtelGetSaveDicName(AtelGetPlaceId(), MsGetSaveConfigEnglish());
        TkMenuDraw1612Width(placeName);
        TODrawPlainTextDefault(placeName, g_TkMenuMainPlateBX + g_TkMenuMainPlateBTextOfsX, g_TkMenuMainPlateBY + g_TkMenuMainPlateBTextOfsY);
    }
    TOMenuDrawKickTmp();
    TkVU1SyncPath();
}

void TkMenuOptionEnter(void)
{
    TkMenuDrawShadeRatioDiff(0);
    TkMenuSetDrawShadeRatioStep(0);
    TkMenuSetHelpMessage(TkMenuMainHelp(TkMenuMainGetOptionMenu(0)));
    g_TkMenuMainFade = 0;
    TkMenuSetScreenX2Flag(0);
}

void TkMenuOptionOpen(void)
{

    TkMenuSetHelpMessage(TkMenuMainHelp(TkMenuMainGetOptionMenu(g_TkMenuMainOptionCursor)));
    g_TkMenuMainSwapRows[0] = -1;
    g_TkMenuMainSwapRows[1] = -1;
    g_TkMenuMainCmdDone = 1;
    TkMenuMainSetIgnoreJoinFlag(0);
    g_TkMenuSkipUpperLayersFlag = 0;
    TOSeqInitScene(SEQ_BANK_MENU);
    switch (g_TkMenuMainMaxOptions) {
    case 6:
        TOSeqStartScene(SEQ_BANK_MENU, g_TkMenuOptionSeqScene25);
        break;
    case 7:
        TOSeqStartScene(SEQ_BANK_MENU, g_TkMenuOptionSeqScene26);
        break;
    case 8:
        TOSeqStartScene(SEQ_BANK_MENU, g_TkMenuOptionSeqScene27);
        break;
    case 9:
        TOSeqStartScene(SEQ_BANK_MENU, g_TkMenuOptionSeqScene28);
        break;
    case 10:
        TOSeqStartScene(SEQ_BANK_MENU, g_TkMenuOptionSeqScene29);
        break;
    default:
        TOSeqStartScene(SEQ_BANK_MENU, g_TkMenuOptionSeqScene1);
        break;
    }
}

void TkMenuOptionClose(void) {
    g_TkMenuMainCmdDone = 0;
    TOSeqStopExecScene(SEQ_BANK_MENU);
}

void TkMenuOptionLeave(void) {
    if (g_TkMenuMainCmdWindow) {
        g_TkMenuMainCmdWindow->closeRequested = 1;
        g_TkMenuMainCmdWindow = 0;
    }
    TkMenuSetScreenX2Flag(0);
}

int TOMenuMainGetSelectChrNum(void) { return TkMenuGetPlayerFromIndex2(TkMenuGetCurrentPlayerPos()); }

void TOMenuDrawTimer(u32 seconds, int x, int y, int digitColor, int colonColor)
{
    char text[16];
    ColonStr colon = g_TOMenuTimerColonStr;
    u32 minutes;
    u32 hours;

    x -= 0x12;
    minutes = (seconds / 60) % 60;
    hours = seconds / 3600;
    hours = hours < 1000 ? hours : 999;
    sprintf(text, g_TOMenuTimerMinutesFmt, minutes);
    TOMkpFont3d80StringColour(text, x, y, digitColor);
    x -= 0xA;
    TOMkpFont3d80StringColour((char *)&colon, x, y, colonColor);
    x -= 0x1E;
    sprintf(text, g_TOMenuTimerHoursFmt, hours);
    TOMkpFont3d80StringColour(text, x, y, digitColor);
}

int TkMenuMainGetOptionMenu(int option) {
    return g_TkMenuMainOptionTable[option].menu;
}

int TkMenuMainGetOptionEnabled(int option) {
    return g_TkMenuMainOptionTable[option].enabled;
}

int TkMenuMainGetMaxOptions(void) {
    return g_TkMenuMainMaxOptions;
}

int MenuMain_OptionPlayerSelect(int option) {
    return g_TkMenuMainOptionTable[option].playerSelect;
}

void MenuMain_UpdateCmdWindow(Task *window)
{
    int i;

    if (g_TkMenuMainCmdDone != 0) {
        g_TkMenuMainCmdSlide += MENU_RATIO_STEP(12);
        if (g_TkMenuMainCmdSlide > MENU_RATIO_ONE) {
            g_TkMenuMainCmdSlide = MENU_RATIO_ONE;
        }
        g_TkMenuMainRowSlideDone = MENU_RATIO_ONE;
        for (i = 0; i < 8; i++) {
            if (g_TkMenuMainRowDelay[i] != 0) {
                g_TkMenuMainRowDelay[i]--;
            } else {
                g_TkMenuMainRowSlide[i] += 0xE3;
                if (g_TkMenuMainRowSlide[i] > MENU_RATIO_ONE) {
                    g_TkMenuMainRowSlide[i] = MENU_RATIO_ONE;
                }
            }
            g_TkMenuMainRowSlideDone &= g_TkMenuMainRowSlide[i];
        }
    } else {
        g_TkMenuMainCmdSlide -= MENU_RATIO_STEP(12);
        if (g_TkMenuMainCmdSlide < 0) {
            g_TkMenuMainCmdSlide = 0;
        }
    }
}

extern u8 g_TkMenuMainCmdRowOrder[];
extern s32 g_TkMenuMainCmdWidth;
int AtelGetEffectFlags(void);
int TkMenuSummonEnableMask(void);

extern s16 g_TOMesBoxW;
extern s16 g_TOMesBoxH;
extern s32 g_TOMesBoxColor0;
extern s32 g_TOMesBoxColor1;
void TOMakePktBoxXYWHRGBA(int x, int y, int w, int h, int r, int g, int b, int a);
void TOMkpSheetABoxXYWHC2(int x, int y, int w, int h, u32 c0, u32 c1);
void TOMkpBaseMesFontAlpha(void *a, int b, int c, int d, int e);


static inline int tk_lerp_4096(int a, int b, int ratio)
{
    return (a * ratio + b * (MENU_RATIO_ONE - ratio)) / MENU_RATIO_ONE;
}

void MenuMain_DrawOptionRow(int index, int x, int y, int stepY, int ratio)
{
    int alpha = ratio / 32;
    int py = tk_lerp_4096(g_MenuMainCmdWindowY + index * g_MenuMainOptionRowStep, 3, ratio);
    int menu;
    int disabled;

    TOMakePktBoxXYWHRGBA(x + g_MenuMainCmdWindowX + 4, py + 4, g_TOMesBoxW, g_TOMesBoxH, 0, 0, 0, alpha);
    TOMkpSheetABoxXYWHC2(x + g_MenuMainCmdWindowX, py, g_TOMesBoxW, g_TOMesBoxH,
                  (g_TOMesBoxColor0 & 0xFFFFFF) | (alpha << 24),
                  (g_TOMesBoxColor1 & 0xFFFFFF) | (alpha << 24));
    menu = TkMenuMainGetOptionMenu(index);
    disabled = TkMenuMainGetOptionEnabled(index) == 0;
    TOMkpBaseMesFontAlpha(TkMenuMainMes(menu), x + g_MenuMainCmdWindowX + 0xF, py + 2, disabled, alpha);
    if (index == g_TkMenuMainOptionCursor && ratio == MENU_RATIO_ONE) {
        TOMakePktShapeCursor(0, x + g_MenuMainCmdWindowX + 0xF, py + 2);
    }
}

void MenuMain_DrawCmdWindow(Task *window)
{
    int i;

    if ((TkMenuMainGetMenuActiveMask() & (1 << TK_MENU_ABILITY_MAP | 1 << TK_MENU_HELP)) == 0) {
        TkVU1SyncPath();
        TOMenuOpenPktBuffTmp();
        if (g_TkMenuMainCmdSlide != 0) {
            for (i = 0; i < TkMenuMainGetMaxOptions(); i++) {
                if (i != g_TkMenuMainOptionCursor) {
                    MenuMain_DrawOptionRow(i, 0, 0, -0x14, g_TkMenuMainCmdSlide);
                }
            }
        }
        MenuMain_DrawOptionRow(g_TkMenuMainOptionCursor, 0, 0, -0x14, g_TkMenuMainCmdSlide);
        TOMenuDrawKickTmp();
        TkVU1SyncPath();
    }
}

/* A menu that is opened on its own shows one entry. */
static inline void TkMenuMainSetOneOption(int menu)
{
    g_TkMenuMainOptionTable[0].menu = menu;
    g_TkMenuMainOptionTable[0].enabled = 1;
    g_TkMenuMainOptionTable[0].playerSelect = PLAYER_SELECT_NONE;
    g_TkMenuMainMaxOptions = 1;
    g_TkMenuMainCmdDone = 0;
}

void TkMenuAppearMainCmdWindow(int alreadyOpen, int mode)
{
    TkMenuMainOption options[32];
    int i;
    int count;
    int mask;
    int story;
    Task *window;

    g_TkMenuMainOptionCursor = 0;
    g_TkMenuMainCmdWidth = 0;
    g_TkMenuMainCursorPlayer = -1;
    switch (mode) {
    case TK_MENU_NAME_ENTRY:
        TkMenuMainSetOneOption(TK_OPTION_NAME_ENTRY);
        break;
    case 24:
        TkMenuMainSetOneOption(0x37);
        break;
    case TK_MENU_WEAPON_SHOP:
        TkMenuMainSetOneOption(TK_OPTION_WEAPON_SHOP);
        break;
    case TK_MENU_ITEM_SHOP:
        TkMenuMainSetOneOption(TK_OPTION_ITEM_SHOP);
        break;
    case TK_MENU_LOAD:
        TkMenuMainSetOneOption(TK_OPTION_LOAD);
        break;
    case TK_MENU_SAVE:
        TkMenuMainSetOneOption(TK_OPTION_SAVE);
        break;
    case TK_MENU_MAIN:
    default:
        count = 0;
        story = AtelGetScenarioFlag();
        mask = 1 << TK_OPTION_ITEM | 1 << TK_OPTION_STATUS;
        if (story == 0 || story >= 0xD2) {
            mask |= 1 << TK_OPTION_EQUIP;
        }
        mask |= 1 << TK_OPTION_LIMIT;
        if (story == 0 || story >= 0x43) {
            mask |= 1 << TK_OPTION_ABILITY_MAP;
        }
        if (story == 0 || story >= 0x448) {
            mask |= 1 << TK_OPTION_KAIZOU;
        }
        mask |= 1 << TK_OPTION_ABILITY | 1 << TK_OPTION_CONFIG | 1 << TK_OPTION_HELP;
        if (story == 0 || story >= 0xD9) {
            if ((AtelGetEffectFlags() & 0x40) == 0 && TkMenuGetPlayerListMax2() >= 2) {
                mask |= 1 << TK_OPTION_FORMATION;
            }
        }
        if (TkMenuSummonEnableMask() != 0 && (story >= 0xD0 || story == 0)) {
            mask |= 1 << TK_OPTION_SUMMON;
        }
        memset(options, 0, sizeof(options));
        for (i = 0; i < 32; i++) {
            if ((mask >> i) & 1) {
                options[g_TkMenuMainCmdRowOrder[i]].menu = i;
                options[g_TkMenuMainCmdRowOrder[i]].enabled = 1;
                switch (i) {
                case TK_OPTION_EQUIP:
                case TK_OPTION_ABILITY_MAP:
                case TK_OPTION_STATUS:
                case TK_OPTION_LIMIT:
                    options[g_TkMenuMainCmdRowOrder[i]].playerSelect = PLAYER_SELECT_ALL;
                    break;
                case TK_OPTION_ABILITY:
                    options[g_TkMenuMainCmdRowOrder[i]].playerSelect = PLAYER_SELECT_PARTY;
                    break;
                default:
                    options[g_TkMenuMainCmdRowOrder[i]].playerSelect = PLAYER_SELECT_NONE;
                    break;
                }
            }
        }
        for (i = 0; i < 32; i++) {
            if (options[i].enabled == 1) {
                g_TkMenuMainOptionTable[count] = options[i];
                count++;
            }
        }
        g_TkMenuMainMaxOptions = count;
        break;
    }
    TkMenuSetHelpMessage(0);
    TkMenuSetHelpMessage(TkMenuMainHelp(TkMenuMainGetOptionMenu(g_TkMenuMainOptionCursor)));
    if (alreadyOpen != 0) {
        g_TkMenuMainCmdSlide = 0x3000;
    } else {
        g_TkMenuMainCmdSlide = 0;
    }
    for (i = 0; i < 8; i++) {
        g_TkMenuMainRowDelay[i] = i * 4;
        g_TkMenuMainRowSlide[i] = 0;
    }
    window = TkMenuMainAllocWindow();
    g_TkMenuMainCmdWindow = window;
    window->update = MenuMain_UpdateCmdWindow;
    window->draw = MenuMain_DrawCmdWindow;
    window->group = 2;
    window->layer = 7;
    window->onRegister = 0;
    window->canClose = 0;
    window->close = 0;
    window->check = 0;
    for (i = 0; i < TkMenuMainGetMaxOptions(); i++) {
        int width = TkMenuDraw1612Width(TkMenuMainMes(TkMenuMainGetOptionMenu(i)));
        if (g_TkMenuMainCmdWidth < width) {
            g_TkMenuMainCmdWidth = width;
        }
    }
    TkMenuMainRegistWindow(window);
}

void TkMenuFaceSlideUpdateNop(int summon, s32 *ratio, s32 *from, s32 *to, s32 *current) {
}

void func_0024B628(void) {
}

void func_0024B630(void) {
}

void func_0024B638(void)
{
    int pad[2]; /* DEBT(PADDING): unused frame */
}

void func_0024B648(void) {
}

void func_0024B650(void) {
}

/* Steps of TkMenuCtrlAbilityMap2 */
enum { ABILITY_MAP_WAIT_READ = 0, ABILITY_MAP_RUN = 1 };

void TkMenuCtrlAbilityMap2(V5Proc *task) {
    s32 *state = &task->state;
    int st;

    TOMenuGetControlPad();
    TOMenuGetControlPadRep();
    TOMenuGetControlPadTrg();
    st = task->state;
again:
    switch (st) {
    case ABILITY_MAP_WAIT_READ:
        if (TOMenuGetFirstReadEndFlag() != 0) {
            eiAbmStart();
            *state = ABILITY_MAP_RUN;
            st = ABILITY_MAP_RUN;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case ABILITY_MAP_RUN:
        eiAbmCalc();
        break;
    }
}

void TkMenuDrawAbilityMap2(V5Proc *task) {
    TkVU1SyncPath();
    TOMenuOpenPktBuffTmp();
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TODrawBoxXYWHC2(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1, 0x80000000, 0x80000000);
    TOMenuDrawKickTmp();
    TkVU1SyncPath();
    TkMenuDrawKick();
    TkMenuDrawKick();
    if (task->state != 0) {
        eiAbmDraw();
    }
    TkMenuDrawKick();
    TkMenuDrawEnv();
    TkMenuDrawKick();
}

void TOMenuEndScreenX2(V5Proc *task) {
    task->state = 0;
    TkMenuSetScreenX2Flag(0);
    g_TkMenuAbmActive = 1;
}

void TkMenuAbmExit(void) {
    eiAbmExitNop();
    g_TkMenuAbmActive = 0;
}

void TkMenuAbmTerm(void) { eiAbmTerm(); }

void TkMenuAbmInit(void) { abmap_init_ppp(); }

void TOMenuTermAbilityMap2(void) {
    TkMenuSetScreenX2Flag(0);
    SndSepPlaySimple(MENU_SE_CURSOR);
    TkMenuMainSleepMenu(TK_MENU_ABILITY_MAP);
    TkMenuMainActiveMenu(TK_MENU_MAIN, 0);
}
