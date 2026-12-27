/* Core of the message windows, eight for the field and eight shared by battle and menu. It opens, steps, draws and closes a window through its
 * handlers, sets its text, type and area, and measures the text to place the choices and number fields. It looks up
 * font glyphs, fills in the variable parts (macros) from arguments, names and the macro dictionary file, and reads
 * the pad for the windows. to_209460.c calls it every frame. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_vram.h"
#include "ffx/menu_popup.h"
#include "ffx/globals.h"
#include "ffx/gs_psm.h"
#include "ffx/op_pad.h"
#include "ffx/disc_ptr.h"
#include "ffx/message_codes.h"
#include "ffx/message_text.h"
#include "ffx/language.h"
#include "ffx/menu_files.h"

enum {
    /* In the Japanese font these three are drawn as a space with a width of its own */
    CHARACTER_JP_SPACE = 0x5C, CHARACTER_JP_SPACE_2 = 0x5D, CHARACTER_JP_SPACE_3 = 0x5E,
    JP_SPACE_W = 10
};
/* 26 characters of the main font that stand two pixels lower, counted from the first one */
enum { FONT_LOWER_FIRST = 0xEA, FONT_LOWER_END = 0x104 };
/* The left stick counts as a direction key outside of these limits */
enum { STICK_LOW = 0x18, STICK_HIGH = 0xE8 };
/* A held button is repeated after 7 frames, then after each 3 */
enum { REPEAT_FRAMES = 7, REPEAT_AGAIN = 4 };
enum { MACRO_ARG_COUNT = 32 }; /* arguments of a window */
enum { MACRO_DIC_SECTIONS = 16 };

extern TOMsgWindow g_TOMsgWindowBufA[];
extern TOMsgWindow g_TOMsgWindowBufB[];
extern MessageInput g_TOMsgSelectBufA[MESSAGE_WINDOW_COUNT];
extern MessageInput g_TOMsgSelectBufB[MESSAGE_WINDOW_COUNT];
extern MenuMacroArg g_TOMacroCmdBufA[][MACRO_ARG_COUNT];
extern MenuMacroArg g_TOMacroCmdBufB[][MACRO_ARG_COUNT];
extern u8 g_TOMacroFallbackText[];
extern u8 g_TOMacroTextBuf[];
void TODrawSelectCursor(int id);
char *TOFuncMacroCmdValue(MenuMacroArg *arg);

u8 *TOSkipWords(u8 *text, int count)
{
    while (count != 0) {
        u8 code = *text;

        if (code <= 2) {
            count--;
        }
        if (code >= MESSAGE_SHEET_MENU) {
            count--;
        }
        text = TOSkipCode(text);
    }
    return text;
}

void *TOMessageGetBuildDateString(void)
{
    return &g_TOMessageBuildDateString;
}

void TOApplyMacroCommandBaseType(int id)
{
    int j;

    for (j = 0; j < MACRO_ARG_COUNT; j++) {
        g_TOMacroCmds[id][j]->type = g_TOMacroCmds[id][j]->baseType;
    }
    for (j = 0; j < MACRO_ARG_COUNT; j++) {
        g_TOMacroCmds[id][j]->baseType = MACRO_ARG_NONE;
    }
}

void TOInitMessage(int id)
{
    int j;

    memset(g_TOMsgWindows[id], 0, sizeof(TOMsgWindow));
    memset(g_TOMsgSelects[id], 0, sizeof(MessageInput));
    g_TOMsgWindows[id]->slot = g_TOMsgSelects[id];
    for (j = 0; j < MACRO_ARG_COUNT; j++) {
        g_TOMacroCmds[id][j]->type = g_TOMacroCmds[id][j]->baseType;
    }
}

void TOSetExeMessageArea(s32 area)
{
    int i, j;

    if (area == MESSAGE_AREA_MAIN) {
        for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
            g_TOMsgWindows[i] = &g_TOMsgWindowBufA[i];
            g_TOMsgSelects[i] = &g_TOMsgSelectBufA[i];
        }
        for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
            for (j = 0; j < MACRO_ARG_COUNT; j++) {
                g_TOMacroCmds[i][j] = &g_TOMacroCmdBufA[i][j];
            }
        }
    } else {
        for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
            g_TOMsgWindows[i] = &g_TOMsgWindowBufB[i];
            g_TOMsgSelects[i] = &g_TOMsgSelectBufB[i];
        }
        for (i = 0; i < MESSAGE_WINDOW_COUNT; i++) {
            for (j = 0; j < MACRO_ARG_COUNT; j++) {
                g_TOMacroCmds[i][j] = &g_TOMacroCmdBufB[i][j];
            }
        }
    }
}

void TOInitMacroCmd(int id)
{
    int index;

    for (index = 0; index < MACRO_ARG_COUNT; index++) {
        g_TOMacroCmds[id][index]->baseType = MACRO_ARG_NONE;
        g_TOMacroCmds[id][index]->type = MACRO_ARG_NONE;
        g_TOMacroCmds[id][index]->value = -1;
    }
}

TOMsgWindow *_TOGetMessageStructAdrs(s32 id)
{
    return g_TOMsgWindows[id];
}

MessageInput *_TOGetSelectStructAdrs(s32 id)
{
    return g_TOMsgSelects[id];
}

void TOOpenMessage(int id)
{
    g_TOMsgWindows[id]->open = 1;
    g_TOMsgWindows[id]->state = MESSAGE_STATE_NONE;
    g_TOMsgWindows[id]->fn[MESSAGE_FN_INIT](g_TOMsgWindows[id]);
    g_TOMsgWindows[id]->fn[MESSAGE_FN_CURRENT] = g_TOMsgWindows[id]->fn[MESSAGE_FN_REVEAL];
    g_TOMsgWindows[id]->initWindow(g_TOMsgWindows[id]);
}

int TOControlMessage(int id)
{
    TOMsgWindow *window = g_TOMsgWindows[id];

    if (window->open != 1) {
        return 0;
    }
    if (window->fn[MESSAGE_FN_CURRENT] == 0) {
        return 0;
    }
    return window->fn[MESSAGE_FN_CURRENT](window);
}

void TOCloseMessage(int id)
{
    TOMsgWindow *window = g_TOMsgWindows[id];

    if (window->open != 0) {
        window->state = MESSAGE_STATE_END;
        window->fn[MESSAGE_FN_CURRENT] = window->fn[MESSAGE_FN_CLOSE];
    }
}

void TODrawMessage(int id)
{
    if (g_TOMsgWindows[id]->open == 0) {
        return;
    }
#ifndef FFX_MSG_LEGACY
    if (g_TOMsgWindows[id]->hidden == 1) {
        return;
    }
#endif
    if (g_TOMsgWindows[id]->hasInput == 1 && TOGetWindowStatus(id) == WINDOW_STATE_OPEN && g_TOMsgWindows[id]->inputMode == MESSAGE_INPUT_NUMBER) {
        TODrawSelectCursor(id);
    }
    if (TOGetMessageWindowMode() == MESSAGE_WINDOW_MODE_MOVIE) {
        _TODrawMovieMessageWaitNamesp(g_TOMsgWindows[id]);
    } else {
        g_TOMsgWindows[id]->draw(g_TOMsgWindows[id]);
    }
    if (g_TOMsgWindows[id]->hasInput == 1 && TOGetWindowStatus(id) == WINDOW_STATE_OPEN && g_TOMsgWindows[id]->inputMode == MESSAGE_INPUT_CHOICE) {
        TODrawSelectCursor(id);
    }
}

