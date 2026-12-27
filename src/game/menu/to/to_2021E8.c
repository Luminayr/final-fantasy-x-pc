/* tu_227 0x2021e8-0x207648: medium; ~TOGetFFXToAlbhedTblAdrs (config/tu_map.tsv) */
/* Text state handlers of the message windows: start, reveal character by character, wait for the page, close, clear,
 * draw and turn the page. There is a normal set, a no-wait set, and a set for texts whose first line is the speaker
 * name, drawn only if the save option for names is on; one more draw function serves the movie mode. The file also
 * classifies and skips control codes, and swaps letters of Al Bhed texts while their primer is not learned. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_popup.h"
#include "ffx/globals.h"
#include "ffx/message_text.h"
#include "ffx/language.h"

void *TOGetFFXToAlbhedTblAdrs(void)
{
    return g_TOFFXToAlbhedTable;
}

s32 TOConvAlbhedWord(u8 *src, u8 *dst)
{
    s32 ret;

    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
        if (*src >= MESSAGE_CHARACTER_KANA_END) {
            dst[0] = *src;
            dst[1] = 0;
            return ALBHED_NO_LETTER;
        } else if (*src >= MESSAGE_CHARACTER_KANA && *src < MESSAGE_CHARACTER_KANA_END) {
            if ((g_SaveData.menu.alBhedFlags >> g_TOFFXToAlbhedTable[*src - MESSAGE_CHARACTER_KANA].primer) & 1) {
                *dst++ = *src;
                ret = ALBHED_KNOWN;
            } else {
                *dst++ = g_TOFFXToAlbhedTable[*src - MESSAGE_CHARACTER_KANA].letter;
                ret = ALBHED_CHANGED;
            }
            *dst = 0;
        } else {
            if (*src < MESSAGE_CHARACTER_FIRST) {
                *dst++ = *src;
                src++;
            }
            *dst = *src;
            dst[1] = 0;
            ret = (g_SaveData.menu.alBhedFlags == ALBHED_PRIMERS_ALL) ? ALBHED_KNOWN : ALBHED_NO_LETTER;
        }
    } else {
        if ((*src >= MESSAGE_CHARACTER_A && *src <= MESSAGE_CHARACTER_Z) ||
            (*src >= MESSAGE_CHARACTER_SMALL_A && *src <= MESSAGE_CHARACTER_SMALL_Z)) {
            if ((g_SaveData.menu.alBhedFlags >> g_TOFFXToAlbhedTable[*src - MESSAGE_CHARACTER_A].primer) & 1) {
                *dst++ = *src;
                ret = ALBHED_KNOWN;
            } else {
                *dst++ = g_TOFFXToAlbhedTable[*src - MESSAGE_CHARACTER_A].letter;
                ret = ALBHED_CHANGED;
            }
            *dst = 0;
        } else {
            *dst = *src;
            dst[1] = 0;
            ret = (g_SaveData.menu.alBhedFlags == ALBHED_PRIMERS_ALL) ? ALBHED_KNOWN : ALBHED_NO_LETTER;
        }
    }
    return ret;
}

void TOSetAlbhedFlg(int primer)
{
    if (primer == -1) {
        g_SaveData.menu.alBhedFlags = 0;
    } else if (primer >= 0 && primer < ALBHED_PRIMER_COUNT) {
        g_SaveData.menu.alBhedFlags |= 1 << primer;
    } else if (primer == 0xFF) {
        g_SaveData.menu.alBhedFlags = ALBHED_PRIMERS_ALL;
    }
}

s32 TOGetAlbhedFlg(void)
{
    return g_SaveData.menu.alBhedFlags;
}

void *TOMesTextGetBuildDateString(void)
{
    return &g_TOMesTextBuildDateString;
}

int TOGetGroup(u8 code)
{
    switch (code) {
    case MESSAGE_END:
    case MESSAGE_PAGE:
    case MESSAGE_PAGE_2:
    case MESSAGE_NEWLINE:
        return MESSAGE_GROUP_BREAK;
    case MESSAGE_POSITION:
    case 8:
    case MESSAGE_WAIT:
    case MESSAGE_COLOR:
    case MESSAGE_BUTTON:
    case 0xD:
    case MESSAGE_FONT:
    case MESSAGE_INPUT:
        return MESSAGE_GROUP_CONTROL;
    case MESSAGE_MACRO_COMMAND:
    case MESSAGE_MACRO_CHARACTER:
    case MESSAGE_MACRO_14:
    case MESSAGE_MACRO_15:
    case MESSAGE_MACRO_ITEM:
    case MESSAGE_MACRO_ITEM_2:
    case MESSAGE_MACRO_18:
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
    case MESSAGE_MACRO_KEY_ITEM:
        return MESSAGE_GROUP_MACRO;
    default:
        return MESSAGE_GROUP_CHARACTER;
    }
}

u8 *TOSkipCode(u8 *text)
{
    switch (*text) {
    case MESSAGE_END:
        break;
    case MESSAGE_POSITION:
    case 8:
    case MESSAGE_WAIT:
    case MESSAGE_COLOR:
    case MESSAGE_BUTTON:
    case 0xD:
    case MESSAGE_FONT:
    case MESSAGE_INPUT:
    case MESSAGE_MACRO_COMMAND:
    case MESSAGE_MACRO_CHARACTER:
    case MESSAGE_MACRO_14:
    case MESSAGE_MACRO_15:
    case MESSAGE_MACRO_ITEM:
    case MESSAGE_MACRO_ITEM_2:
    case MESSAGE_MACRO_18:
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
    case MESSAGE_MACRO_KEY_ITEM:
    /* the first of the two bytes of a character */
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x2F:
        text += 2;
        break;
    default:
        text += 1;
        break;
    }
    return text;
}

