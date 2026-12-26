/* tu_258 0x232c88-0x234910: low; ~Tk (config/tu_map.tsv) */
/* Name entry window: a grid of letters, a side list with commands such as delete, default name and finish, and the
 * line with the typed name. It names a character or an aeon and writes the result to the save data; without a target
 * it writes to a text field of the event save data. The key pages depend on the language. It is opened by the name
 * entry screen (menu_234910.c) and by the item screen for an aeon. */
#include "common.h"
#include "ffx/menu_aeon.h"
#include "ffx/menu_tk_ui_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/menu_tk_ext.h"
#include "ffx/menu_screens.h"
#include "ffx/particle_tables.h"
#include "ffx/tk_sprite.h"
#include "ffx/op_pad.h"
#include "ffx/language.h"
#include "ffx/menu_draw.h"
#include "ffx/battle_codes.h"

extern s32 g_TkMenuNameEntryPage;
extern s32 g_TkMenuNameEntryLastSide;
extern s32 g_TkMenuNameEntrySideFlag;
extern u8 *g_TkMenuNameEntryHelp;
/* zero-terminated lists of character codes, three for each row of keys */
extern u16 g_TkMenuNameEntryKeyPage2[], g_TkMenuNameEntryKeysIntl[], g_TkMenuNameEntryKeysJpEnglish[];
extern u16 *g_TkMenuNameEntryKeyPageTable[];
extern s32 g_TkMenuNameEntryKeyColWidth;
extern s32 g_TkMenuNameEntryKeyRowHeight;
extern s16 g_TkMenuNameEntryKeyBlockPos0[];
extern s16 g_TkMenuNameEntryKeyBlockPos1[];
extern s16 g_TkMenuNameEntryKeyBlockPos2[];
extern char g_TkMenuNameEntryEmptyName[];

/* Texts for TOMenuGetNameMes, named after their use here */
enum {
    NAME_TEXT_ASK_CONFIRM = 0x2008, NAME_TEXT_YES = 0x2009, NAME_TEXT_NO = 0x200A,
    NAME_TEXT_HELP = 0x200B, NAME_TEXT_HELP_WORD = 0x200C, /* no character: a word for the event */
    NAME_TEXT_HELP_SUMMON = 0x204E /* an aeon, when the menu was opened for the name */
};

/* A byte in this range is the first of the two bytes of a character */
enum { NAME_LEAD_FIRST = 6, NAME_LEAD_LAST = 0x2F };

extern NameEntryCharInfo g_TkMenuNameEntryNoCharInfoJp;
extern NameEntryCharInfo g_TkMenuNameEntryNoCharInfoIntl;

NameEntryCharInfo *MenuNameEntry_GetCharInfo(void)
{
    if (g_TkMenuNameEntryChrId < 0) {
        if (TOGetFFXLang() == TO_LANG_JP) {
            if (MsGetSaveConfigEnglish() == 0) {
                return &g_TkMenuNameEntryNoCharInfoJp;
            }
            return &g_TkMenuNameEntryNoCharInfoIntl;
        }
        return &g_TkMenuNameEntryNoCharInfoIntl;
    }
    if (TOGetFFXLang() == TO_LANG_JP) {
        if (MsGetSaveConfigEnglish() == 0) {
            return &g_TkMenuNameEntryCharInfoJp[g_TkMenuNameEntryChrId];
        }
        return &g_TkMenuNameEntryCharInfoJp[g_TkMenuNameEntryChrId];
    }
    return &g_TkMenuNameEntryCharInfoIntl[g_TkMenuNameEntryChrId];
}

Pt16 *MenuNameEntry_CursorTable(void)
{
    if (TOGetFFXLang() == TO_LANG_JP) {
        if (MsGetSaveConfigEnglish() == 0) {
            if (g_TkMenuNameEntryChrId < 0) {
                return g_TkMenuNameEntryCursorTableNoCharJp;
            }
            return g_TkMenuNameEntryCursorTableJp;
        }
        if (g_TkMenuNameEntryChrId < 0) {
            return g_TkMenuNameEntryCursorTableNoCharIntl;
        }
        return g_TkMenuNameEntryCursorTableIntl;
    }
    if (g_TkMenuNameEntryChrId < 0) {
        return g_TkMenuNameEntryCursorTableNoCharIntl;
    }
    return g_TkMenuNameEntryCursorTableIntl;
}