void TODrawSelectCursor(int id)
{
    TextItem *item = &g_TOTextItem;

    memset(item, 0, sizeof(TextItem));
    if (g_TOMsgWindows[id]->state == MESSAGE_STATE_WAIT) {
        if (g_TOMsgSelects[id]->state == MESSAGE_CHOICE_NONE) {
            g_TOMsgSelects[id]->state = MESSAGE_CHOICE_OPEN;
        }
    }
    if (g_TOMsgSelects[id]->state == MESSAGE_CHOICE_OPEN) {
        item->col.c[0] = 0x70;
        item->col.c[1] = 0x70;
        item->col.c[2] = 0x10;
        item->col.c[3] = 0x80;
        item->box.x0 = g_TOMsgWindows[id]->box.x0 + g_TOMsgSelects[id]->entries[g_TOMsgSelects[id]->cursor].x;
        item->box.y0 = g_TOMsgWindows[id]->box.y0 + g_TOMsgSelects[id]->entries[g_TOMsgSelects[id]->cursor].y - 2;
        item->box.x1 = item->box.x0 + g_TOMsgSelects[id]->entries[g_TOMsgSelects[id]->cursor].width;
        item->box.y1 = item->box.y0 + 2;
        if (g_TOMsgWindows[id]->inputMode == MESSAGE_INPUT_NUMBER) {
            if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
                TODrawBoxXYWHC2(item->box.x0, item->box.y0 - 0x12, 0xC, 0x16, 0x80008080, 0x80008080);
            } else {
                TODrawBoxXYWHC2(item->box.x0, item->box.y0 - 0x12, 8, 0x14, 0x80008080, 0x80008080);
            }
        } else {
            TOMakePktShapeCursor(MENU_CURSOR_ARROW, item->box.x0, item->box.y0 - 0x14);
        }
    }
}

int TOSetMessageType(int id, int flags)
{
    g_TOMsgWindows[id]->type = flags & MESSAGE_TYPE_MASK;
    if (flags & MESSAGE_ALBHED) {
        g_TOMsgWindows[id]->albhed = MESSAGE_ALBHED;
    } else {
        g_TOMsgWindows[id]->albhed = 0;
    }
    if (flags & MESSAGE_TYPE_EDGE) {
        if (flags & MESSAGE_TYPE_ITALIC) {
            g_TOMsgWindows[id]->fontMode = FONT_MODE_ITALIC;
        } else {
            g_TOMsgWindows[id]->fontMode = FONT_MODE_EDGE;
        }
    } else {
        g_TOMsgWindows[id]->fontMode = FONT_MODE_SHADOW;
    }
    if (flags & MESSAGE_TYPE_ALWAYS_DRAW) {
        g_TOMsgWindows[id]->alwaysDraw = 1;
    } else {
        g_TOMsgWindows[id]->alwaysDraw = 0;
    }
#ifndef FFX_MSG_LEGACY
    if (flags & MESSAGE_TYPE_AUTO_PAGE) {
        g_TOMsgWindows[id]->autoPage = 1;
    } else {
        g_TOMsgWindows[id]->autoPage = 0;
    }
#endif
    if (!((MsGetSaveMenu()->options.flags >> SAVE_OPTION_VOICE) & 1)) {
        g_TOMsgWindows[id]->alwaysDraw = 1;
    }
    if (g_TOMsgWindows[id]->type == 3) {
        if (flags & MESSAGE_TYPE_ITALIC) {
            g_TOMsgWindows[id]->fontMode = FONT_MODE_ITALIC;
        } else {
            g_TOMsgWindows[id]->fontMode = FONT_MODE_EDGE;
        }
    }
    TOInitMessageCallBack(g_TOMsgWindows[id]);
    return 0;
}

void TOSetMessageFunc(s32 id, s32 func)
{
    TOMsgWindow *window = g_TOMsgWindows[id];

    if (window->open != 0) {
        if (window->fn[func] != 0) {
            window->fn[MESSAGE_FN_CURRENT] = window->fn[func];
        }
    }
}

int TOGetWordCount(int id, u8 *text)
{
    int count = 0;
    while (*text >= MESSAGE_NEWLINE) {
        switch (TOGetGroup(*text)) {
        case MESSAGE_GROUP_CHARACTER:
            count++;
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*text == MESSAGE_INPUT && (text[1] >= MESSAGE_INPUT_DIGITS && text[1] < MESSAGE_INPUT_DIGITS_END))
                count += TOGetChangeMacroWordCount(id, text);
            if (*text == MESSAGE_BUTTON) count++;
            if (*text == MESSAGE_WAIT && text[1] >= MESSAGE_WAIT_FRAMES) count++;
            break;
        case MESSAGE_GROUP_MACRO:
            count += TOGetChangeMacroWordCount(id, text);
            break;
        }
        text = TOSkipCode(text);
    }
    return count;
}

int TOGetWordCountLimit(int id, u8 *text, int limit)
{
    int count = 0;
    while (*text > limit) {
        switch (TOGetGroup(*text)) {
        case MESSAGE_GROUP_CHARACTER:
            count++;
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*text == MESSAGE_INPUT && (text[1] >= MESSAGE_INPUT_DIGITS && text[1] < MESSAGE_INPUT_DIGITS_END))
                count += TOGetChangeMacroWordCount(id, text);
            if (*text == MESSAGE_BUTTON) count++;
            if (*text == MESSAGE_WAIT && text[1] >= MESSAGE_WAIT_FRAMES) count++;
            break;
        case MESSAGE_GROUP_MACRO:
            count += TOGetChangeMacroWordCount(id, text);
            break;
        }
        text = TOSkipCode(text);
    }
    return count;
}

u8 *TOGetPageEndAddress(u8 *text)
{
    while (*text > MESSAGE_PAGE_2) {
        text = TOSkipCode(text);
    }
    return text;
}

void TOSetNewPageMessage(int id)
{
    TOMsgWindow *window = g_TOMsgWindows[id];

    if (*window->text != 0) {
        window->initWindow(window);
    }
}