void TOScanDrawInfo(u8 *text, TOMsgWindow *win, TextItem *out)
{
    s16 size[2];

    switch (text[0]) {
    case MESSAGE_POSITION:
        if (text[1] >= MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
            out->box.x0 += text[1] - MESSAGE_POSITION_FURTHER;
        } else {
            _TOGetMessageWH(win->id, text + 2, &size[0], &size[1], win->fontMode, MESSAGE_SCAN_NO_ENTRY | MESSAGE_SCAN_LINE);
            if (text[1] == MESSAGE_POSITION_CENTER) {
                out->box.x0 = win->box.x0 + (win->box.x1 - win->box.x0 - size[0]) / 2;
            }
            if (text[1] == MESSAGE_POSITION_RIGHT) {
                out->box.x0 = win->box.x1 - size[0];
            }
            if (text[1] >= MESSAGE_POSITION_X && text[1] < MESSAGE_POSITION_X_END) {
                out->box.x0 = win->box.x0 + (text[1] - MESSAGE_POSITION_X) * 4;
            }
        }
        break;
    case 8:
    case MESSAGE_WAIT:
    case MESSAGE_COLOR:
        break;
    case MESSAGE_BUTTON:
        out->box.x0 += TOGetButtonIconWidth(text[1]);
        break;
    case 0xC:
    case 0xD:
    case MESSAGE_FONT:
    case 0xF:
    case MESSAGE_INPUT:
        break;
    }
}

void TOSetDrawInfo(u8 *text, TOMsgWindow *win, TextItem *out)
{
    s16 size[2];

    switch (text[0]) {
    case MESSAGE_POSITION:
        if (text[1] >= MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) {
            out->box.x0 += text[1] - MESSAGE_POSITION_FURTHER;
        } else {
            _TOGetMessageWH(win->id, text + 2, &size[0], &size[1], win->fontMode, MESSAGE_SCAN_NO_ENTRY | MESSAGE_SCAN_LINE);
            if (text[1] == MESSAGE_POSITION_CENTER_FIRST && win->prefixWords == 0) {
                TOAlignMessageCenter(win, win->cursor + 2, out);
            }
            if (text[1] == MESSAGE_POSITION_CENTER) {
                TOAlignMessageCenter(win, win->cursor + 2, out);
            }
            if (text[1] == MESSAGE_POSITION_RIGHT) {
                out->box.x0 = win->box.x1 - size[0];
            }
            if (text[1] >= MESSAGE_POSITION_X && text[1] < MESSAGE_POSITION_X_END) {
                out->box.x0 = win->box.x0 + (text[1] - MESSAGE_POSITION_X) * 4;
            }
        }
        break;
    case MESSAGE_WAIT:
        if (text[1] == MESSAGE_WAIT_NO_LIMIT) {
            win->speed = 0;
        }
        if (text[1] < MESSAGE_WAIT_FRAMES) {
            if (text[1] != MESSAGE_WAIT_NO_LIMIT) {
                win->speed = text[1] - MESSAGE_WAIT_SPEED;
            }
        }
        if (text[1] >= MESSAGE_WAIT_FRAMES) {
            win->wait = text[1] - MESSAGE_WAIT_FRAMES;
        }
        break;
    case MESSAGE_COLOR:
        messageSetColor(out, text);
        break;
    case MESSAGE_BUTTON:
        TOMkpButtonIcon(text[1], out->box.x0, out->box.y0);
        win->wordIndex++;
        if (win->speed == 0 && win->shownWords < win->pageWords) {
            win->shownWords++;
        }
        out->box.x0 += TOGetButtonIconWidth(text[1]);
        break;
    case MESSAGE_FONT:
        if (text[1] >= MESSAGE_FONT_MODE && text[1] < MESSAGE_FONT_MODE_END) {
            out->fontMode = text[1] - MESSAGE_FONT_MODE;
        }
        if (out->fontMode == FONT_MODE_ITALIC && text[1] == MESSAGE_FONT_ITALIC_END) {
            out->box.x0 += FONT_ITALIC_LEAN;
        }
        if (text[1] == MESSAGE_FONT_ITALIC) {
            out->fontMode = FONT_MODE_ITALIC;
        }
        if (text[1] == MESSAGE_FONT_ITALIC_END) {
            out->fontMode = FONT_MODE_EDGE;
        }
        break;
    case 8:
    case 0xC:
    case 0xD:
    case 0xF:
    case MESSAGE_INPUT:
        break;
    }
}