void MenuNameEntry_LoadLayout(void)
{
    TkMn2GetCommonPlate(&g_TkMenuNameEntrySidePlate, g_TkMenuNameEntrySeqRectFchplt, g_TkMenuNameEntrySeqColFchplt, g_TkMenuNameEntrySeqColFchplt, MENU_SHAPE_ROW_PLATE, MENU_SHAPE_ROW_PLATE_BAR);
    TkMn2GetCommonPlate(&g_TkMenuNameEntryFramePlate, g_TkMenuNameEntrySeqRectNmfwnd, g_TkMenuNameEntrySeqColNmfwnd0, g_TkMenuNameEntrySeqColNmfwnd1, 0, 0);
    TkMn2GetCommonPlate(&g_TkMenuNameEntryKeyUsePlate, g_TkMenuNameEntrySeqRectNmnplt, g_TkMenuNameEntrySeqColNmnplt, g_TkMenuNameEntrySeqColNmnplt, 0, 0);
    g_TkMenuNameEntrySideNameStepY = TkMn2SeqGetNum(g_TkMenuNameEntrySeqNumFchplt);
    g_TkMenuNameEntryKeyColWidth = TkMn2SeqGetNum(g_TkMenuNameEntrySeqNumName1);
    g_TkMenuNameEntryKeyRowHeight = TkMn2SeqGetNum(g_TkMenuNameEntrySeqNumName2);
    g_TkMenuNameEntryKeyUseColor = TkMn2SeqGetColor(g_TkMenuNameEntrySeqColNmline);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosNface, g_TkMenuNameEntryFacePos);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosFchfont, &g_TkMenuNameEntrySideNamePos);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosNmline, g_TkMenuNameEntryKeyUsePosA);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosName, g_TkMenuNameEntryKeyUsePosB);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosKanaa, g_TkMenuNameEntryKeyBlockPos0);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosKanama, g_TkMenuNameEntryKeyBlockPos1);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosKanaga, g_TkMenuNameEntryKeyBlockPos2);
    TkMn2SeqGetPos(g_TkMenuNameEntrySeqPosAce, g_TkMenuNameEntryAcePos);
    TkMn2SeqGetRect(g_TkMenuNameEntrySeqRectNmline, g_TkMenuNameEntryKeyUseCellRect);
}

void MenuNameEntry_Commit(void)
{
    u8 converted[4];
    u8 *out;
    u8 c;
    int i;

    if (g_TkMenuNameEntryChrId >= 0) {
        out = (u8 *)MsGetSaveChrName(g_TkMenuNameEntryChrId);
    } else {
        out = (u8 *)TkGetSaveEventAddress() + 0xEC;
    }
    i = 0;
    for (c = g_TkMenuNameEntryChars[0].lead; c != 0; c = g_TkMenuNameEntryChars[i].lead) {
        if (g_TkMenuNameEntryChrId >= 0 && TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
            *(s32 *)converted = 0;
            Atel_NameToLang1((u8 *)&g_TkMenuNameEntryChars[i], converted);
            i++;
            *out++ = converted[0];
        } else {
            *out++ = c;
            if (c >= NAME_LEAD_FIRST && c <= NAME_LEAD_LAST) {
                *out++ = g_TkMenuNameEntryChars[i].trail;
            }
            i++;
        }
    }
    *out = 0;
}

/* Bug of the original: 0x2F stands alone here, the other functions take it as the first of two bytes. */
void MenuNameEntry_ParseName(u8 *text)
{
    int i = 0;
    int c;

    for (c = *text++; c != 0; c = *text++, i++) {
        if (c >= NAME_LEAD_FIRST && c < NAME_LEAD_LAST) {
            g_TkMenuNameEntryChars[i].lead = c;
            g_TkMenuNameEntryChars[i].trail = *text++;
            g_TkMenuNameEntryChars[i].end = 0;
        } else {
            g_TkMenuNameEntryChars[i].lead = c;
            g_TkMenuNameEntryChars[i].trail = 0;
        }
    }
    for (; i < 32; i++) {
        g_TkMenuNameEntryChars[i].lead = 0;
    }
}

void MenuNameEntry_LoadDefaultName(int chr)
{
    if (chr >= 0) {
        if (TOGetFFXLang() == TO_LANG_JP) {
            MenuNameEntry_ParseName(TOMenuGetNameMes(g_TkMenuNameEntryCharInfoJp[chr].id));
        } else {
            MenuNameEntry_ParseName(TOMenuGetNameMes(g_TkMenuNameEntryCharInfoIntl[chr].id));
        }
    }
}

void MenuNameEntry_CharWindowInitNop(Task *window) {
}

void MenuNameEntry_CharWindowCtrlNop(Task *window) {
}

void MenuNameEntry_DrawTargetFace(Task *window)
{
    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    TkMn2DrawStatusBG(TkMn2GetStatusBG(), 4);
    if (g_TkMenuNameEntryChrId >= 0) {
        if (g_TkMenuNameEntryChrId < SUMMON_ID_FIRST) {
            TkMn2TransFaceTex(0);
            MenuPlayer_DrawFaceSlide(g_TkMenuNameEntryFacePos[0], g_TkMenuNameEntryFacePos[1], g_TkMenuFaceSlideRatio, g_TkMenuFaceSlideFromPos, g_TkMenuFaceSlideToPos);
        } else {
            TkMn2TransFaceTex(1);
            MenuNameEntry_DrawSummonFaceSlide(g_TkMenuNameEntryFacePos[0], g_TkMenuNameEntryFacePos[1], g_TkMenuFaceSlideRatio, g_TkMenuFaceSlideFromPos, g_TkMenuFaceSlideToPos);
        }
    }
    TkMn2DrawKickSyncPacket();
}