u8 *TOGetFontInfo(u8 *text, void *out)
{
    TOGlyphInfo *glyph = out;
    int index = 0;
    s16 base;

    if (g_TOMenuOpenFlag == 1) {
        if (TOGetFFXLang() == TO_LANG_JP) {
            base = MsGetSaveConfigEnglish() != 0 ? TO_VRAM_FONT_ENGLISH : TO_VRAM_FONT;
        } else {
            base = TO_VRAM_FONT;
        }
    } else {
        base = TO_VRAM_FONT;
    }
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0 &&
        (*text == CHARACTER_JP_SPACE || *text == CHARACTER_JP_SPACE_2 || *text == CHARACTER_JP_SPACE_3)) {
        index = MESSAGE_CHARACTER_SPACE - MESSAGE_CHARACTER_FIRST;
        glyph->psm = SCE_GS_PSMT4;
        glyph->tbp = base;
        glyph->height = TO_FONT_CELL_H;
        glyph->offsetY = 0;
        glyph->width = JP_SPACE_W;
        glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
        glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
        glyph->u1 = glyph->u0 + JP_SPACE_W;
        glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
        glyph->clut = 0;
        return text + 1;
    } else if (*text >= MESSAGE_SHEET_MAIN) {
        s8 *widths = TOGetFontWidthTblAdrs(TOGetInternationalBaseDicType());
        if (*text < MESSAGE_CHARACTER_FIRST) {
            index = (*text++ - MESSAGE_SHEET_MAIN + 1) * MESSAGE_SHEET_CHARACTERS;
        }
        index += *text - MESSAGE_CHARACTER_FIRST;
        glyph->tbp = base;
        glyph->psm = SCE_GS_PSMT4;
        if (index >= FONT_LOWER_FIRST && index < FONT_LOWER_END) {
            glyph->offsetY = 2;
        } else {
            glyph->offsetY = 0;
        }
        glyph->width = widths[index];
        glyph->height = TO_FONT_CELL_H;
        glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
        glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
        glyph->u1 = glyph->u0 + glyph->width;
        glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
        glyph->clut = index & 1;
        return text + 1;
    } else if (*text >= MESSAGE_SHEET_EVENT && *text < MESSAGE_SHEET_MAIN) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_EVENT);
        index = (*text - MESSAGE_SHEET_EVENT) * MESSAGE_SHEET_CHARACTERS;
        index += text[1] - MESSAGE_CHARACTER_FIRST;
        glyph->tbp = TO_VRAM_FONT_EXTRA;
        glyph->offsetY = 0;
        glyph->psm = SCE_GS_PSMT4;
        glyph->width = widths[index];
        glyph->height = TO_FONT_CELL_H;
        glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
        glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
        glyph->u1 = glyph->u0 + glyph->width;
        glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
        glyph->clut = index & 1;
        return text + 2;
    } else if (*text >= MESSAGE_SHEET_BATTLE && *text < MESSAGE_SHEET_EVENT) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_BATTLE);
        index = (*text - MESSAGE_SHEET_BATTLE) * MESSAGE_SHEET_CHARACTERS;
        index += text[1] - MESSAGE_CHARACTER_FIRST;
        glyph->tbp = TO_VRAM_FONT_EXTRA;
        glyph->offsetY = 0;
        glyph->psm = SCE_GS_PSMT4;
        glyph->width = widths[index];
        glyph->height = TO_FONT_CELL_H;
        glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
        glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
        glyph->u1 = glyph->u0 + glyph->width;
        glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
        glyph->clut = index & 1;
        return text + 2;
    } else if (*text >= MESSAGE_SHEET_MENU && *text < MESSAGE_SHEET_BATTLE) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_MENU);
        index = (*text - MESSAGE_SHEET_MENU) * MESSAGE_SHEET_CHARACTERS;
        index += text[1] - MESSAGE_CHARACTER_FIRST;
        glyph->tbp = TO_VRAM_FONT_EXTRA;
        glyph->offsetY = 0;
        glyph->psm = SCE_GS_PSMT4;
        glyph->width = widths[index];
        glyph->height = TO_FONT_CELL_H;
        glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
        glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
        glyph->u1 = glyph->u0 + glyph->width;
        glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
        glyph->clut = index & 1;
        return text + 2;
    }
    return text;
}

u8 *TOGetFontInfoInterMode(u8 *text, void *out, int mode)
{
    TOGlyphInfo *glyph = out;
    int index = 0;

    if (TOGetFFXLang() == TO_LANG_JP && mode == 0) {
        if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0 &&
            (*text == CHARACTER_JP_SPACE || *text == CHARACTER_JP_SPACE_2 || *text == CHARACTER_JP_SPACE_3)) {
            index = MESSAGE_CHARACTER_SPACE - MESSAGE_CHARACTER_FIRST;
            glyph->tbp = TO_VRAM_FONT;
            glyph->psm = SCE_GS_PSMT4;
            glyph->height = TO_FONT_CELL_H;
            glyph->offsetY = 0;
            glyph->width = JP_SPACE_W;
            glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
            glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
            glyph->u1 = glyph->u0 + JP_SPACE_W;
            glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
            glyph->clut = index & 1;
            return text + 1;
        } else if (*text >= MESSAGE_SHEET_MAIN) {
            s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_MAIN);
            if (*text < MESSAGE_CHARACTER_FIRST) {
                index = (*text++ - MESSAGE_SHEET_MAIN + 1) * MESSAGE_SHEET_CHARACTERS;
            }
            index += *text - MESSAGE_CHARACTER_FIRST;
            glyph->tbp = TO_VRAM_FONT;
            glyph->psm = SCE_GS_PSMT4;
            if (index >= FONT_LOWER_FIRST && index < FONT_LOWER_END) {
                glyph->offsetY = 2;
            } else {
                glyph->offsetY = 0;
            }
            glyph->width = widths[index];
            glyph->height = TO_FONT_CELL_H;
            glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
            glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
            glyph->u1 = glyph->u0 + glyph->width;
            glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
            glyph->clut = index & 1;
            return text + 1;
        }
    } else if (*text >= MESSAGE_SHEET_MAIN) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_ENGLISH);
        index = *text - MESSAGE_CHARACTER_FIRST;
        glyph->tbp = TO_VRAM_FONT_ENGLISH;
        glyph->psm = SCE_GS_PSMT4;
        glyph->width = widths[index];
        glyph->height = TO_FONT_CELL_H;
        glyph->u0 = ((index % TO_FONT_ROW) / 2) * TO_FONT_CELL_W;
        glyph->v0 = (index / TO_FONT_ROW) * TO_FONT_CELL_H;
        glyph->u1 = glyph->u0 + glyph->width;
        glyph->v1 = glyph->v0 + TO_FONT_CELL_H;
        glyph->clut = index & 1;
        return text + 1;
    }
    return text;
}

u8 *TOGetFontWidthInterMode(u8 *text, int flags, int *width)
{
    return TOGetFontWidth(text, flags, width, TOGetInternationalBaseDicType());
}

u8 *TOGetFontWidthForLang(u8 *text, int flags, int *width, int mode)
{
    if (TOGetFFXLang() == TO_LANG_JP && mode == 0) {
        return TOGetFontWidth(text, flags, width, TO_FONT_MAIN);
    }
    return TOGetFontWidth(text, flags, width, TO_FONT_ENGLISH);
}

u8 *TOGetFontWidth(u8 *text, int flags, int *width, int dict)
{
    int glyphWidth HOST_ONLY(= 0); /* not set in the original for a control code, a byte below MESSAGE_SHEET_MENU */

    if (*text >= MESSAGE_CHARACTER_FIRST) {
        glyphWidth = TOGetFontWidthTblAdrs(dict)[*text - MESSAGE_CHARACTER_FIRST];
    }
    if (*text >= MESSAGE_SHEET_MAIN && *text < MESSAGE_CHARACTER_FIRST) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_MAIN);
        int index = (*text - MESSAGE_SHEET_MAIN + 1) * MESSAGE_SHEET_CHARACTERS;
        index -= MESSAGE_CHARACTER_FIRST;
        glyphWidth = widths[index + text[1]];
    }
    if (*text >= MESSAGE_SHEET_EVENT && *text < MESSAGE_SHEET_MAIN) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_EVENT);
        int index = (*text - MESSAGE_SHEET_EVENT) * MESSAGE_SHEET_CHARACTERS;
        index -= MESSAGE_CHARACTER_FIRST;
        glyphWidth = widths[index + text[1]];
    }
    if (*text >= MESSAGE_SHEET_BATTLE && *text < MESSAGE_SHEET_EVENT) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_BATTLE);
        int index = (*text - MESSAGE_SHEET_BATTLE) * MESSAGE_SHEET_CHARACTERS;
        index -= MESSAGE_CHARACTER_FIRST;
        glyphWidth = widths[index + text[1]];
    }
    if (*text >= MESSAGE_SHEET_MENU && *text < MESSAGE_SHEET_BATTLE) {
        s8 *widths = TOGetFontWidthTblAdrs(TO_FONT_MENU);
        int index = (*text - MESSAGE_SHEET_MENU) * MESSAGE_SHEET_CHARACTERS;
        index -= MESSAGE_CHARACTER_FIRST;
        glyphWidth = widths[index + text[1]];
    }
    if (flags == FONT_MODE_SHADOW) {
        glyphWidth += FONT_SHADOW_GAP;
    }
    if (flags == FONT_MODE_EDGE || flags == FONT_MODE_ITALIC) {
        glyphWidth += FONT_EDGE_GAP;
    }
    *width = glyphWidth;
    if (*text >= MESSAGE_CHARACTER_FIRST) {
        text += 1;
    } else {
        text += 2;
    }
    return text;
}