void TOInitMessageCallBack(TOMsgWindow *win)
{
    win->fn[MESSAGE_FN_INIT] = g_TOMessageCallbackTable[win->type].fn[MESSAGE_FN_INIT];
    win->fn[MESSAGE_FN_REVEAL] = g_TOMessageCallbackTable[win->type].fn[MESSAGE_FN_REVEAL];
    win->fn[MESSAGE_FN_WAIT] = g_TOMessageCallbackTable[win->type].fn[MESSAGE_FN_WAIT];
    win->fn[MESSAGE_FN_CLOSE] = g_TOMessageCallbackTable[win->type].fn[MESSAGE_FN_CLOSE];
    win->fn[MESSAGE_FN_CLEAR] = g_TOMessageCallbackTable[win->type].fn[MESSAGE_FN_CLEAR];
    if (TOGetMessageWindowMode() == MESSAGE_WINDOW_MODE_MOVIE) {
        win->draw = _TODrawMovieMessageWaitNamesp;
    } else {
        win->draw = g_TOMessageCallbackTable[win->type].draw;
    }
    win->initText = g_TOMessageCallbackTable[win->type].initText;
    win->initWindow = g_TOMessageCallbackTable[win->type].initWindow;
}

int _TONopMessage(TOMsgWindow *win)
{
    return 0;
}

int _TOShiftUpMessageRestart(TOMsgWindow *win)
{
    win->box.y0 -= 12;
    win->state = MESSAGE_STATE_REVEAL;
    win->fn[MESSAGE_FN_CURRENT] = win->fn[MESSAGE_FN_REVEAL];
    return 0;
}

static inline void resetTextColor(TOMsgWindow *win)
{
    win->color.c[0] = 0x80;
    win->color.c[1] = 0x80;
    win->color.c[2] = 0x80;
    win->color.c[3] = 0x80;
}

int _TOInitMessageWaitNormal(TOMsgWindow *win)
{
    win->shownWords = 0;
    win->wait = 0;
    switch (TOGetFFXLang()) {
    case TO_LANG_JP:
    case TO_LANG_US:
    case 0x10: /* TOGetFFXLang does not return it */
    case TO_LANG_ASIA_1:
    case TO_LANG_ASIA_2:
        win->speed = 30;
        break;
    case TO_LANG_UK:
    case TO_LANG_DE:
    case TO_LANG_FR:
    case TO_LANG_IT:
    case TO_LANG_ES:
        win->speed = 25;
        break;
    }
    win->pageWords = TOGetWordCount(win->id, win->pageStart);
    win->fn[MESSAGE_FN_LAST_INIT] = _TOInitMessageWaitNormal;
    resetTextColor(win);
    win->status = MESSAGE_STATUS_REVEAL;
    return 0;
}

static inline s32 clamp_0(s32 value, s32 max) {
    if (value > max) {
        return max;
    }
    if (value < 0) {
        return 0;
    }
    return value;
}

s32 TOTextScrollStepLang(TOMsgWindow *win) {
    win->shownWords = clamp_0(win->shownWords, win->pageWords);
    if (win->shownWords >= win->pageWords) {
        win->status = win->state = MESSAGE_STATE_WAIT; /* MESSAGE_STATUS_PAGE is the same number */
        if (*win->text == 0) {
            win->status = MESSAGE_STATUS_LAST_PAGE;
        }
        win->fn[MESSAGE_FN_CURRENT] = _TOWaitMessageWaitNormal;
        win->fn[MESSAGE_FN_LAST_REVEAL] = TOTextScrollStepLang;
    }
    TOTextScrollTick(win);
    win->shownWords = clamp_0(win->shownWords, win->pageWords);
    return 0;
}