int MenuNameEntry_CharWindowCanClose(Task *window) { return 1; }

Task *MenuNameEntry_OpenCharWindow(int chr)
{
    Task *window = TkMenuMainAllocWindow();

    window->onRegister = MenuNameEntry_CharWindowInitNop;
    window->update = MenuNameEntry_CharWindowCtrlNop;
    window->draw = MenuNameEntry_DrawTargetFace;
    window->canClose = MenuNameEntry_CharWindowCanClose;
    window->layer = 3;
    window->data.face.chr = chr;
    TkMenuMainRegistWindow(window);
    g_TkMenuFaceSlideFromPos = chr;
    g_TkMenuFaceSlideToPos = chr;
    g_TkMenuFacePlayerPos = chr;
    g_TkMenuFaceSlideRatio = 0;
    return window;
}

void MenuNameEntry_SideWindowInitNop(Task *window) {
}

void MenuNameEntry_SideWindowCtrlNop(Task *window) {
}

void MenuNameEntry_DrawSideCursor(Task *window, int x, int y) {
    if (g_TkMenuNameEntryInSide == 1) {
        x += g_TkMenuNameEntrySidePlate.rect[0];
        y += g_TkMenuNameEntrySidePlate.rect[1];
        TkMn2DrawHandCursor(x + g_TkMenuNameEntrySideNamePos.x, y + g_TkMenuNameEntrySideNamePos.y + g_TkMenuNameEntrySideCursor * g_TkMenuNameEntrySideNameStepY, 0);
    }
}

void MenuNameEntry_DrawSideNames(Task *window)
{
    FlagRec plate;
    int x;
    int y;
    Pt16 *entry;

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    x = g_TkMenuNameEntrySidePlate.rect[0];
    y = g_TkMenuNameEntrySidePlate.rect[1];
    plate = g_TkMenuNameEntrySidePlate;
    entry = MenuNameEntry_CursorTable();
    while (entry->x != 0) {
        int textX;
        int textY;
        u8 *text;
        int width;

        plate.rect[0] = x;
        plate.rect[1] = y;
        TkMn2DrawCommonPlateL(&plate);
        textX = x + g_TkMenuNameEntrySideNamePos.x;
        textY = y + g_TkMenuNameEntrySideNamePos.y;
        text = TOMenuGetNameMes(entry->x);
        width = TkMn2StringWidth(text);
        TkMn2DrawMesL(textX, textY, text, 0);
        if (entry->y == g_TkMenuNameEntryLastSide) {
            TkMn2DrawEntryBar(0, textX, textY, width);
        }
        y += g_TkMenuNameEntrySideNameStepY;
        entry++;
    }
    MenuNameEntry_DrawSideCursor(window, 0, 0);
    TkMn2DrawKickSyncPacket();
}

int MenuNameEntry_SideWindowCanClose(Task *window) { return 1; }

/* What the lines of the side column do: Pt16.y of MenuNameEntry_CursorTable. The first three show a page of the keys. */
enum { NAME_SIDE_PAGE_0, NAME_SIDE_PAGE_1, NAME_SIDE_PAGE_2, NAME_SIDE_CONFIRM, NAME_SIDE_DELETE, NAME_SIDE_DEFAULT, NAME_SIDE_NONE };

int MenuNameEntry_SideSelectionCheck(Task *window, int index, int action)
{
    if (index == NAME_SIDE_DELETE) {
        return g_TkMenuNameEntryChars[0].lead != 0;
    } else if (index == NAME_SIDE_CONFIRM) {
        if (g_TkMenuNameEntryChrId < 0) {
            return 1;
        }
        return g_TkMenuNameEntryChars[0].lead != 0;
    }
    return 1;
}

Task *MenuNameEntry_RegistWindow(void) {
    Task *window = TkMenuMainAllocWindow();

    window->onRegister = MenuNameEntry_SideWindowInitNop;
    window->update = MenuNameEntry_SideWindowCtrlNop;
    window->draw = MenuNameEntry_DrawSideNames;
    window->canClose = MenuNameEntry_SideWindowCanClose;
    window->check = MenuNameEntry_SideSelectionCheck;
    window->layer = 3;
    TkMenuMainRegistWindow(window);
    return window;
}

void MenuNameEntry_WindowInitNop(Task *window) {
}

s32 MenuNameEntry_KeyRowCount(void)
{
    u16 *keys;
    s32 count;

    if (TOGetFFXLang() == TO_LANG_JP) {
        if (MsGetSaveConfigEnglish() == 0) {
            if (g_TkMenuNameEntryChrId < 0) {
                keys = g_TkMenuNameEntryKeyPageTable[g_TkMenuNameEntryPage];
            } else {
                keys = g_TkMenuNameEntryKeyPage2;
            }
        } else {
            keys = g_TkMenuNameEntryKeysJpEnglish;
        }
    } else {
        keys = g_TkMenuNameEntryKeysIntl;
    }
    for (count = 0; *keys != 0; keys++) {
        count++;
    }
    return count / 3;
}