int TOCountLineBreaks(u8 *text)
{
    int count = 0;

    while (*text) {
        if (*text == MESSAGE_INPUT && text[1] != MESSAGE_INPUT_ENTRY_END) {
            count++;
        }
        text = TOSkipCode(text);
    }
    return count;
}

s32 TOSetMessageAuto(s32 id, u8 *text, u8 *alternateText)
{
    s32 swapFlag;

    swapFlag = TOGetFFXLangSwapFlag();
    if (swapFlag == 1 && MsGetSaveConfigEnglish() == swapFlag) {
        if (g_TkMenuTutoActive == 1) {
            alternateText = text;
        }
    }
#ifdef FFX_MSG_EARLY
    g_TOMsgWindows[id]->pageStart = text;
#else
    g_TOMsgWindows[id]->primaryText = text;
    g_TOMsgWindows[id]->alternateText = alternateText;
    g_TOMsgWindows[id]->primaryPage = text;
    g_TOMsgWindows[id]->alternatePage = alternateText;
    swapFlag = TOGetFFXLangSwapFlag();
    if (swapFlag == 1 && MsGetSaveConfigEnglish() == swapFlag) {
#ifndef FFX_MSG_LEGACY
        g_TOMsgWindows[id]->messageStart = g_TOMsgWindows[id]->alternateText;
#endif
        g_TOMsgWindows[id]->pageStart = g_TOMsgWindows[id]->alternatePage;
    } else {
#ifndef FFX_MSG_LEGACY
        g_TOMsgWindows[id]->messageStart = g_TOMsgWindows[id]->primaryText;
#endif
        g_TOMsgWindows[id]->pageStart = g_TOMsgWindows[id]->primaryPage;
    }
#endif
    g_TOMsgWindows[id]->macroColumn = 0;
    if (MsGetSaveConfigCreditName() == 1) {
        g_TOMsgWindows[id]->creditName = 1;
    } else {
        g_TOMsgWindows[id]->creditName = 0;
    }
    return g_TOMsgWindows[id]->initText(g_TOMsgWindows[id]);
}

int TOSwapRenewMessage(TOMsgWindow *window)
{
    s16 prefixW = 0;
    s16 prefixH = 0;
    u8 *text;

    window->initText(window);
    text = window->pageStart;
    if (window->type == 0) {
        int words;
        s16 boxX, boxY;

#ifndef FFX_MSG_LEGACY
        window->hidden = 0;
#endif
        words = TOGetWordCount(window->id, text);
        window->pageWords = words;
        window->shownWords = words;
        window->drawnWords = words;
        _TOGetMessageWH(window->id, text, &window->textW, &window->textH, window->fontMode, MESSAGE_SCAN_PAGE);
        if (TOGetMessageWindowMode() == MESSAGE_WINDOW_MODE_MOVIE) {
            boxX = window->x + (window->w - window->textW) / 2;
            boxY = 1;
        } else {
            boxX = window->x + (window->w - window->textW) / 2;
            boxY = window->y + (window->h - window->textH) / 2;
        }
        TOSetRectDirect(&window->box.x0, boxX, boxY, window->textW, window->textH);
        if (window->hasInput == 1) {
            _TOScanSelecterWH(window->id, window->pageStart, window->fontMode, MESSAGE_SCAN_PAGE);
        }
    } else {
        window->prefixWords = TOGetWordCountLimit(window->id, text, MESSAGE_NEWLINE);
#ifndef FFX_MSG_LEGACY
        window->totalWords = window->prefixWords;
        if (window->prefixWords > 0) {
            window->totalWords += TOGetWordCountLimit(window->id, g_TONameSeparatorMacro, MESSAGE_END);
        }
#endif
        if (window->creditName == 1) {
            text = _TOGetMessageWH(window->id, text, &prefixW, &prefixH, window->fontMode, window->albhed | MESSAGE_SCAN_LINE);
            if (prefixW > 0) {
                prefixW += TOGetChangeMacroWidth(window->id, g_TONameSeparatorMacro, window->fontMode);
            }
            window->prefixWidth = prefixW;
            _TOGetMessageWH(window->id, text, &window->textW, &window->textH, window->fontMode, window->albhed | MESSAGE_SCAN_PAGE);
            window->textW += prefixW;
#ifdef FFX_MSG_LEGACY
            window->shownWords = window->prefixWords;
#else
            window->shownWords = window->totalWords;
#endif
        } else {
            text = _TOGetMessageWH(window->id, text, &prefixW, &prefixH, window->fontMode, window->albhed | MESSAGE_SCAN_LINE);
            _TOGetMessageWH(window->id, text, &window->textW, &window->textH, window->fontMode, window->albhed | MESSAGE_SCAN_PAGE);
        }
        TOSetRectDirect(&window->box.x0, (s16)(window->x + (window->w - window->textW) / 2), (s16)(window->y + (window->h - window->textH) / 2), window->textW, window->textH);
        window->pageWords = TOGetWordCount(window->id, window->pageStart);
        if (window->creditName == 1 && window->prefixWords > 0) {
            window->pageWords += TOGetWordCount(0, TOGetChangeMacroAddress(0, g_TONameSeparatorMacro));
        }
#ifndef FFX_MSG_LEGACY
        if (window->prefixWords > 0) {
            if (window->creditName == 1) {
                if (window->pageWords == window->totalWords) {
                    window->hidden = 1;
                }
            } else {
                if (window->pageWords == window->prefixWords) {
                    window->hidden = 1;
                }
            }
        }
#endif
        window->shownWords = window->pageWords;
        window->drawnWords = window->pageWords;
        if (window->hasInput == 1) {
            _TOScanSelecterWH(window->id, window->pageStart, window->fontMode, MESSAGE_SCAN_PAGE);
        }
    }
    return 0;
}

void TOSetMessageText(int id, u8 *text)
{
    g_TOMsgWindows[id]->pageStart = text;
    g_TOMsgWindows[id]->text = TOGetPageEndAddress(text);
}

void TOSetMessageArea(int id, int x, int y, int w, int h)
{
    TOMsgWindow *window = g_TOMsgWindows[id];

    window->w = w;
    window->h = h;
    window->x = x;
    window->y = y;
    window->x1 = x + w;
    window->y1 = y + h;
}

void TOSetRectDirect(s16 *rect, int x, int y, int w, int h)
{
    rect[0] = x;
    rect[1] = y;
    rect[2] = x + w;
    rect[3] = y + h;
}

int TOGetTableKind2Byte7(int id)
{
    MessageInput *input = g_TOMsgSelects[id];

    if (input->state != MESSAGE_CHOICE_DONE) {
        return -1;
    }
    return input->choiceCount;
}