s32 _TOWaitMessageWaitNormal(TOMsgWindow *win)
{
    win->fn[MESSAGE_FN_LAST_WAIT] = _TOWaitMessageWaitNormal;
#ifndef FFX_MSG_LEGACY
    if (win->autoPage == 1) {
        TOSetNewPageMessage(win->id);
    }
#endif
    return 0;
}

s32 _TOCloseMessageWaitNormal(TOMsgWindow *win)
{
    win->state = MESSAGE_STATE_CLOSE;
    win->fn[MESSAGE_FN_LAST_CLOSE] = _TOCloseMessageWaitNormal;
    return 0;
}

int _TOClearMessageWaitNormal(TOMsgWindow *win)
{
    win->open = 0;
    win->state = MESSAGE_STATE_NONE;
    win->status = MESSAGE_STATUS_NONE;
    return 0;
}

/* The next character counts. Without a speed the end of the shown text moves on with it, so one call of the draw
 * function shows the rest of the page, up to a wait. */
static inline void showNextWord(TOMsgWindow *win)
{
    win->wordIndex++;
    if (win->wait == 0 && win->speed == 0 && win->shownWords < win->pageWords) {
        win->shownWords++;
    }
}

int _TODrawMessageWaitNormal(TOMsgWindow *win)
{
    TOGlyphInfo glyph;
    TextItem item;
    u8 albhed_buf[0x10];

    win->cursor = win->pageStart;
    item = win->pageItem;
    item.box = win->box;
    item.col = win->color;
    item.fontMode = win->fontMode;
    win->wordIndex = 0;
    while (win->wordIndex < win->shownWords) {
        switch (TOGetGroup(*win->cursor)) {
        case MESSAGE_GROUP_CHARACTER:
            showNextWord(win);
            if (win->albhed == MESSAGE_ALBHED) {
                switch (TOConvAlbhedWord(win->cursor, albhed_buf)) {
                case ALBHED_NO_LETTER:
                    item.clut = ALBHED_CLUT;
                    break;
                case ALBHED_CHANGED:
                    item.clut = ALBHED_CLUT;
                    break;
                case ALBHED_KNOWN:
                    item.clut = ALBHED_CLUT_KNOWN;
                    break;
                }
                TOGetFontInfo(albhed_buf, &glyph);
            } else {
                TOGetFontInfo(win->cursor, &glyph);
            }
            TOMakePktFont1612(&item, &glyph);
            break;
        case MESSAGE_GROUP_BREAK:
            item.box.x0 = win->box.x0;
            if (win->fontMode == FONT_MODE_EDGE || win->fontMode == FONT_MODE_ITALIC) {
                item.box.y0 += MESSAGE_LINE_H_WIDE;
            } else {
                item.box.y0 += MESSAGE_LINE_H;
            }
            if (win->centered == 1) {
                TOAlignMessageCenter(win, win->cursor + 1, &item);
            }
            break;
        case MESSAGE_GROUP_CONTROL:
            if (win->cursor[0] == MESSAGE_INPUT && (win->cursor[1] >= MESSAGE_INPUT_DIGITS && win->cursor[1] < MESSAGE_INPUT_DIGITS + MESSAGE_INPUT_DIGITS_MAX)) {
                TODrawChangeMacro2(win, win->cursor, &item);
            } else if (win->cursor[0] == MESSAGE_WAIT) {
                if (win->cursor[1] >= MESSAGE_WAIT_FRAMES) {
                    if (win->shownWords != win->drawnWords) {
                        if (win->wordIndex + 1 == win->shownWords) {
                            TOSetDrawInfo(win->cursor, win, &item);
                        }
                    }
                    win->wordIndex++;
                } else if (win->wordIndex >= win->drawnWords) {
                    TOSetDrawInfo(win->cursor, win, &item);
                }
            } else {
                TOSetDrawInfo(win->cursor, win, &item);
            }
            break;
        case MESSAGE_GROUP_MACRO:
            if (win->albhed == MESSAGE_ALBHED) {
                item.clut = ALBHED_CLUT_KNOWN;
            }
            TODrawChangeMacro2(win, win->cursor, &item);
            break;
        }
        win->cursor = TOSkipCode(win->cursor);
    }
    win->drawnWords = win->shownWords;
    win->nextItem = item;
    return 0;
}

int TOFirstInitMessageNormal(TOMsgWindow *win)
{
#ifdef FFX_MSG_LEGACY
    _TOGetMessageWH(win->id, win->pageStart, &win->w, &win->h, win->fontMode, MESSAGE_SCAN_NO_ENTRY | MESSAGE_SCAN_TEXT);
#else
    _TOGetMessageWH(win->id, win->messageStart, &win->w, &win->h, win->fontMode, MESSAGE_SCAN_NO_ENTRY | MESSAGE_SCAN_TEXT);
#endif
    return 0;
}