int MenuNameEntry_CursorCount(void) {
    Pt16 *entry = MenuNameEntry_CursorTable();
    int count;

    for (count = 0; entry->x != 0; entry++) {
        count++;
    }
    return count;
}

/* The keys: rows of three blocks with five characters; the table has one text for each block. */
enum { NAME_KEY_BLOCK = 5, NAME_KEY_BLOCKS = 3, NAME_KEY_COLUMNS = NAME_KEY_BLOCK * NAME_KEY_BLOCKS };

void MenuNameEntry_SetCell(int col, int row) {
    g_TkMenuNameEntryKeyCell = col + row * NAME_KEY_COLUMNS;
}

void MenuNameEntry_TypeKey(void)
{
    NameEntryCharInfo *info = MenuNameEntry_GetCharInfo();
    u16 *keys;
    u8 *text;
    int col;
    int length;
    u8 c;

    if (TOGetFFXLang() == TO_LANG_JP) {
        if (MsGetSaveConfigEnglish() == 0) {
            if (g_TkMenuNameEntryChrId < 0) {
                keys = g_TkMenuNameEntryKeyPageTable[g_TkMenuNameEntryPage];
            } else {
                keys = g_TkMenuNameEntryKeyPage2;
            }
        } else {
            keys = g_TkMenuNameEntryKeysJpEnglish;
        }
    } else {
        keys = g_TkMenuNameEntryKeysIntl;
    }
    col = g_TkMenuNameEntryKeyCell % NAME_KEY_BLOCK;
    text = TOMenuGetNameMes(keys[g_TkMenuNameEntryKeyCell / NAME_KEY_BLOCK]);
    while (col > 0) {
        c = *text++;
        if (c >= NAME_LEAD_FIRST && c <= NAME_LEAD_LAST) {
            text++;
        }
        col--;
    }
    length = 0;
    for (;;) {
        if (g_TkMenuNameEntryChars[length].lead != 0) {
            length++;
        } else {
            break;
        }
    }
    if (length >= info->maxLength) {
        length = info->maxLength - 1;
    }
    c = *text++;
    g_TkMenuNameEntryChars[length].lead = c;
    if (c >= NAME_LEAD_FIRST && c <= NAME_LEAD_LAST) {
        g_TkMenuNameEntryChars[length].trail = *text;
        g_TkMenuNameEntryChars[length].end = 0;
    } else {
        g_TkMenuNameEntryChars[length].trail = 0;
    }
    g_TkMenuNameEntryChars[length + 1].lead = 0;
}

void MenuNameEntry_DeleteKey(void)
{
    int i = 0;

    for (;;) {
        if (g_TkMenuNameEntryChars[i].lead != 0) {
            i++;
        } else {
            break;
        }
    }
    if (i != 0) {
        i--;
        g_TkMenuNameEntryChars[i].lead = 0;
    }
}

static __inline__ int MenuPadHit(int pad, int mask)
{
    return pad & mask;
}

/* The line with NAME_SIDE_CONFIRM: the tables have one line with a page before it, only the Japanese one for a word has all three */
enum { NAME_CONFIRM_LINE = 1, NAME_CONFIRM_LINE_ALL_PAGES = 3 };
/* g_TkMenuNameEntryPage: a Japanese name for a character or an aeon has the last page only */
enum { NAME_PAGE_COUNT = 3 };

/* Steps of the window (MenuNameEntry_WindowCtrl), in order from 0 */
enum {
    NAME_ENTRY_START, NAME_ENTRY_WAIT_READ, NAME_ENTRY_OPEN, NAME_ENTRY_RESTART, NAME_ENTRY_INPUT, NAME_ENTRY_COMMIT,
    NAME_ENTRY_COMMITTED, NAME_ENTRY_ASK, NAME_ENTRY_ANSWER, NAME_ENTRY_CLOSE, NAME_ENTRY_FRAME_OUT, NAME_ENTRY_DONE
};

/* Pad input while the cursor is in the side column (pages, default name, delete, confirm). Returns 1 if the question
   for the name comes up or the cursor moved; the caller does not use the result, but the merged tails show that there is one. */