u8 *TOGetTableKind2Data(int id)
{
    MessageInput *input = g_TOMsgSelects[id];

    if (input->state != MESSAGE_CHOICE_DONE) {
        return 0;
    }
    return input->choices;
}

void TOGetPadStatus(void)
{
    int i;
    u16 mask;
    u16 *hold;
    u16 *trigger;
    u16 *repeat;
    u16 previousHold = toPad.hold;
    u16 previousStickHold = toPad.stickHold;

    toPad.hold = 0;
    toPad.trigger = 0;
    toPad.repeat = 0;
    toPad.stickHold = 0;
    toPad.stickTrigger = 0;
    toPad.stickRepeat = 0;
    if (toPad.scanRequest == 0 && toPad.b1 == 0) {
        return;
    }
    toPad.hold = TkGetControlerHist(0, 0, 0);
    toPad.trigger = toPad.hold & (previousHold ^ toPad.hold);
    toPad.leftX = TkGetControlerAnalogHist(0, 0, PAD_AXIS_LEFT_X, 0);
    toPad.leftY = TkGetControlerAnalogHist(0, 0, PAD_AXIS_LEFT_Y, 0);
    toPad.stickHold = toPad.hold & ~OP_PAD_DIRECTIONS;
    if (toPad.leftY < STICK_LOW) {
        toPad.stickHold |= OP_PAD_UP;
    }
    if (toPad.leftY > STICK_HIGH) {
        toPad.stickHold |= OP_PAD_DOWN;
    }
    if (toPad.leftX < STICK_LOW) {
        toPad.stickHold |= OP_PAD_LEFT;
    }
    if (toPad.leftX > STICK_HIGH) {
        toPad.stickHold |= OP_PAD_RIGHT;
    }
    toPad.stickTrigger = toPad.stickHold & (previousStickHold ^ toPad.stickHold);
    if ((toPad.hold & OP_PAD_DIRECTIONS) == 0) {
        hold = &toPad.stickHold;
        trigger = &toPad.stickTrigger;
        repeat = &toPad.stickRepeat;
    } else {
        hold = &toPad.hold;
        trigger = &toPad.trigger;
        repeat = &toPad.repeat;
    }
    for (i = 0; i < 16; i++) {
        mask = 1 << i;
        if (mask == OP_PAD_START || mask == OP_PAD_SELECT) {
            continue;
        }
        if ((*trigger & mask) && toPad.repeatTimer[i] == 0) {
            *repeat |= mask;
        }
        if (!(*trigger & mask)) {
            toPad.repeatTimer[i]++;
        }
        if (!(*hold & mask)) {
            toPad.repeatTimer[i] = 0;
        }
        if (toPad.repeatTimer[i] == REPEAT_FRAMES) {
            *repeat |= mask;
            toPad.repeatTimer[i] = REPEAT_AGAIN;
        }
    }
    if ((toPad.hold & OP_PAD_DIRECTIONS) == 0) {
        toPad.hold = toPad.stickHold;
        toPad.trigger = toPad.stickTrigger;
        toPad.repeat = toPad.stickRepeat;
    } else {
        toPad.stickHold = toPad.hold;
        toPad.stickTrigger = toPad.trigger;
        toPad.stickRepeat = toPad.repeat;
    }
    toPad.scanRequest = 0;
}

void TOGetControlPadStatus(int id)
{
    TOMsgWindow *window = g_TOMsgWindows[id];

    if (window->state == MESSAGE_STATE_WAIT) {
        window->handlePad(id);
    }
}

int TOGetMessageStatus(int id)
{
    return g_TOMsgWindows[id]->status;
}

void TOSetMessageStatus(s32 id, s16 status)
{
    g_TOMsgWindows[id]->status = status;
}

int TOGetTableKind(int id)
{
    return g_TOMsgSelects[id]->state;
}

void func_00205DD8(void) {
}

int TOGetMessageSizePackedStub(const char *text)
{
    return (100 << 16) | 100;
}

int TOGetTextWidthInterMode(u8 *text)
{
    int total = 0;
    int glyphWidth;

    while (*text) {
        text = TOGetFontWidthInterMode(text, FONT_MODE_SHADOW, &glyphWidth);
        total += glyphWidth;
    }
    return total;
}

int TOGetMessageSizePackedFont(int id, u8 *text)
{
    s16 size[2];

    _TOGetMessageWH(id, text, &size[0], &size[1], FONT_MODE_SHADOW, MESSAGE_SCAN_TEXT);
    return (size[1] << 16) | size[0];
}

int TOGetTextWidth(u8 *text, int mode)
{
    int total = 0;
    int glyphWidth;

    while (*text) {
        text = TOGetFontWidthForLang(text, FONT_MODE_SHADOW, &glyphWidth, mode);
        total += glyphWidth;
    }
    return total;
}

int TOGetMessageSizePacked(u8 *text)
{
    s16 size[2];

    _TOGetMessageWH(0, text, &size[0], &size[1], FONT_MODE_SHADOW, MESSAGE_SCAN_TEXT);
    return (size[1] << 16) | size[0];
}

int TOGetMessageSizePackedFont2(int id, u8 *text)
{
    s16 size[2];

    _TOGetMessageWH(id, text, &size[0], &size[1], FONT_MODE_SHADOW, MESSAGE_SCAN_TEXT);
    return (size[1] << 16) | size[0];
}

int TOGetEasyMesWHFontL(u8 *text, int *w, int *h)
{
    s16 size[2];

    _TOGetMessageWH(0, text, &size[0], &size[1], FONT_MODE_SHADOW, MESSAGE_SCAN_TEXT);
    *w = size[0];
    *h = size[1];
    return 0;
}

/* Space between two lines; the fonts with an edge take more */
static inline int msgLineGap(int fontMode)
{
    if (fontMode == FONT_MODE_EDGE || fontMode == FONT_MODE_ITALIC) {
        return FONT_EDGE_GAP;
    }
    return FONT_SHADOW_GAP;
}

/* Start of a line of this width in the middle of the window */
static inline int msgCenterX(TOMsgWindow *window, int width)
{
    return (window->box.x1 - window->box.x0 - width) / 2;
}

static inline void msgFindWidestChoice(int id)
{
    int i;

    g_TOMsgSelects[id]->maxWidth = 0;
    for (i = 0; i < g_TOMsgSelects[id]->limit; i++) {
        if (g_TOMsgSelects[id]->entries[i].width > g_TOMsgSelects[id]->maxWidth) {
            g_TOMsgSelects[id]->maxWidth = g_TOMsgSelects[id]->entries[i].width;
        }
    }
}

