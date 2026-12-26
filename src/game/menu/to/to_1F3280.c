/* tu_219 0x1f3280-0x1f4818: low; ~TOBtlDrawWeaponAbilityWindow (config/tu_map.tsv) */
/* Text and numbers in the large message font for menus and battle windows. The main routine draws a string with its
 * control codes for color, line break, button icons and inserted words; the other functions are variants with fixed
 * color, transparency, centering or right alignment, either into a given packet or into the current one. The first
 * function draws the ability list of the equipment under the cursor of the battle weapon window. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/message_text.h"
#include "ffx/menu_screens.h"
#include "ffx/btl_menu_window.h"
#include "ffx/battle_codes.h"
#include "ffx/language.h"

void TODrawScissorXYWH(int x, int y, int w, int h);
void *TOAddPktMenuIcon(void *list, int x, int y, u8 icon);

/* The window is centered on y and at least so wide that a name of this width fits. */
enum { ABILITY_NAME_MIN_W = 0x6A };

void TOBtlDrawWeaponAbilityWindow(int id, int x, int y)
{
    s16 textW;
    s16 textH;
    ExcelTextBase base;
    SaveEquipment *weapon = MsGetSaveWeapon(id, &base.bytes);
    int maxW;
    int i;

    if (weapon->slots == 0) {
        return;
    }
    maxW = 0;
    for (i = 0; i < weapon->slots; i++) {
        if (weapon->abilities[i] != BTL_ITEM_NONE) {
            BattleAutoAbility *ability = MsGetRomAbility(weapon->abilities[i], &base.bytes);
            _TOGetMessageWH(0, base.bytes + ability->name.parts[0].offset, &textW, &textH, 0, 0);
            if (maxW < textW) {
                maxW = textW;
            }
        }
    }
    if (maxW < ABILITY_NAME_MIN_W) {
        maxW = ABILITY_NAME_MIN_W;
    }
    y -= 3;
    y -= weapon->slots * (BTL_ROW_H / 2);
    TODrawScissorXYWH(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    TOMkpBtlWindowFrame(x, y, maxW + 0x2A, weapon->slots * BTL_ROW_H + 6);
    for (i = 0; i < weapon->slots; i++) {
        if (weapon->abilities[i] == BTL_ITEM_NONE) {
            TOMkpBaseMesFontPlain(MsMenuGetText(MENU_TEXT_MENU1, BTL_TEXT_EMPTY_SLOT, 0), x + 0xD, i * BTL_ROW_H + y + 7);
        } else {
            BattleAutoAbility *ability = MsGetRomAbility(weapon->abilities[i], &base.bytes);
            void *name = base.bytes + ability->name.parts[0].offset;

            g_TOPktCursor = TOAddPktMenuIcon(g_TOPktCursor, x + 0xD, i * BTL_ROW_H + y + 5, ability->icon);
            g_TOPktCursor = TOAddPktBaseMesFont(g_TOPktCursor, name, x + 0x20, i * BTL_ROW_H + y + 4, 0);
        }
    }
}

void TOMkpMenuWeaponNameIcon(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAddPktMenuWeaponNameIcon(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
}

void TOMkpMesValue(int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAddPktMesValue(g_TOPktCursor, value, x, y, clut);
    TOCtrlPkt();
}

void TOMkpValueFontLClutRight(int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpValueFontLClutRight(g_TOPktCursor, value, x, y, clut);
    TOCtrlPkt();
}

void TOMkpMesValueType(int digits, int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAddPktMesValueType(g_TOPktCursor, digits, value, x, y, clut);
    TOCtrlPkt();
}

void TOMkpValueFontLClutRightType(int digits, int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpValueFontLClutRightType(g_TOPktCursor, digits, value, x, y, clut);
    TOCtrlPkt();
}

void TOMkpEasyMesFontLCenter(void *text, int x, int y)
{
    s16 size[2];

    _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
    g_TOPktCursor = TOAddPktBaseMesFontPlain(g_TOPktCursor, text, x - size[0] / 2, y);
    TOCtrlPkt();
}

void TOMkpBaseMesFontPlainRight(u8 *text, int x, int y)
{
    s16 size[2];

    _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
    g_TOPktCursor = TOAddPktBaseMesFontPlain(g_TOPktCursor, text, x - size[0], y);
    TOCtrlPkt();
}

void TOMkpBaseMesFontRight(u8 *text, int x, int y, int clut)
{
    s16 size[2];

    _TOGetMessageWH(0, text, &size[0], &size[1], 0, 0);
    g_TOPktCursor = TOAddPktBaseMesFont(g_TOPktCursor, text, x - size[0], y, clut);
    TOCtrlPkt();
}

int TOMkpBaseMesFontPlain(void *text, int x, int y)
{
    g_TOPktCursor = TOAddPktBaseMesFontPlain(g_TOPktCursor, text, x, y);
    TOCtrlPkt();
    NO_RESULT;
}

void TOMkpBaseMesFont(void *text, int x, int y, int clut)
{
    g_TOPktCursor = TOAddPktBaseMesFont(g_TOPktCursor, text, x, y, clut);
    TOCtrlPkt();
}

void TOMkpBaseMesFontAlpha(void *text, int x, int y, int clut, int alpha)
{
    g_TOPktCursor = TOAddPktBaseMesFontAlpha(g_TOPktCursor, text, x, y, clut, alpha);
    TOCtrlPkt();
}

void TOMkpBaseMesFontRGBA(void *text, int x, int y, int clut, int r, int g, int b, int a)
{
    g_TOPktCursor = TOAddPktBaseMesFontRGBA(g_TOPktCursor, text, x, y, clut, r, g, b, a);
    TOCtrlPkt();
}

void TOMkpBaseMesFontL(int id, void *text, int x, int y)
{
    g_TOPktCursor = TOAddPktBaseMesFontL(g_TOPktCursor, id, text, x, y);
    TOCtrlPkt();
}

void TOMkpBaseMesFontLClut(int id, void *text, int x, int y, int clut)
{
    g_TOPktCursor = TOAddPktBaseMesFontLClut(g_TOPktCursor, id, text, x, y, clut);
    TOCtrlPkt();
}

void TOMkpBaseMesFontLClutAlpha(int id, void *text, int x, int y, int clut, int alpha)
{
    g_TOPktCursor = TOAddPktBaseMesFontLClutAlpha(g_TOPktCursor, id, text, x, y, clut, alpha);
    TOCtrlPkt();
}

void TOMkpBaseMesFontLClutRGBA(int id, void *text, int x, int y, int clut, int r, int g, int b, int a)
{
    g_TOPktCursor = TOAddPktBaseMesFontLClutRGBA(g_TOPktCursor, id, text, x, y, clut, r, g, b, a);
    TOCtrlPkt();
}

void TOMkpBaseMesFontLClutTypeRGBA(int id, void *text, int x, int y, int clut, int fontMode, int r, int g, int b, int a)
{
    g_TOPktCursor = TOAddPktBaseMesFontLClutTypeRGBA(g_TOPktCursor, id, text, x, y, clut, fontMode, r, g, b, a);
    TOCtrlPkt();
}

void TOMkpMesFont1612Grey(void *text, int x, int y, int clut, int inter)
{
    g_TOPktCursor = TOAddPktMesFont1612Grey(g_TOPktCursor, text, x, y, clut, inter);
    TOCtrlPkt();
}

void *TOAdpValueFontLClutRightRGBA(void *list, int value, int x, int y, int clut, int r, int g, int b, int a)
{
    char buf[32];

    TOValueToMesFontL(value, buf, 0);
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
        x -= strlen(buf) * FONT_L_DIGIT_W_JAPANESE;
    } else {
        x -= strlen(buf) * FONT_L_DIGIT_W;
    }
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

void *TOAdpValueFontLClutRight(void *list, int value, int x, int y, int clut)
{
    char buf[32];

    TOValueToMesFontL(value, buf, 0);
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
        x -= strlen(buf) * FONT_L_DIGIT_W_JAPANESE;
    } else {
        x -= strlen(buf) * FONT_L_DIGIT_W;
    }
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktMesValueRGBA(void *list, int value, int x, int y, int clut, int r, int g, int b, int a)
{
    char buf[32];

    TOValueToMesFontL(value, buf, 0);
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

void *TOAddPktMesValue(void *list, int value, int x, int y, int clut)
{
    char buf[32];

    TOValueToMesFontL(value, buf, 0);
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktMesValueTypeRGBA(void *list, int digits, int value, int x, int y, int clut, int r, int g, int b, int a)
{
    char buf[32];

    TOValueToMesFontL(value, buf, digits);
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

void *TOAddPktMesValueType(void *list, int digits, int value, int x, int y, int clut)
{
    char buf[32];

    TOValueToMesFontL(value, buf, digits);
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAdpValueFontLClutRightTypeRGBA(void *list, int digits, int value, int x, int y, int clut, int r, int g, int b, int a)
{
    char buf[32];

    TOValueToMesFontL(value, buf, digits);
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
        x -= strlen(buf) * FONT_L_DIGIT_W_JAPANESE;
    } else {
        x -= strlen(buf) * FONT_L_DIGIT_W;
    }
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

void *TOAdpValueFontLClutRightType(void *list, int digits, int value, int x, int y, int clut)
{
    char buf[32];

    TOValueToMesFontL(value, buf, digits);
    if (TOGetFFXLang() == TO_LANG_JP && MsGetSaveConfigEnglish() == 0) {
        x -= strlen(buf) * FONT_L_DIGIT_W_JAPANESE;
    } else {
        x -= strlen(buf) * FONT_L_DIGIT_W;
    }
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, buf, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontPlain(void *list, void *text, int x, int y)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, 0, text, x, y, 0, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFont(void *list, void *text, int x, int y, int clut)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, text, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontAlpha(void *list, void *text, int x, int y, int clut, int alpha)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, text, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, alpha);
}

void *TOAddPktBaseMesFontRGBA(void *list, void *text, int x, int y, int clut, int r, int g, int b, int a)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, -1, text, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

void *TOAddPktBaseMesFontL(void *list, int id, void *text, int x, int y)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, 0, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontLClut(void *list, int id, void *text, int x, int y, int clut)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktBaseMesFontLClutAlpha(void *list, int id, void *text, int x, int y, int clut, int alpha)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, clut, FONT_MODE_SHADOW, 0x80, 0x80, 0x80, alpha);
}

void *TOAddPktBaseMesFontLClutRGBA(void *list, int id, void *text, int x, int y, int clut, int r, int g, int b, int a)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

void *TOAddPktBaseMesFontLClutRGBA_copy(void *list, int id, void *text, int x, int y, int clut, int r, int g, int b, int a)
{
    return TOAddPktBaseMesFontLClutTypeRGBA(list, id, text, x, y, clut, FONT_MODE_SHADOW, r, g, b, a);
}

extern TOGlyphInfo g_TOGlyphInfo;
extern TextItem g_TOTextItem;
struct TextItem;
void *TOAddPktChangeMacro(int id, u8 *s, struct TextItem *item);

/* id: the window whose values the inserted words take, -1 for a text without such words */
void *TOAddPktBaseMesFontLClutTypeRGBA(void *list, int id, void *text, int x, int y, int clut, int fontMode, int r, int g, int b, int a)
{
    u8 *str = text;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    TextItem *item = &g_TOTextItem;

    memset(glyph, 0, sizeof(*glyph));
    memset(item, 0, sizeof(*item));
    g_TOPktCursor = list;
    messageItemInit(item, x, y, r, g, b, a, fontMode, clut);
    while (*str != 0) {
        switch (TOGetGroup(*str)) {
        case MESSAGE_GROUP_CHARACTER:
            TOGetFontInfo(str, glyph);
            if (item->fontMode == FONT_MODE_EDGE) {
                messageAddEdgedChar(item, glyph);
            } else {
                messageAddChar(item, glyph);
            }
            break;
        case MESSAGE_GROUP_BREAK:
            item->box.x0 = x;
            if (item->fontMode == FONT_MODE_SHADOW) {
                item->box.y0 += MESSAGE_LINE_H;
            } else {
                item->box.y0 += MESSAGE_LINE_H_WIDE;
            }
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*str == MESSAGE_POSITION) {
                if (str[1] >= 0xE1 && str[1] <= 0xEF) { /* 1 to 15 pixels further */
                    item->box.x0 += str[1] - MESSAGE_POSITION_FURTHER;
                }
            } else {
                if (*str == MESSAGE_COLOR) {
                    messageSetColor(item, str);
                }
                if (*str == MESSAGE_BUTTON) {
                    g_TOPktCursor = TOAdpButtonIconRGBA(g_TOPktCursor, str[1], item->box.x0, item->box.y0, r, g, b, a);
                    item->box.x0 += TOGetButtonIconWidth(str[1]);
                }
            }
            break;
        case MESSAGE_GROUP_MACRO:
            if (id != -1) {
                TOAddPktChangeMacro(id, str, item);
            }
            break;
        }
        str = TOSkipCode(str);
    }
    return g_TOPktCursor;
}

void *TOAddPktMesFont1612Grey(void *list, u8 *text, int x, int y, int clut, int inter)
{
    return TOAddPktMesFont1612(list, text, x, y, clut, 0x80, 0x80, 0x80, 0x80, inter);
}

u8 *TOGetFontInfoInterMode(u8 *s, void *out, int mode);

void *TOAddPktMesFont1612(void *list, u8 *str, int x, int y, int clut, int r, int g, int b, int a, int inter)
{
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    TextItem *item = &g_TOTextItem;

    memset(glyph, 0, sizeof(*glyph));
    memset(item, 0, sizeof(*item));
    g_TOPktCursor = list;
    messageItemInit(item, x, y, r, g, b, a, FONT_MODE_SHADOW, clut);
    while (*str != 0) {
        TOGetFontInfoInterMode(str, glyph, inter);
        messageAddChar(item, glyph);
        str = TOSkipCode(str);
    }
    return g_TOPktCursor;
}