static inline int MenuNameEntry_CtrlSideColumn(s32 *state, u32 rep, u32 trg, int entryCount)
{
    if (trg & OP_PAD_CIRCLE) {
        u16 id = MenuNameEntry_CursorTable()[g_TkMenuNameEntrySideCursor].y;

        switch (id) {
        case NAME_SIDE_PAGE_0:
        case NAME_SIDE_PAGE_1:
        case NAME_SIDE_PAGE_2:
            MenuNameEntry_SetCell(0, g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS);
            g_TkMenuNameEntryInSide = 0;
            PLAY_SE(MENU_SE_CURSOR);
            g_TkMenuNameEntryPage = id;
            g_TkMenuNameEntryLastSide = id;
            break;
        case NAME_SIDE_CONFIRM:
            g_TkMenuNameEntryLastSide = id;
            if (g_TkMenuNameEntryChrId < 0) {
                PLAY_SE(MENU_SE_CURSOR);
                *state = NAME_ENTRY_COMMIT;
            } else if (g_TkMenuNameEntryChars[0].lead != 0) {
                PLAY_SE(MENU_SE_CURSOR);
                *state = NAME_ENTRY_ASK;
                return 1;
            } else {
                PLAY_SE(MENU_SE_ERROR);
            }
            break;
        case NAME_SIDE_DEFAULT:
            g_TkMenuNameEntryLastSide = id;
            PLAY_SE(MENU_SE_CURSOR);
            MenuNameEntry_LoadDefaultName(g_TkMenuNameEntryChrId);
            break;
        case NAME_SIDE_DELETE:
            g_TkMenuNameEntryLastSide = id;
            if (g_TkMenuNameEntryChars[0].lead != 0) {
                PLAY_SE(MENU_SE_CANCEL);
                MenuNameEntry_DeleteKey();
            } else {
                PLAY_SE(MENU_SE_ERROR);
            }
            break;
        case NAME_SIDE_NONE:
            break;
        }
    }
    if (rep & OP_PAD_UP) {
        g_TkMenuNameEntrySideCursor--;
        if (g_TkMenuNameEntrySideCursor < 0) {
            g_TkMenuNameEntrySideCursor = entryCount - 1;
        }
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    } else if (rep & OP_PAD_DOWN) {
        g_TkMenuNameEntrySideCursor++;
        if (g_TkMenuNameEntrySideCursor >= entryCount) {
            g_TkMenuNameEntrySideCursor = 0;
        }
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    } else if (rep & OP_PAD_RIGHT) {
        /* Bug of the original, here and for the left key: the line gets the number of the page. In the Japanese table for a character
         * the lines are in another order than the pages, and line 2 is the one that deletes. */
        g_TkMenuNameEntrySideCursor = g_TkMenuNameEntryPage;
        g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
        if (g_TkMenuNameEntrySideFlag == 0) {
            MenuNameEntry_SetCell(0, g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS);
        }
        g_TkMenuNameEntryInSide = 0;
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    } else if (rep & OP_PAD_LEFT) {
        g_TkMenuNameEntrySideCursor = g_TkMenuNameEntryPage;
        g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
        if (g_TkMenuNameEntrySideFlag == 0) {
            MenuNameEntry_SetCell(NAME_KEY_COLUMNS - 1, g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS);
        }
        g_TkMenuNameEntryInSide = 0;
        SndSepPlaySimple(MENU_SE_CURSOR);
        return 1;
    }
    return 0;
}