u8 *_TOGetMessageWH(int id, u8 *text, s16 *outW, s16 *outH, int fontMode, int scanMode)
{
    u8 buf[0x10];
    u8 numBuf[0x20];
    s16 subW;
    s16 subH;
    int charW;
    int maxW = 0;
    int maxH = 0;
    int curW = 0;
    int lineGap;
    int flags = scanMode & MESSAGE_SCAN_FLAGS;
    int running = 1;
    int curH;
    int padFlag;

    scanMode &= MESSAGE_SCAN_STOP;
    lineGap = msgLineGap(fontMode);
    curH = lineGap + TO_FONT_CELL_H;
    padFlag = (fontMode == FONT_MODE_ITALIC);
    do {
        switch (TOGetGroup(*text)) {
        case MESSAGE_GROUP_CHARACTER:
            if (id >= 0 && g_TOMsgWindows[id]->albhed == MESSAGE_ALBHED) {
                TOConvAlbhedWord(text, buf);
                TOGetFontWidthInterMode(buf, fontMode, &charW);
            } else {
                TOGetFontWidthInterMode(text, fontMode, &charW);
            }
            curW += charW;
            break;
        case MESSAGE_GROUP_BREAK:
            if (padFlag == 1 && curW > 0) {
                curW += FONT_ITALIC_LEAN;
            }
            if (curW > maxW) {
                maxW = curW;
            }
            curW = 0;
            switch (*text) {
            case MESSAGE_END:
                if (curH > maxH) {
                    maxH = curH;
                }
                running = 0;
                break;
            case MESSAGE_PAGE:
            case MESSAGE_PAGE_2:
                if (curH > maxH) {
                    maxH = curH;
                }
                curH = lineGap + TO_FONT_CELL_H;
                if (scanMode != MESSAGE_SCAN_TEXT) {
                    running = 0;
                }
                break;
            case MESSAGE_NEWLINE:
                curH += TO_FONT_CELL_H + lineGap;
                if (scanMode == MESSAGE_SCAN_LINE) {
                    if (curH > maxH) {
                        maxH = curH;
                        running = 0;
                    }
                }
                break;
            }
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*text == MESSAGE_POSITION) {
                if (id >= 0 && text[1] == MESSAGE_POSITION_CENTER_FIRST && g_TOMsgWindows[id]->prefixWords == 0) {
                    g_TOMsgWindows[id]->centered = 1;
                }
                if (text[1] >= MESSAGE_POSITION_X && text[1] < MESSAGE_POSITION_X_END) {
                    curW = (text[1] - MESSAGE_POSITION_X) * 4;
                }
                if (text[1] > MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
                    curW += text[1] - MESSAGE_POSITION_FURTHER;
                }
            } else {
                if (*text == MESSAGE_FONT) {
                    if (text[1] == MESSAGE_FONT_ITALIC && padFlag == 0) {
                        padFlag = 1;
                    }
                    if (text[1] == MESSAGE_FONT_ITALIC_END && padFlag == 1 && curW > 0) {
                        curW += FONT_ITALIC_LEAN;
                        padFlag = 0;
                    }
                }
                if (*text == MESSAGE_BUTTON) {
                    curW += TOGetButtonIconWidth(text[1]);
                }
                if (*text == MESSAGE_INPUT && id >= 0) {
                    if (text[1] >= MESSAGE_INPUT_DIGITS && text[1] < MESSAGE_INPUT_DIGITS_END) {
                        TOIntToMes(g_TOMsgSelects[id]->value, numBuf, text[1] - MESSAGE_INPUT_DIGITS + 1, 1);
                        _TOGetMessageWH(id, numBuf, &subW, &subH, fontMode, MESSAGE_SCAN_TEXT);
                        g_TOMsgWindows[id]->hasInput = 1;
                        curW += subW;
                    }
                    if (!(flags & MESSAGE_SCAN_NO_ENTRY) && text[1] != MESSAGE_INPUT_ENTRY_END) {
                        g_TOMsgWindows[id]->hasInput = 1;
                    }
                }
            }
            break;
        case MESSAGE_GROUP_MACRO:
            curW += TOGetChangeMacroWidth(id, text, fontMode);
            break;
        }
        text = TOSkipCode(text);
    } while (running != 0);
    *outW = maxW;
    *outH = maxH - lineGap;
    return text;
}

void _TOScanSelecterWH(int id, u8 *text, int fontMode, int scanFlags)
{
    u8 numBuf[0x20];
    u8 buf[0x10];
    s16 subW;
    s16 subH;
    int charW;
    int mode = scanFlags & MESSAGE_SCAN_STOP;
    int maxH = 0;
    int lineGap;
    MessageInputEntry *entry = 0;
    int curW = 0;
    int running = 1;
    int curH;

    lineGap = msgLineGap(fontMode);
    g_TOMsgSelects[id]->first = 0;
    g_TOMsgSelects[id]->limit = 0;
    curH = lineGap + TO_FONT_CELL_H;
    do {
        switch (TOGetGroup(*text)) {
        case MESSAGE_GROUP_CHARACTER:
            if (g_TOMsgWindows[id]->albhed == MESSAGE_ALBHED) {
                TOConvAlbhedWord(text, buf);
                TOGetFontWidthInterMode(buf, fontMode, &charW);
            } else {
                TOGetFontWidthInterMode(text, fontMode, &charW);
            }
            curW += charW;
            break;
        case MESSAGE_GROUP_BREAK:
            if (entry != 0) {
                entry->width = curW - entry->x;
                entry = 0;
            }
            curW = 0;
            if (g_TOMsgWindows[id]->centered == 1) {
                _TOGetMessageWH(id, text + 1, &subW, &subH, fontMode, MESSAGE_SCAN_LINE);
                curW = msgCenterX(g_TOMsgWindows[id], subW);
            }
            switch (*text) {
            case MESSAGE_END:
                running = 0;
                break;
            case MESSAGE_PAGE:
            case MESSAGE_PAGE_2:
                curH = lineGap + TO_FONT_CELL_H;
                if (mode != MESSAGE_SCAN_TEXT) {
                    running = 0;
                }
                break;
            case MESSAGE_NEWLINE:
                curH += TO_FONT_CELL_H + lineGap;
                if (mode == MESSAGE_SCAN_LINE) {
                    if (curH > maxH) {
                        maxH = curH;
                        running = 0;
                    }
                }
                break;
            }
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*text == MESSAGE_POSITION) {
                _TOGetMessageWH(id, text + 2, &subW, &subH, fontMode, MESSAGE_SCAN_LINE);
                if (text[1] == MESSAGE_POSITION_CENTER_FIRST) {
                    curW = msgCenterX(g_TOMsgWindows[id], subW);
                } else {
                    if (text[1] == MESSAGE_POSITION_CENTER) {
                        curW = msgCenterX(g_TOMsgWindows[id], subW);
                    }
                    if (text[1] >= MESSAGE_POSITION_X && text[1] < MESSAGE_POSITION_X_END) {
                        curW = (text[1] - MESSAGE_POSITION_X) * 4;
                    }
                    if (text[1] > MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
                        curW += text[1] - MESSAGE_POSITION_FURTHER;
                    }
                }
            } else {
                if (*text == MESSAGE_BUTTON) {
                    curW += TOGetButtonIconWidth(text[1]);
                }
                if (*text == MESSAGE_INPUT) {
                    if (text[1] >= MESSAGE_INPUT_DIGITS && text[1] < MESSAGE_INPUT_DIGITS_END) {
                        TOIntToMes(g_TOMsgSelects[id]->value, numBuf, text[1] - MESSAGE_INPUT_DIGITS + 1, 1);
                        _TOGetMessageWH(id, numBuf, &subW, &subH, fontMode, MESSAGE_SCAN_TEXT);
                        TOSetMessageChoice(id, text[1] - MESSAGE_INPUT_DIGITS + 1, curW, curH, subW);
                        curW += subW;
                    } else {
                        if (entry != 0) {
                            entry->width = curW - entry->x;
                            entry = 0;
                        }
                        if (text[1] != MESSAGE_INPUT_ENTRY_END) {
                            g_TOMsgSelects[id]->limit++;
                            entry = &g_TOMsgSelects[id]->entries[text[1] - MESSAGE_INPUT_ENTRY];
                            entry->flag = 1;
                            entry->width = 0;
                            entry->x = curW;
                            entry->y = curH;
                        }
                    }
                }
            }
            break;
        case MESSAGE_GROUP_MACRO:
            curW += TOGetChangeMacroWidth(id, text, fontMode);
            break;
        }
        text = TOSkipCode(text);
    } while (running != 0);
    msgFindWidestChoice(id);
}