static inline void nextPageStart(TOMsgWindow *win)
{
    if (win->text != 0) {
        win->pageStart = win->text + 1;
    }
    win->text = TOGetPageEndAddress(win->pageStart);
}

/* The same page of the two other texts of the window */
static inline void nextPrimaryAlternatePage(TOMsgWindow *win)
{
#ifndef FFX_MSG_EARLY
    if (win->primaryEnd != 0) {
        win->primaryPage = win->primaryEnd + 1;
    }
    win->primaryEnd = TOGetPageEndAddress(win->primaryPage);
    if (win->alternateEnd != 0) {
        win->alternatePage = win->alternateEnd + 1;
    }
    win->alternateEnd = TOGetPageEndAddress(win->alternatePage);
#else
    (void)win;
#endif
}

int _TOSetNewPageMessageNormal(TOMsgWindow *win)
{
    s16 x;
    s16 y;

    nextPageStart(win);
    nextPrimaryAlternatePage(win);
    win->shownWords = 0;
    win->drawnWords = 0;
    win->pageWords = TOGetWordCount(win->id, win->pageStart);
    if (win->speed == 0) {
        win->shownWords++;
    }
    _TOGetMessageWH(win->id, win->pageStart, &win->textW, &win->textH, win->fontMode, MESSAGE_SCAN_PAGE);
    if (TOGetMessageWindowMode() == MESSAGE_WINDOW_MODE_MOVIE) {
        x = win->x + (win->w - win->textW) / 2;
        y = 1;
    } else {
        x = win->x + (win->w - win->textW) / 2;
        y = win->y + (win->h - win->textH) / 2;
    }
    TOSetRectDirect(&win->box.x0, x, y, win->textW, win->textH);
    if (win->hasInput == 1) {
        _TOScanSelecterWH(win->id, win->pageStart, win->fontMode, MESSAGE_SCAN_PAGE);
    }
    win->state = MESSAGE_STATE_REVEAL;
    win->status = MESSAGE_STATUS_REVEAL;
    win->fn[MESSAGE_FN_CURRENT] = win->fn[MESSAGE_FN_LAST_REVEAL];
    win->pageItem = win->nextItem;
    return 0;
}

s32 _TOInitMessageNoWaitNormal(TOMsgWindow *win)
{
    win->shownWords = 0;
    if (TOGetFFXVideoMode()) {
        win->speed = 25;
    } else {
        win->speed = 30;
    }
    win->pageWords = TOGetWordCount(win->id, win->pageStart);
    win->fn[MESSAGE_FN_LAST_INIT] = _TOInitMessageNoWaitNormal;
    return 0;
}

int _TOOpenMessageNoWaitNormal(TOMsgWindow *win)
{
    win->state = MESSAGE_STATE_WAIT;
    win->shownWords = win->pageWords;
    win->fn[MESSAGE_FN_CURRENT] = _TONopMessage;
    win->fn[MESSAGE_FN_LAST_REVEAL] = TOTextScrollStepLang;
    return 0;
}

s32 _TOWaitMessageNoWaitNormal(TOMsgWindow *win)
{
    win->status = MESSAGE_STATUS_PAGE;
    if (*win->text == 0) {
        win->status = MESSAGE_STATUS_LAST_PAGE;
    }
    win->fn[MESSAGE_FN_LAST_WAIT] = _TOWaitMessageNoWaitNormal;
    return 0;
}

s32 _TOCloseMessageNoWaitNormal(TOMsgWindow *win)
{
    win->state = MESSAGE_STATE_CLOSE;
    win->fn[MESSAGE_FN_LAST_CLOSE] = _TOCloseMessageNoWaitNormal;
    return 0;
}

s32 _TOClearMessageNoWaitNormal(TOMsgWindow *win)
{
    win->open = 0;
    win->state = MESSAGE_STATE_NONE;
    return 0;
}

int _TODrawMessageNoWaitNormal(void)
{
    return 0;
}

int _TOFirstInitMessageNamesp(TOMsgWindow *win)
{
    s16 w = 0;
    s16 h = 0;
    u8 *text;
    s16 prefixWidth;

    win->w = 0;
    win->h = 0;
    win->textW = 0;
    win->textH = 0;
#ifdef FFX_MSG_LEGACY
    text = win->pageStart;
#else
    text = win->messageStart;
#endif
    while (*text != 0) {
        text = _TOGetMessageWH(win->id, text, &w, &h, win->fontMode, win->albhed | MESSAGE_SCAN_LINE);
        if (win->creditName == 1) {
            if (w > 0) {
                w += TOGetChangeMacroWidth(0, g_TONameSeparatorMacro, win->fontMode);
            }
            prefixWidth = w;
            h = 0;
        } else {
            h = 0;
            prefixWidth = 0;
        }
        text = _TOGetMessageWH(win->id, text, &w, &h, win->fontMode, win->albhed | MESSAGE_SCAN_PAGE);
        if (win->w < prefixWidth + w) {
            win->w = prefixWidth + w;
        }
        if (win->h < h) {
            win->h = h;
        }
    }
    return 0;
}