void MenuNameEntry_WindowCtrl(Task *window)
{
    u32 rep;
    u32 trg;
    int rows;
    int entryCount;
    s32 *state;

    TOMenuGetControlPad();
    rep = TOMenuGetControlPadRep();
    trg = TOMenuGetControlPadTrg();
    TkMn2CalcStatusBGRatio();
    rows = MenuNameEntry_KeyRowCount();
    entryCount = MenuNameEntry_CursorCount();
    while (g_TkMenuNameEntryKeyCell >= rows * NAME_KEY_COLUMNS) {
        g_TkMenuNameEntryKeyCell -= NAME_KEY_COLUMNS;
    }
    state = &window->state;
    switch (*state) {
    case NAME_ENTRY_START:
        TkMenuSetHelpMessage(g_TkMenuNameEntryHelp);
        *state = NAME_ENTRY_WAIT_READ;
    case NAME_ENTRY_WAIT_READ:
        TkMenuSetHelpMessage(g_TkMenuNameEntryHelp);
        if (TOMenuGetFirstReadEndFlag() != 0) {
            *state = NAME_ENTRY_OPEN;
        }
        break;
    case NAME_ENTRY_OPEN:
        TkMn2SetMainFrameRatioDiff(-0x10);
        *state = NAME_ENTRY_INPUT;
    case NAME_ENTRY_RESTART:
        *state = NAME_ENTRY_INPUT;
    case NAME_ENTRY_INPUT:
        if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0 && g_TkMenuNameEntryChrId < 0) {
            if (MenuPadHit(trg, OP_PAD_L1) || MenuPadHit(trg, OP_PAD_L2)) {
                PLAY_SE(MENU_SE_CANCEL);
                g_TkMenuNameEntryPage--;
                if (g_TkMenuNameEntryPage < 0) {
                    g_TkMenuNameEntryPage = NAME_PAGE_COUNT - 1;
                }
                g_TkMenuNameEntrySideCursor = g_TkMenuNameEntryPage;
                g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
                rows = MenuNameEntry_KeyRowCount();
                break;
            } else if (trg & (OP_PAD_R2 | OP_PAD_R1)) {
                PLAY_SE(MENU_SE_CANCEL);
                g_TkMenuNameEntryPage++;
                if (g_TkMenuNameEntryPage >= NAME_PAGE_COUNT) {
                    g_TkMenuNameEntryPage = 0;
                }
                g_TkMenuNameEntrySideCursor = g_TkMenuNameEntryPage;
                g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
                rows = MenuNameEntry_KeyRowCount();
                break;
            }
        }
        if (trg & OP_PAD_START) {
            MenuNameEntry_CursorTable();
            PLAY_SE(MENU_SE_CURSOR);
            if (g_TkMenuNameEntryInSide != 1) {
                g_TkMenuNameEntryInSide = 1;
                g_TkMenuNameEntrySideFlag = 1;
                if (TOGetFFXLang() == TO_LANG_JP) {
                    if (MsGetSaveConfigEnglish() == 0) {
                        if (g_TkMenuNameEntryChrId < 0) {
                            g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE_ALL_PAGES;
                        } else {
                            g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
                        }
                    } else {
                        if (g_TkMenuNameEntryChrId < 0) {
                            g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
                        } else {
                            g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
                        }
                    }
                } else {
                    g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
                }
            } else {
                g_TkMenuNameEntryInSide = 0;
                g_TkMenuNameEntrySideFlag = 1;
            }
            break;
        }
        if (trg & OP_PAD_SELECT) {
            MenuNameEntry_CursorTable();
            PLAY_SE(MENU_SE_CURSOR);
            if (g_TkMenuNameEntryInSide != 1) {
                g_TkMenuNameEntryInSide = 1;
                g_TkMenuNameEntrySideFlag = 1;
            } else {
                g_TkMenuNameEntryInSide = 0;
                g_TkMenuNameEntrySideFlag = 1;
            }
            break;
        }
        if (g_TkMenuNameEntryInSide != 0) {
            MenuNameEntry_CtrlSideColumn(state, rep, trg, entryCount);
        } else {
            int col = g_TkMenuNameEntryKeyCell % NAME_KEY_COLUMNS;
            int row = g_TkMenuNameEntryKeyCell / NAME_KEY_COLUMNS;

            if (trg & OP_PAD_CIRCLE) {
                PLAY_SE(MENU_SE_CURSOR);
                MenuNameEntry_TypeKey();
            } else if (trg & OP_PAD_CROSS) {
                if (g_TkMenuNameEntryChars[0].lead != 0) {
                    PLAY_SE(MENU_SE_CANCEL);
                    MenuNameEntry_DeleteKey();
                } else {
                    PLAY_SE(MENU_SE_ERROR);
                }
            } else if (rep & OP_PAD_UP) {
                int target = row - 1;

                if (target < 0) {
                    target = rows - 1;
                }
                PLAY_SE(MENU_SE_CURSOR);
                MenuNameEntry_SetCell(col, target);
            } else if (rep & OP_PAD_DOWN) {
                int target = row + 1;

                if (target >= rows) {
                    target = 0;
                }
                PLAY_SE(MENU_SE_CURSOR);
                MenuNameEntry_SetCell(col, target);
            } else if (rep & OP_PAD_LEFT) {
                if (col == 0) {
                    g_TkMenuNameEntrySideFlag = 0;
                    g_TkMenuNameEntryInSide = 1;
                } else {
                    col--;
                }
                PLAY_SE(MENU_SE_CURSOR);
                MenuNameEntry_SetCell(col, row);
            } else if (rep & OP_PAD_RIGHT) {
                if (col < NAME_KEY_COLUMNS - 1) {
                    col++;
                } else {
                    g_TkMenuNameEntrySideFlag = 0;
                    g_TkMenuNameEntryInSide = 1;
                }
                PLAY_SE(MENU_SE_CURSOR);
                MenuNameEntry_SetCell(col, row);
            }
        }
        break;
    case NAME_ENTRY_ASK: {
        u8 *message = TOMenuGetNameMes(NAME_TEXT_ASK_CONFIRM);
        u8 *yes = TOMenuGetNameMes(NAME_TEXT_YES);
        u8 *no = TOMenuGetNameMes(NAME_TEXT_NO);

        TkMenuOpenSubCmdWindow(message, yes, no);
        TOMenuGetYesNoWindow()->layer = 5;
        *state = NAME_ENTRY_ANSWER;
        break;
    }
    case NAME_ENTRY_ANSWER: {
        Task *yesNo = TOMenuGetYesNoWindow();

        if (yesNo != 0) {
            if (yesNo->selectionStep < 0) {
                /* EE_PROTO: the original probably had no prototype here: the code keeps $v0 free for an int result. */
                EE_PROTO(int (*)(void), TOMenuCloseYesNoWindow)();
                *state = NAME_ENTRY_RESTART;
            } else if (yesNo->selectionStep != 0) {
                int selection = yesNo->selection;

                TOMenuCloseYesNoWindow();
                switch (selection) {
                case ANSWER_YES:
                    *state = NAME_ENTRY_COMMIT;
                    break;
                case ANSWER_NO:
                    *state = NAME_ENTRY_RESTART;
                    break;
                }
            }
        }
        break;
    }
    case NAME_ENTRY_COMMIT:
        MenuNameEntry_Commit();
        *state = NAME_ENTRY_COMMITTED;
        break;
    case NAME_ENTRY_COMMITTED:
        *state = NAME_ENTRY_CLOSE;
        break;
    case NAME_ENTRY_CLOSE:
        if ((TkMenuMainGetMenuActiveMask() & (1 << TK_MENU_ITEM)) == 0) {
            TkMn2SetMainFrameRatioDiff(0x10);
        }
        *state = NAME_ENTRY_FRAME_OUT;
    case NAME_ENTRY_FRAME_OUT:
        if ((TkMenuMainGetMenuActiveMask() & (1 << TK_MENU_ITEM)) != 0 || TkMn2GetMainFrameRatio() >= 0x80) {
            if (window->data.nameEntry.background != 0) {
                window->data.nameEntry.background->closeRequested = 1;
            }
            window->data.nameEntry.panel->closeRequested = 1;
            window->itemCount = 1;
            *state = NAME_ENTRY_DONE;
        }
        break;
    case NAME_ENTRY_DONE:
        break;
    }
    while (g_TkMenuNameEntryKeyCell >= rows * NAME_KEY_COLUMNS) {
        g_TkMenuNameEntryKeyCell -= NAME_KEY_COLUMNS;
    }
}