void TOSetMacroCommandBaseType(int id, int index, int type)
{
    g_TOMacroCmds[id][index]->baseType = type;
}

void TOSetMacroCommandNumber(int id, int index, MenuMacroValue value)
{
    g_TOMacroCmds[id][index]->value = value;
}

void TOBtlSetMacroCommandType(int id, int index, int type)
{
    g_TOMacroCmds[id][index]->baseType = type;
    g_TOMacroCmds[id][index]->type = type;
}

void TOBtlSetMacroCommandValue(int id, int index, MenuMacroValue value)
{
    g_TOMacroCmds[id][index]->value = value;
}

void TOMenuSetMacroCommandType(int id, int index, int type)
{
    g_TOMacroCmds[id][index]->type = type;
}

void TOMenuSetMacroCommandValue(int id, int index, MenuMacroValue value)
{
    g_TOMacroCmds[id][index]->value = value;
}

sptr TOGetMacroCommandValue(int id, int index)
{
    return g_TOMacroCmds[id][index]->value;
}

int MacroDic_Load(void)
{
    int i;

    g_TOMacroDicFile = TODVDFileReadAuto(MENU_FILES_MAIN, MENU_FILE_MACRO_DIC);
    g_TOMacroDic[0] = g_TOMacroDicFile;
    for (i = 0; i < MACRO_DIC_SECTIONS; i++) {
        if (g_TOMacroDicFile->sections[i] > 0) {
            g_TOMacroDic[0]->sections[i] = DISC_ADDR(g_TOMacroDicFile) + g_TOMacroDicFile->sections[i];
        } else {
            g_TOMacroDic[0]->sections[i] = 0;
        }
    }
    if (TOGetFFXLangSwapFlag() == 1) {
        g_TOMacroDicFile = TODVDFileReadAuto(MENU_FILES_ENGLISH, MENU_FILE_MACRO_DIC);
        g_TOMacroDic[1] = g_TOMacroDicFile;
        for (i = 0; i < MACRO_DIC_SECTIONS; i++) {

            if (g_TOMacroDicFile->sections[i] > 0) {
                *(g_TOMacroDic[1]->sections + i) = DISC_ADDR(g_TOMacroDicFile) + g_TOMacroDicFile->sections[i];
            } else {
                *(g_TOMacroDic[1]->sections + i) = 0;
            }
        }
    }
    NO_RESULT;
}

u8 *TOGetChangeMacroAddress(int id, u8 *code)
{
    u8 macroCode[16];
    u8 *textBase;
    u8 *ret HOST_ONLY(= 0); /* not set in the original for MESSAGE_MACRO_14, _15 and _18 and for an argument of an unknown type */
    u8 *table;
    u16 offset;
    u8 index = code[1] - MESSAGE_MACRO_ARG;

    switch (code[0]) {
    case MESSAGE_MACRO_COMMAND:
        if (code[1] < MESSAGE_MACRO_TEXT) {
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_NONE) {
                return g_TOMacroFallbackText;
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_TEXT) {
                ret = (u8 *)g_TOMacroCmds[id][index]->value;
                EE_ARGUMENT(ret); /* script dictionary word or a direct menu pointer */
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_NUMBER) {
                ret = (u8 *)TOFuncMacroCmdValue(g_TOMacroCmds[id][index]);
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_NUMBER_COMMAS) {
                ret = (u8 *)TOFuncMacroCmdValue(g_TOMacroCmds[id][index]);
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_ITEM) {
                ret = TOStdGetItemName(g_TOMacroCmds[id][index]->value);
                break;
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_EQUIPMENT) {
                ret = TOStdGetWeaponName(g_TOMacroCmds[id][index]->value);
                break;
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_COMMAND) {
                ret = TOGetComName(g_TOMacroCmds[id][index]->value);
                break;
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_ABILITY) {
                ret = TOGetAbilityName(g_TOMacroCmds[id][index]->value);
                break;
            }
            if (g_TOMacroCmds[id][index]->type == MACRO_ARG_TREASURE) {
                BattleRewards *rewards;
                s16 total;

                MsFieldItemGetMes(g_TOMacroCmds[id][index]->value);
                rewards = &btlgetdata_mes;
                total = 0;
                if (rewards->gil > 0) {
                    total++;
                }
                total += rewards->itemCount;
                total += rewards->hasKeyItem;
                total += rewards->equipmentCount;
                if (total != 1) {
                    return g_TOMacroFallbackText;
                }
                if (rewards->gil > 0) {
                    /* Bug of the original: with width 0 TOIntToMes writes an empty text, not the amount */
                    TOIntToMes(rewards->gil, g_TOMacroTextBuf, 0, 0);
                    ret = g_TOMacroTextBuf;
                    break;
                }
                if (rewards->itemCount > 0) {
                    ret = TOStdGetItemName(rewards->itemIds[0]);
                    break;
                }
                if (rewards->hasKeyItem > 0) {
                    ret = MsImportantName(rewards->keyItemId);
                    break;
                }
                if (rewards->equipmentCount > 0) {
                    ret = TOStdGetWeaponName(rewards->equipmentIds[0]);
                    break;
                }
            }
            if (g_TOMacroCmds[id][index]->type >= MESSAGE_MACRO_CHARACTER && g_TOMacroCmds[id][index]->type <= MESSAGE_MACRO_KEY_ITEM) {
                g_TOMacroCmds[id][index]->type += g_TOMacroCmds[id][index]->value / MESSAGE_SHEET_CHARACTERS;
                g_TOMacroCmds[id][index]->value %= MESSAGE_SHEET_CHARACTERS;
                macroCode[0] = g_TOMacroCmds[id][index]->type;
                macroCode[1] = g_TOMacroCmds[id][index]->value + MESSAGE_CHARACTER_FIRST;
                macroCode[2] = MESSAGE_END;
                ret = TOGetChangeMacroAddress(id, macroCode);
            }
            if (g_TOMacroCmds[id][index]->type >= MACRO_ARG_DIGITS && g_TOMacroCmds[id][index]->type <= MACRO_ARG_DIGITS_LAST) {
                TOIntToMes(g_TOMacroCmds[id][index]->value, g_TOMacroTextBuf, g_TOMacroCmds[id][index]->type - MACRO_ARG_DIGITS + 1, 0);
                ret = g_TOMacroTextBuf;
            }
        } else {
            table = g_TOChangeMacroTablePtr;
            offset = ((u16 (*)[2])table)[code[1] - MESSAGE_MACRO_TEXT][g_TOMsgWindows[id]->macroColumn];
            ret = table + offset;
        }
        break;
    case MESSAGE_MACRO_CHARACTER:
        ret = TOGetSaveChrName(index);
        break;
    case MESSAGE_MACRO_14:
    case MESSAGE_MACRO_15:
    case MESSAGE_MACRO_18:
        break;
    case MESSAGE_MACRO_ITEM:
    case MESSAGE_MACRO_ITEM_2: {
        BattleItemData *item = MsGetRomItem(index, &textBase);
        ret = textBase + item->action.name.parts[0].offset;
        break;
    }
    case MESSAGE_MACRO_DIC_6:
    case MESSAGE_MACRO_DIC_7:
    case MESSAGE_MACRO_DIC_8:
    case MESSAGE_MACRO_DIC_9:
    case MESSAGE_MACRO_DIC_10:
    case MESSAGE_MACRO_DIC_11:
    case MESSAGE_MACRO_DIC_12:
    case MESSAGE_MACRO_DIC_13:
    case MESSAGE_MACRO_DIC_14:
    case MESSAGE_MACRO_DIC_15:
        table = DISC_PTR(u8, (g_TOMacroDic[MsGetSaveConfigEnglish()]->sections - MESSAGE_MACRO_CHARACTER)[code[0]]);
        offset = ((u16 (*)[2])table)[index][g_TOMsgWindows[id]->macroColumn];
        ret = table + offset;
        break;
    case MESSAGE_MACRO_KEY_ITEM:
        ret = MsImportantName(index);
        break;
    case MESSAGE_INPUT:
        if (code[1] >= MESSAGE_INPUT_DIGITS && code[1] < MESSAGE_INPUT_DIGITS + MESSAGE_INPUT_DIGITS_MAX) {
            g_TOMsgSelects[id]->value = TOIntToMes(g_TOMsgSelects[id]->value, g_TOMacroTextBuf, code[1] - MESSAGE_INPUT_DIGITS + 1, 1);
            ret = g_TOMacroTextBuf;
        } else {
            ret = 0;
        }
        break;
    default:
        ret = 0;
        break;
    }
    return ret;
}