int _TOInitMessageWaitNamesp(TOMsgWindow *win)
{
    win->shownWords = 0;
    win->revealTime = 0;
    win->wait = 0;
    if (TOGetFFXVideoMode() != 0) {
        win->speed = 25;
    } else {
        win->speed = 30;
    }
    win->fn[MESSAGE_FN_LAST_INIT] = _TOInitMessageWaitNormal;
    resetTextColor(win);
    win->status = MESSAGE_STATUS_REVEAL;
    return 0;
}

s32 TOTextScrollStep(TOMsgWindow *win)
{
    win->shownWords = clamp_0(win->shownWords, win->pageWords);
    if (win->shownWords >= win->pageWords && win->wait == 0) {
        win->status = win->state = MESSAGE_STATE_WAIT; /* MESSAGE_STATUS_PAGE is the same number */
        if (*win->text == 0) {
            win->status = MESSAGE_STATUS_LAST_PAGE;
        }
        win->fn[MESSAGE_FN_CURRENT] = _TOWaitMessageWaitNormal;
        win->fn[MESSAGE_FN_LAST_REVEAL] = TOTextScrollStep;
    }
    TOTextScrollTick(win);
    win->shownWords = clamp_0(win->shownWords, win->pageWords);
    return 0;
}

int _TODrawMessageWaitNamesp(TOMsgWindow *win)
{
    /* DEBT(PADDING): the original frame has 64 unused bytes here, the size of the two locals of _TODrawMessageWaitNormal */
    TOGlyphInfo unusedGlyph;
    TextItem unusedItem;
    u8 albhed_buf[0x10];
    int line = 0;
    s16 start_x;
    u8 *macro;
    TextItem *it = &g_TOTextItem;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;

    win->cursor = win->pageStart;
    g_TOTextItem = win->pageItem;
    it->box = win->box;
    g_TOTextItem.col = win->color;
    it->fontMode = win->fontMode;
    win->wordIndex = 0;
    start_x = win->box.x0;
    while (win->wordIndex < win->shownWords) {
        switch (TOGetGroup(*win->cursor)) {
        case MESSAGE_GROUP_CHARACTER:
            showNextWord(win);
            if (line == 0) {
                if (win->creditName != 1) {
                    break;
                }
                if (win->albhed == MESSAGE_ALBHED) {
                    it->clut = 0;
                }
                TOGetFontInfo(win->cursor, glyph);
            } else if (win->albhed == MESSAGE_ALBHED) {
                switch (TOConvAlbhedWord(win->cursor, albhed_buf)) {
                case ALBHED_NO_LETTER:
                    it->clut = ALBHED_CLUT;
                    break;
                case ALBHED_CHANGED:
                    it->clut = ALBHED_CLUT;
                    break;
                case ALBHED_KNOWN:
                    it->clut = ALBHED_CLUT_KNOWN;
                    break;
                }
                TOGetFontInfo(albhed_buf, glyph);
            } else {
                TOGetFontInfo(win->cursor, glyph);
            }
            TOMakePktFont1612(it, glyph);
            break;
        case MESSAGE_GROUP_BREAK:
            if (line == 0) {
                if (win->creditName == 1 && win->prefixWords > 0) {
                    macro = g_TONameSeparatorMacro;
                    TODrawChangeMacro2(win, macro, it);
                }
                start_x = it->box.x0;
            } else {
                it->box.x0 = start_x;
                if (win->fontMode == FONT_MODE_EDGE) {
                    it->box.y0 += MESSAGE_LINE_H_WIDE;
                } else {
                    it->box.y0 += MESSAGE_LINE_H;
                }
            }
            line++;
            if (win->centered == 1) {
                TOAlignMessageCenter(win, win->cursor + 1, it);
            }
            break;
        case MESSAGE_GROUP_CONTROL:
            if (win->cursor[0] == MESSAGE_WAIT) {
                if (win->cursor[1] >= MESSAGE_WAIT_FRAMES) {
                    if (win->wordIndex >= win->drawnWords) {
                        TOSetDrawInfo(win->cursor, win, it);
                        win->shownWords = ++win->wordIndex;
                    } else {
                        win->wordIndex++;
                    }
                } else if (win->wordIndex >= win->drawnWords) {
                    TOSetDrawInfo(win->cursor, win, it);
                }
            } else {
                TOSetDrawInfo(win->cursor, win, it);
            }
            break;
        case MESSAGE_GROUP_MACRO:
            if (line == 0 && win->creditName == 0) {
                win->wordIndex += TOGetChangeMacroWordCount(win->id, win->cursor);
            } else {
                if (win->albhed == MESSAGE_ALBHED && line > 0) {
                    it->clut = ALBHED_CLUT_KNOWN;
                }
                macro = win->cursor;
                TODrawChangeMacro2(win, macro, it);
            }
            break;
        }
        win->cursor = TOSkipCode(win->cursor);
    }
    win->drawnWords = win->shownWords;
    win->nextItem = *it;
    return 0;
}