void MenuNameEntry_DrawKeyCursor(Task *window, int offsetX, int offsetY)
{
    int cell = g_TkMenuNameEntryKeyCell;
    int col = cell % NAME_KEY_COLUMNS;
    int x = offsetX + (col % NAME_KEY_BLOCK) * g_TkMenuNameEntryKeyColWidth;
    int y = offsetY + (cell / NAME_KEY_COLUMNS) * g_TkMenuNameEntryKeyRowHeight;
    int inSide;

    switch (col / NAME_KEY_BLOCK) {
    case 0:
        x += g_TkMenuNameEntryKeyBlockPos0[0];
        y += g_TkMenuNameEntryKeyBlockPos0[1];
        break;
    case 1:
        x += g_TkMenuNameEntryKeyBlockPos1[0];
        y += g_TkMenuNameEntryKeyBlockPos1[1];
        break;
    case 2:
        x += g_TkMenuNameEntryKeyBlockPos2[0];
        y += g_TkMenuNameEntryKeyBlockPos2[1];
        break;
    }
    inSide = (g_TkMenuNameEntryInSide != 0);
    if (inSide == 0) {
        TkMn2DrawHandCursor(x, y, inSide);
    }
}

void MenuNameEntry_DrawTypedName(Task *window)
{
    FlagRec plate;
    NameEntryCharInfo *info;
    int offset;
    int x;
    int y;
    int barY;
    int i;

    info = MenuNameEntry_GetCharInfo();
    plate = g_TkMenuNameEntryKeyUsePlate;
    TkMn2DrawCommonWindow(&plate);
    offset = ((10 - info->maxLength) * g_TkMenuNameEntryKeyColWidth) / 2;
    x = offset + (g_TkMenuNameEntryKeyUsePosB[0] + plate.rect[0]);
    y = plate.rect[1] + g_TkMenuNameEntryKeyUsePosB[1];
    for (i = 0; i < info->maxLength; i++) {
        char *text = (char *)&g_TkMenuNameEntryChars[i];
        if (*text == 0) {
            break;
        }
        TkMn2DrawMesL(x, y, text, 0);
        x += g_TkMenuNameEntryKeyColWidth;
    }
    x = offset + (g_TkMenuNameEntryKeyUsePosA[0] + plate.rect[0]);
    y = plate.rect[1] + g_TkMenuNameEntryKeyUsePosA[1];
    barY = plate.rect[1] + g_TkMenuNameEntryKeyUsePosB[1];
    for (i = 0; i < info->maxLength; i++) {
        TkMn2DrawRect(x, y, g_TkMenuNameEntryKeyUseCellRect[2], g_TkMenuNameEntryKeyUseCellRect[3], g_TkMenuNameEntryKeyUseColor, g_TkMenuNameEntryKeyUseColor);
        if (g_TkMenuNameEntryChars[i].lead != 0 && g_TkMenuNameEntryChars[i + 1].lead == 0) {
            TkMn2DrawWindowEntryBar(1, x, barY, g_TkMenuNameEntryKeyUseCellRect[2]);
        }
        x += g_TkMenuNameEntryKeyColWidth;
    }
}