u16 *MacroDic_Section(int section, int lang)
{
    return DISC_PTR(u16, (g_TOMacroDic[lang]->sections - MESSAGE_MACRO_CHARACTER)[section]);
}

u16 *MacroDic_SaveDicSection(int lang)
{
    return DISC_PTR(u16, g_TOMacroDic[lang]->sections[MESSAGE_MACRO_DIC_11 - MESSAGE_MACRO_CHARACTER]);
}

int TOGetChangeMacroWordCount(int id, u8 *code)
{
    int count = 0;
    u8 *text = TOGetChangeMacroAddress(id, code);

    if (text == 0) {
        return 0;
    }
    while (*text != 0) {
        if (TOGetGroup(*text) == MESSAGE_GROUP_MACRO) {
            count += TOGetChangeMacroWordCount(id, text);
        }
        if (*text >= MESSAGE_SHEET_MENU) {
            count++;
        }
        text = TOSkipCode(text);
    }
    return count;
}

int TOGetChangeMacroWidth(int id, u8 *code, int flags)
{
    int glyphWidth = 0;
    int width = 0;
    u8 *text = TOGetChangeMacroAddress(id, code);

    if (text == 0) {
        return 0;
    }
    while (*text != 0) {
        if (TOGetGroup(*text) == MESSAGE_GROUP_MACRO) {
            width += TOGetChangeMacroWidth(id, text, flags);
            text = TOSkipCode(text);
        } else if (*text == MESSAGE_POSITION && (text[1] > MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END)) {
            width += text[1] - MESSAGE_POSITION_FURTHER;
            text = TOSkipCode(text);
        } else {
            text = TOGetFontWidthInterMode(text, flags, &glyphWidth);
            width += glyphWidth;
        }
    }
    return width;
}

int TODrawChangeMacroLimit(int id, u8 *text, TextItem *item, int count, int limit)
{
    memset(&g_TOGlyphInfo, 0, sizeof(TOGlyphInfo));
    text = TOGetChangeMacroAddress(id, text);
    if (text == 0) {
        return 0;
    }
    while (*text != 0 && count < limit) {
        if (*text == MESSAGE_POSITION) {
            if (text[1] >= MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
                item->box.x0 += text[1] - MESSAGE_POSITION_FURTHER;
            }
            text = TOSkipCode(text);
        } else if (TOGetGroup(*text) == MESSAGE_GROUP_MACRO) {
            count = TODrawChangeMacroLimit(id, text, item, count, limit);
            text = TOSkipCode(text);
        } else {
            TOGetFontInfo(text, &g_TOGlyphInfo);
            count++;
            TOMakePktFont1612(item, &g_TOGlyphInfo);
            text = TOSkipCode(text);
        }
    }
    return count;
}

void TODrawChangeMacro2(TOMsgWindow *window, u8 *text, TextItem *item)
{
    memset(&g_TOGlyphInfo, 0, sizeof(TOGlyphInfo));
    text = TOGetChangeMacroAddress(window->id, text);
    if (text == 0) {
        return;
    }
    while (*text != 0 && window->wordIndex < window->shownWords) {
        if (*text == MESSAGE_POSITION) {
            if (text[1] >= MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
                item->box.x0 += text[1] - MESSAGE_POSITION_FURTHER;
            }
            text = TOSkipCode(text);
        } else if (TOGetGroup(*text) == MESSAGE_GROUP_MACRO) {
            TODrawChangeMacro2(window, text, item);
            text = TOSkipCode(text);
        } else {
            TOGetFontInfo(text, &g_TOGlyphInfo);
            TOMakePktFont1612(item, &g_TOGlyphInfo);
            text = TOSkipCode(text);
            window->wordIndex++;
            if (window->wait == 0 && window->speed == 0 && window->shownWords < window->pageWords) {
                window->shownWords++;
            }
        }
    }
}

void TODrawMovieChangeMacro2(TOMsgWindow *window, u8 *text, TextItem *item)
{
    memset(&g_TOGlyphInfo, 0, sizeof(TOGlyphInfo));
    text = TOGetChangeMacroAddress(window->id, text);
    if (text == 0) {
        return;
    }
    while (*text != 0 && window->wordIndex < window->shownWords) {
        if (*text == MESSAGE_POSITION) {
            if (text[1] >= MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
                item->box.x0 += text[1] - MESSAGE_POSITION_FURTHER;
            }
            text = TOSkipCode(text);
        } else if (TOGetGroup(*text) == MESSAGE_GROUP_MACRO) {
            /* Not TODrawMovieChangeMacro2, so a macro inside a macro would get the font of normal messages. No text of the disc
             * does this (English texts). */
            TODrawChangeMacro2(window, text, item);
            text = TOSkipCode(text);
        } else {
            TOGetFontInfo(text, &g_TOGlyphInfo);
            TOMakePktMovieFont1612(item, &g_TOGlyphInfo);
            text = TOSkipCode(text);
            window->wordIndex++;
            if (window->wait == 0 && window->speed == 0 && window->shownWords < window->pageWords) {
                window->shownWords++;
            }
        }
    }
}

char *TOFuncMacroCmdValue(MenuMacroArg *arg)
{
    char buf[0x20];
    char *in;
    char *out;
    int left;
    int i;

    sprintf(buf, g_TOMacroCmdValueFmt, arg->value);
    left = strlen(buf);
    in = buf;
    out = g_TONumberFmtBuf;
    for (i = 0; left > 0; i++, left--) {
        if (left % 3 == 0 && i > 0 && arg->type == MACRO_ARG_NUMBER_COMMAS) {
            *out++ = MESSAGE_CHARACTER_COMMA;
        }
        *out++ = *in++;
    }
    *out = 0;
    return g_TONumberFmtBuf;
}

int TOGetMessageInputCursor(int id)
{
    if (g_TOMsgWindows[id]->hasInput == 1) {
        MessageInput *input = g_TOMsgSelects[id];

        if (input->state > MESSAGE_CHOICE_NONE) {
            return input->cursor;
        }
    }
    return -1;
}