s32 _TOCloseMessageWaitNamesp(TOMsgWindow *win)
{
    win->fn[MESSAGE_FN_LAST_CLOSE] = _TOCloseMessageWaitNormal;
    win->color.c[3] -= 0x10;
    win->state = MESSAGE_STATE_CLOSE;
    return 0;
}

int _TODrawMovieMessageWaitNamesp(TOMsgWindow *win)
{
    TOGlyphInfo glyph_buf;
    TextItem item;
    /* DEBT(PADDING): the original frame has 64 unused bytes here, as in _TODrawMessageWaitNamesp */
    TOGlyphInfo unusedGlyph;
    TextItem unusedItem;
    u8 albhed_buf[0x10];
    int line = 0;
    s16 start_x;
    TextItem *it = &item;
    TOGlyphInfo *glyph = &glyph_buf;

    win->cursor = win->pageStart;
    item = win->pageItem;
    item.box = win->box;
    item.col = win->color;
    it->fontMode = win->fontMode;
    win->wordIndex = 0;
    start_x = win->box.x0;
    while (win->wordIndex < win->shownWords) {
        switch (TOGetGroup(*win->cursor)) {
        case MESSAGE_GROUP_CHARACTER:
            showNextWord(win);
            if (line == 0) {
                if (win->creditName != 1) {
                    break;
                }
                if (win->albhed == MESSAGE_ALBHED) {
                    it->clut = 0;
                }
                TOGetFontInfo(win->cursor, glyph);
            } else if (win->albhed == MESSAGE_ALBHED) {
                switch (TOConvAlbhedWord(win->cursor, albhed_buf)) {
                case ALBHED_NO_LETTER:
                    it->clut = ALBHED_CLUT;
                    break;
                case ALBHED_CHANGED:
                    it->clut = ALBHED_CLUT;
                    break;
                case ALBHED_KNOWN:
                    it->clut = ALBHED_CLUT_KNOWN;
                    break;
                }
                TOGetFontInfo(albhed_buf, glyph);
            } else {
                TOGetFontInfo(win->cursor, glyph);
            }
            TOMakePktMovieFont1612(it, glyph);
            break;
        case MESSAGE_GROUP_BREAK:
            if (line == 0) {
                if (win->creditName == 1 && win->prefixWords > 0) {
                    /* Bug of the original: not TODrawMovieChangeMacro2, so what follows the name gets the font of normal messages.
                     * It happens in every subtitle of a movie that begins with a name, if names are switched on. */
                    TODrawChangeMacro2(win, g_TONameSeparatorMacro, it);
                }
                start_x = it->box.x0;
            } else {
                it->box.x0 = start_x;
                if (win->fontMode == FONT_MODE_EDGE || win->fontMode == FONT_MODE_ITALIC) {
                    it->box.y0 += MESSAGE_LINE_H_WIDE;
                } else {
                    it->box.y0 += MESSAGE_LINE_H_WIDE;
                }
            }
            line++;
            if (win->centered == 1) {
                TOAlignMessageCenter(win, win->cursor + 1, it);
            }
            break;
        case MESSAGE_GROUP_CONTROL:
            if (win->cursor[0] == MESSAGE_WAIT) {
                if (win->cursor[1] >= MESSAGE_WAIT_FRAMES) {
                    if (win->wordIndex >= win->drawnWords) {
                        TOSetDrawInfo(win->cursor, win, it);
                        win->shownWords = ++win->wordIndex;
                    } else {
                        win->wordIndex++;
                    }
                } else if (win->wordIndex >= win->drawnWords) {
                    TOSetDrawInfo(win->cursor, win, it);
                }
            } else {
                TOSetDrawInfo(win->cursor, win, it);
            }
            break;
        case MESSAGE_GROUP_MACRO:
            if (line == 0 && win->creditName == 0) {
                win->wordIndex += TOGetChangeMacroWordCount(win->id, win->cursor);
            } else {
                if (win->albhed == MESSAGE_ALBHED && line > 0) {
                    it->clut = ALBHED_CLUT_KNOWN;
                }
                TODrawMovieChangeMacro2(win, win->cursor, it);
            }
            break;
        }
        win->cursor = TOSkipCode(win->cursor);
    }
    win->drawnWords = win->shownWords;
    win->nextItem = *it;
    return 0;
}