void MenuNameEntry_DrawKeys(Task *window)
{
    u8 ch[4];
    u16 *keys;
    int x = 0;
    int y = 0;
    int block;

    if (TOGetFFXLang() == TO_LANG_JP) {
        if (MsGetSaveConfigEnglish() == 0) {
            if (g_TkMenuNameEntryChrId < 0) {
                keys = g_TkMenuNameEntryKeyPageTable[g_TkMenuNameEntryPage];
            } else {
                keys = g_TkMenuNameEntryKeyPage2;
            }
        } else {
            keys = g_TkMenuNameEntryKeysJpEnglish;
        }
    } else {
        keys = g_TkMenuNameEntryKeysIntl;
    }
    block = 0;
    while (1) {
        u16 id;
        u8 *text;
        int charX;
        u8 c;

        switch (block % NAME_KEY_BLOCKS) {
        case 0:
            x = g_TkMenuNameEntryKeyBlockPos0[0];
            y = g_TkMenuNameEntryKeyBlockPos0[1];
            break;
        case 1:
            x = g_TkMenuNameEntryKeyBlockPos1[0];
            y = g_TkMenuNameEntryKeyBlockPos1[1];
            break;
        case 2:
            x = g_TkMenuNameEntryKeyBlockPos2[0];
            y = g_TkMenuNameEntryKeyBlockPos2[1];
            break;
        }
        y += g_TkMenuNameEntryKeyRowHeight * (block / NAME_KEY_BLOCKS);
        id = *keys++;
        if (id == 0) {
            break;
        }
        text = TOMenuGetNameMes(id);
        charX = x;
        while ((c = *text++) != 0) {
            if (c >= NAME_LEAD_FIRST && c <= NAME_LEAD_LAST) {
                ch[0] = c;
                ch[1] = *text++;
                ch[2] = 0;
            } else {
                ch[0] = c;
                ch[1] = 0;
            }
            TkMn2DrawMesL(charX, y, ch, 0);
            charX += g_TkMenuNameEntryKeyColWidth;
        }
        block++;
    }
}

void MenuNameEntry_Draw(Task *window)
{
    FlagRec plate;

    TkMenuDrawKick();
    TkMenuDrawKick();
    TkVU1SyncPath_thunk();
    TkMn2DrawInitPacket();
    plate = g_TkMenuNameEntryFramePlate;
    TkMn2DrawCommonWindow(&plate);
    MenuNameEntry_DrawTypedName(window);
    MenuNameEntry_DrawKeys(window);
    MenuNameEntry_DrawKeyCursor(window, 0, 0);
    TkMn2DrawKickSyncPacket();
}

int MenuNameEntry_WindowCanClose(Task *window) { return 1; }

Task *TkMenuOpenNameEntryWindow(int mode, int chr)
{
    Task *window;

    if (chr < 0 || chr >= SUMMON_ID_END) {
        chr = -1;
        mode = 1;
    }
    g_TkMenuNameEntryHelp = 0;
    if (chr < 0) {
        g_TkMenuNameEntryHelp = TOMenuGetNameMes(NAME_TEXT_HELP_WORD);
    } else if ((TkMn2GetMenuMode() & TK_MENU_MODE_NAME_ENTRY) != 0 && chr >= SUMMON_ID_FIRST) {
        g_TkMenuNameEntryHelp = TOMenuGetNameMes(NAME_TEXT_HELP_SUMMON);
    } else {
        g_TkMenuNameEntryHelp = TOMenuGetNameMes(NAME_TEXT_HELP);
    }
    TkMn2InitStatusBG();
    TMn2SetStatusBGDiff(MENU_RATIO_STEP(12));
    window = TkMenuMainAllocWindow();
    window->data.nameEntry.mode = mode;
    window->data.nameEntry.chr = chr;
    window->onRegister = MenuNameEntry_WindowInitNop;
    window->update = MenuNameEntry_WindowCtrl;
    window->draw = MenuNameEntry_Draw;
    window->canClose = MenuNameEntry_WindowCanClose;
    window->layer = 4;
    TkMenuMainRegistWindow(window);
    g_TkMenuNameEntryChrId = chr;
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0 && g_TkMenuNameEntryChrId >= 0) {
        g_TkMenuNameEntryPage = NAME_SIDE_PAGE_2;
    } else {
        g_TkMenuNameEntryPage = NAME_SIDE_PAGE_0;
    }
    g_TkMenuNameEntryLastSide = g_TkMenuNameEntryPage;
    g_TkMenuNameEntryKeyCell = 0;
    if (mode == 0) {
        window->data.nameEntry.background = MenuNameEntry_OpenCharWindow(chr);
        g_TkMenuNameEntryInSide = 1;
        if (TOGetFFXLang() == TO_LANG_JP) {
            if (MsGetSaveConfigEnglish() == 0) {
                if (g_TkMenuNameEntryChrId < 0) {
                    g_TkMenuNameEntrySideCursor = 0;
                } else {
                    g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
                }
            } else {
                g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
            }
        } else {
            g_TkMenuNameEntrySideCursor = NAME_CONFIRM_LINE;
        }
    } else {
        window->data.nameEntry.background = 0;
        g_TkMenuNameEntryInSide = 0;
        g_TkMenuNameEntrySideCursor = 0;
    }
    MenuNameEntry_LoadLayout();
    TkMn2GetStatusPos();
    window->data.nameEntry.panel = MenuNameEntry_RegistWindow();
    if (chr >= 0) {
        MenuNameEntry_ParseName(TOGetSaveChrName(chr));
    } else {
        TkGetSaveEventAddress();
        MenuNameEntry_ParseName((u8 *)g_TkMenuNameEntryEmptyName);
    }
    g_TkMenuNameEntryWindow = window;
    return window;
}

void MenuNameEntry_SleepWhenDone(void)
{
    if (g_TkMenuNameEntryWindow->itemCount != 0) {
        TkMenuMainSleepMenu(TK_MENU_NAME_ENTRY);
        TOClearAllEntries();
    }
}