int _TOSetNewPageMessageNamesp(TOMsgWindow *win)
{
    s16 w = 0;
    s16 h = 0;
    u8 *text;
    s16 x;
    s16 y;

    nextPageStart(win);
    text = win->pageStart;
    nextPrimaryAlternatePage(win);
    win->prefixWords = TOGetWordCountLimit(win->id, text, 3);
#ifndef FFX_MSG_LEGACY
    win->totalWords = win->prefixWords;
    if (win->prefixWords > 0) {
        win->totalWords += TOGetWordCountLimit(win->id, g_TONameSeparatorMacro, 0);
    }
#endif
    if (win->creditName == 1) {
        text = _TOGetMessageWH(win->id, text, &w, &h, win->fontMode, win->albhed | MESSAGE_SCAN_LINE);
        if (w > 0) {
            w += TOGetChangeMacroWidth(win->id, g_TONameSeparatorMacro, win->fontMode);
        }
        win->prefixWidth = w;
        _TOGetMessageWH(win->id, text, &win->textW, &win->textH, win->fontMode, win->albhed | MESSAGE_SCAN_PAGE);
        win->textW += w;
#ifdef FFX_MSG_LEGACY
        win->shownWords = win->prefixWords;
#else
        win->shownWords = win->totalWords;
#endif
    } else {
        text = _TOGetMessageWH(win->id, text, &w, &h, win->fontMode, win->albhed | MESSAGE_SCAN_LINE);
        _TOGetMessageWH(win->id, text, &win->textW, &win->textH, win->fontMode, win->albhed | MESSAGE_SCAN_PAGE);
#ifdef FFX_MSG_LEGACY
        win->shownWords = win->prefixWords;
#else
        win->shownWords = win->totalWords;
#endif
    }
    if (win->speed == 0) {
        win->shownWords++;
    }
    win->drawnWords = 0;
    win->pageWords = TOGetWordCount(win->id, win->pageStart);
    if (win->creditName == 1) {
        if (win->prefixWords > 0) {
            win->pageWords += TOGetWordCount(0, TOGetChangeMacroAddress(0, g_TONameSeparatorMacro));
        }
    }
#ifndef FFX_MSG_LEGACY
    if (win->prefixWords > 0) {
        s16 count = win->prefixWords;
        if (win->creditName == 1) {
            count = win->totalWords;
        }
        if (win->pageWords == count) {
            win->hidden = 1;
        }
    }
#endif
    x = win->x + (win->w - win->textW) / 2;
    y = win->y + (win->h - win->textH) / 2;
    TOSetRectDirect(&win->box.x0, x, y, win->textW, win->textH);
#ifdef FFX_MSG_LEGACY
    if (win->prefixWords > 0) {
#else
    if (win->totalWords > 0) {
#endif
        win->centered = 0;
    }
    if (win->hasInput == 1 && win->inputMode > 0) {
        _TOScanSelecterWH(win->id, win->pageStart, win->fontMode, MESSAGE_SCAN_PAGE);
    }
    win->state = MESSAGE_STATE_REVEAL;
    win->status = MESSAGE_STATUS_REVEAL;
    win->fn[MESSAGE_FN_CURRENT] = win->fn[MESSAGE_FN_LAST_REVEAL];
    win->pageItem = win->nextItem;
    return 0;
}

void TOAlignMessageCenter(TOMsgWindow *win, u8 *text, TextItem *out)
{
    s16 size[2];

    _TOGetMessageWH(win->id, text, &size[0], &size[1], win->fontMode, MESSAGE_SCAN_NO_ENTRY | MESSAGE_SCAN_LINE);
    out->box.x0 = win->box.x0 + (win->box.x1 - win->box.x0 - size[0]) / 2;
}

void TOAlignMessageLeft(TOMsgWindow *win, int unused, TextItem *out)
{
    out->box.x0 = win->box.x0;
}

void TOAlignMessageRight(TOMsgWindow *win, u8 *text, TextItem *out)
{
    s16 size[2];

    _TOGetMessageWH(win->id, text, &size[0], &size[1], win->fontMode, MESSAGE_SCAN_LINE);
    out->box.x0 = win->box.x1 - size[0];
}
