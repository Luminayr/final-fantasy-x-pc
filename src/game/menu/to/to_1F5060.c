/* tu_221 0x1f5060-0x1f8418: low; ~TOAdpMenuIconWeaponName2 (config/tu_map.tsv) */
/* Text drawing for menu and battle packets. The first group draws an icon followed by the name of a command, item,
 * weapon, ability, key item or character; the next groups draw strings and numbers in the medium font, two smaller
 * ASCII fonts, the small font and the large font with control codes. It also draws two styles of stretched window
 * frame. Most functions append to a given packet and return its new end. */
#include "common.h"
#include "ffx/menu_vram.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_psm.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_popup.h"
#include "ffx/message_text.h"
#include "ffx/menu_screens.h"

/* Where the fonts lie in the texture at TO_VRAM_ASCII_FONT. The characters of the first are in the order of the message
 * codes, those of the others begin with the space. Each cell holds two of them, which the palette separates;
 * ..._ROW is the number of characters in a row. */
enum {
    FONT_M_CODE_V = 0, FONT_M_ASCII_V = 0x90, /* 10 x 12 pixels */
    FONT_3D80_V = 0xC0,                       /* 8 x 10 */
    FONT_3D80_SMALL_V = 0xF0                  /* 8 x 8 */
};
enum { FONT_M_W = 10, FONT_M_H = 12, FONT_M_STEP = 12, FONT_M_ROW = 24 };
enum { FONT_3D80_W = 8, FONT_3D80_H = 10, FONT_3D80_SMALL_H = 8, FONT_3D80_STEP = 10, FONT_3D80_ROW = 32 };

/* An icon with the name to the right of it */
enum { NAME_ICON_X = 0xC, NAME_TEXT_X = 0x1D };

/* Button icon in the large font, and the distance of the digits in the small font */
enum { BUTTON_ICON_STEP = 0x16, FONT_S_DIGIT_STEP = 11 };

void *TOAddPktCommandIconName(void *list, int id, int x, int y, int clut)
{
    u8 *base;
    BattleActionData *action = MsGetComData(id, &base);
    u8 *text = base + action->name.parts[0].offset;

    y++;
    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y, action->icon);
    return TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, y, clut);
}

void *TOAdpMenuIconItemAbmap(void *list, int id, int x, int y, int clut)
{
    u8 *base;
    BattleItemData *item = MsGetRomItem(id, &base);
    u8 *text = base + item->action.name.parts[0].offset;

    y++;
    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y, item->action.icon);
    return TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, y, clut);
}

void *TOAdpMenuIconWeaponName2(void *list, SaveEquipment *equipment, int x, int y, int clut)
{
    u8 *text = MsWeaponName(equipment->nameId, equipment->owner, MsGetSaveConfigHiragana(), 0);
    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y + 1, equipment->kind + equipment->owner * 2 + 1);
    list = TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, y + 1, clut);
    if (equipment->owner == equipment->equippedBy) {
        list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y + 1, MENU_ICON_EQUIPPED);
    }
    return list;
}

void *TOAdpMenuIconWeaponName(void *list, int id, int x, int y, int clut)
{
    u8 *buf;
    SaveEquipment *equipment = MsGetSaveWeapon(id, &buf);
    int rowY = y + 1;
    u8 *text = MsGetSaveWeaponName(id);

    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, rowY, (equipment->kind + equipment->owner * 2 + 1) & 0xFF);
    list = TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, rowY, clut);
    if (equipment->owner == equipment->equippedBy) {
        list = TOAddPktMenuIcon(list, x + NAME_ICON_X, rowY, MENU_ICON_EQUIPPED);
    }
    return list;
}

void *TOAdpMenuIconAbilityName(void *list, int id, int x, int y, int clut)
{
    u8 *base;
    BattleAutoAbility *ability = MsGetRomAbility(id, &base);
    u8 *text = base + ability->name.parts[0].offset;

    y++;
    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y, ability->icon);
    return TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, y, clut);
}

void *TOAdpMenuIconImportantName(void *list, int id, int x, int y, int clut)
{
    u8 *base;
    KeyItemData *item = MsImportantPtr(id, &base);
    u8 *text = base + item->name.parts[0].offset;

    y++;
    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y, item->icon);
    return TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, y, clut);
}

void *TOAdpMenuIconChrName(void *list, int id, int x, int y, int clut)
{
    u8 *text = TOGetSaveChrName(id);

    y++;
    list = TOAddPktMenuIcon(list, x + NAME_ICON_X, y, MENU_ICON_CHARACTER);
    return TOAddPktBaseMesFont(list, text, x + NAME_TEXT_X, y, clut);
}

void TOMkpMenuIconCommandName(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAddPktCommandIconName(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
}

int TOMkpMenuIconItemName(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpMenuIconItemAbmap(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
    NO_RESULT;
}

void TOMkpMenuIconWeaponName(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpMenuIconWeaponName(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
}

void TOMkpMenuIconAbilityName(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpMenuIconAbilityName(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
}

void TOMkpMenuIconImportantName(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpMenuIconImportantName(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
}

void TOMkpMenuIconChrName(int id, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpMenuIconChrName(g_TOPktCursor, id, x, y, clut);
    TOCtrlPkt();
}

void TOMkpSetEnvSubFont(void)
{
    g_TOPktCursor = TOAdpSetEnvSubFont(g_TOPktCursor);
    TOCtrlPkt();
}

void *TOAdpSetEnvSubFont(void *list)
{
    Qword *p = list;

    GIFP_AD_TAG(p, 5);
    GIFP_AD(p, 0, GS_REG_TEXFLUSH);
    GIFP_AD(p, SCE_GS_SET_ALPHA(0, 1, 0, 1, 0x80), GS_REG_ALPHA_1);
    GIFP_AD(p, SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 0, 0), GS_REG_TEST_1);
    GIFP_AD(p, SCE_GS_SET_TEX1(0, 0, 1, 1, 0, 0, 0), GS_REG_TEX1_1);
    GIFP_AD(p, SCE_GS_SET_CLAMP(1, 1, 0, 0, 0, 0), GS_REG_CLAMP_1);
    return p;
}

void TOMkpStrFontMCode(u8 *text, int x, int y)
{
    g_TOPktCursor = TOAdpStrFontMCode(g_TOPktCursor, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpStrFontMCodeColour(u8 *text, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpStrFontMCode(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpStrFontMCodeAlpha(u8 *text, int x, int y, int clut, int alpha)
{
    g_TOPktCursor = TOAdpStrFontMCode(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, alpha);
    TOCtrlPkt();
}

void TOMkpStrFontMCodeRGBA(u8 *text, int x, int y, int clut, int r, int g, int b, int a)
{
    g_TOPktCursor = TOAdpStrFontMCode(g_TOPktCursor, text, x, y, clut, r, g, b, a);
    TOCtrlPkt();
}

void *TOAdpStrFontMCode(void *list, u8 *text, int x, int y, int clut, int r, int g, int b, int a)
{
    list = TOAdpSetEnvSubFont(list);
    while (*text != 0) {
        list = TOAdpFontMCode(list, text, x, y, clut, r, g, b, a);
        x += FONT_M_STEP;
        text = TOSkipCode(text);
    }
    return list;
}

/* One character of one of these fonts: a shadow one pixel further, then the character. Uses u0, v0, the CLUT numbers
 * csa0 and csa1, r, g, b and alpha of the function. */
#define ASCII_FONT_SPRITE(p, x, y, w, h) \
    { \
        p->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE, 0, 14); \
        p->ul64[1] = 0x43431EE43431EEUL; \
        p++; \
        p = (Qword *)TOAdpTEX0((GsAdPacket *)p, TO_VRAM_ASCII_FONT, 2, SCE_GS_PSMT8, 7, 8, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 1); \
        p = (Qword *)TOAdpTEX0((GsAdPacket *)p, TO_VRAM_ASCII_FONT, 2, SCE_GS_PSMT4, 7, 8, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, csa1, 0); \
        p = (Qword *)TOAdpWords4((Quad32 *)p, r, g, b, alpha); \
        p = (Qword *)TOAdpXY2((Quad32 *)p, u0, v0); \
        p = (Qword *)TOAdpXYZ2Offset((Quad32 *)p, x + 1, y + 1); \
        p = (Qword *)TOAdpXY2((Quad32 *)p, u0 + w, v0 + h); \
        p = (Qword *)TOAdpXYZ2Offset((Quad32 *)p, x + w + 1, y + h + 1); \
        p = (Qword *)TOAdpTEX0((GsAdPacket *)p, TO_VRAM_ASCII_FONT, 2, SCE_GS_PSMT8, 7, 8, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32, 0, 0, 1); \
        p = (Qword *)TOAdpTEX0((GsAdPacket *)p, TO_VRAM_ASCII_FONT, 2, SCE_GS_PSMT4, 7, 8, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32, 0, csa0, 0); \
        p = (Qword *)TOAdpWords4((Quad32 *)p, r, g, b, alpha); \
        p = (Qword *)TOAdpXY2((Quad32 *)p, u0, v0); \
        p = (Qword *)TOAdpXYZ2Offset((Quad32 *)p, x, y); \
        p = (Qword *)TOAdpXY2((Quad32 *)p, u0 + w, v0 + h); \
        p = (Qword *)TOAdpXYZ2Offset((Quad32 *)p, x + w, y + h); \
    }

void *TOAdpFontMCode(void *list, u8 *text, int x, int y, int clut, int r, int g, int b, int alpha)
{
    Qword *p = list;
    int ch;
    int u0;
    int v0;
    int csa0;
    int csa1;

    /* below MESSAGE_CHARACTER_FIRST: the first of two bytes, a character of the second sheet */
    if (*text < MESSAGE_CHARACTER_FIRST) {
        ch = text[1] + (MESSAGE_SHEET_CHARACTERS - MESSAGE_CHARACTER_FIRST);
    } else {
        ch = *text - MESSAGE_CHARACTER_FIRST;
    }
    u0 = ((ch % FONT_M_ROW) / 2) * FONT_M_W;
    v0 = (ch / FONT_M_ROW) * FONT_M_H + FONT_M_CODE_V;
    csa0 = (clut & 0xF) * 2 + (ch & 1);
    csa1 = ((clut >> 4) & 0xF) * 2 + (ch & 1);

    ASCII_FONT_SPRITE(p, x, y, FONT_M_W, FONT_M_H);
    return p;
}

void TOMkpEasyStrFontM(char *text, int x, int y)
{
    g_TOPktCursor = TOAdpStrFontM(g_TOPktCursor, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpStrFontM(char *text, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpStrFontM(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpStrFontMAlpha(char *text, int x, int y, int clut, int alpha)
{
    g_TOPktCursor = TOAdpStrFontM(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, alpha);
    TOCtrlPkt();
}

void TOMkpStrFontMRGBA(char *text, int x, int y, int clut, int r, int g, int b, int a)
{
    g_TOPktCursor = TOAdpStrFontM(g_TOPktCursor, text, x, y, clut, r, g, b, a);
    TOCtrlPkt();
}

void TOMkpValueFontM(int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpValueFontM(g_TOPktCursor, value, x, y, clut);
}

int TOMkpValueFontMClutRight(int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpValueFontMClutRight(g_TOPktCursor, value, x, y, clut);
    NO_RESULT;
}

void *TOAdpValueFontM(void *list, int value, int x, int y, int clut)
{
    char buf[32];

    sprintf(buf, g_TOFmtDecimal, value);
    return TOAdpStrFontM(list, buf, x, y, clut, 0x80, 0x80, 0x80, 0x80);
}

void *TOAdpValueFontMClutRight(void *list, int value, int x, int y, int clut)
{
    char buf[32];

    sprintf(buf, g_TOFmtDecimal, value);
    x += 2;
    return TOAdpStrFontM(list, buf, x - strlen(buf) * FONT_M_STEP, y, clut, 0x80, 0x80, 0x80, 0x80);
}

void *TOAdpStrFontM(void *list, char *text, int x, int y, int clut, int r, int g, int b, int a)
{

    list = TOAdpSetEnvSubFont(list);
    while (*text != 0) {
        list = TOAdpFontM_ASCII(list, text, x, y, clut, r, g, b, a);
        text++;
        x += FONT_M_STEP;
    }
    return list;
}

void TOMkpFontM_ASCII(char *text, int x, int y)
{
    g_TOPktCursor = TOAdpFontM_ASCII(g_TOPktCursor, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void *TOAdpFontM_ASCII(void *list, char *text, int x, int y, int clut, int r, int g, int b, int alpha)
{
    Qword *p = list;
    int ch = *text - ' ';
    int u0 = ((ch % FONT_M_ROW) / 2) * FONT_M_W;
    int v0 = (ch / FONT_M_ROW) * FONT_M_H + FONT_M_ASCII_V;
    int csa0 = (clut & 0xF) * 2 + (ch & 1);
    int csa1 = ((clut >> 4) & 0xF) * 2 + (ch & 1);

    ASCII_FONT_SPRITE(p, x, y, FONT_M_W, FONT_M_H);
    return p;
}

void TOMkpValueFont3d80(int value, int x, int y, int clut)
{
    g_TOPktCursor = TOAdpValueFont3d80(g_TOPktCursor, value, x, y, clut);
}

void *TOAdpValueFont3d80(void *list, int value, int x, int y, int clut)
{
    char buf[32];

    sprintf(buf, g_TOFmtDecimal, value);
    x += 2;
    return TODrawFont3d80String(list, buf, x - strlen(buf) * FONT_3D80_STEP, y, clut, 0x80, 0x80, 0x80, 0x80);
}

void TOMkpFont3d80String(char *text, int x, int y)
{
    g_TOPktCursor = TODrawFont3d80String(g_TOPktCursor, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpFont3d80StringColour(char *text, int x, int y, int clut)
{
    g_TOPktCursor = TODrawFont3d80String(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpFont3d80StringAlpha(char *text, int x, int y, int clut, int alpha)
{
    g_TOPktCursor = TODrawFont3d80String(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, alpha);
    TOCtrlPkt();
}

void TOMkpFont3d80StringRGBA(char *text, int x, int y, int clut, int r, int g, int b, int a)
{
    g_TOPktCursor = TODrawFont3d80String(g_TOPktCursor, text, x, y, clut, r, g, b, a);
    TOCtrlPkt();
}

void *TODrawFont3d80String(void *list, char *text, int x, int y, int clut, int r, int g, int b, int a)
{

    list = TOAdpSetEnvSubFont(list);
    while (*text != 0) {
        list = TODrawFont3d80Glyph(list, text, x, y, clut, r, g, b, a);
        text++;
        x += FONT_3D80_STEP;
    }
    return list;
}

void *TODrawFont3d80Glyph(void *list, char *text, int x, int y, int clut, int r, int g, int b, int alpha)
{
    Qword *p = list;
    int ch = *text - ' ';
    int u0 = ((ch % FONT_3D80_ROW) / 2) * FONT_3D80_W;
    int v0 = (ch / FONT_3D80_ROW) * FONT_3D80_H + FONT_3D80_V;
    int csa0 = (clut & 0xF) * 2 + (ch & 1);
    int csa1 = ((clut >> 4) & 0xF) * 2 + (ch & 1);

    ASCII_FONT_SPRITE(p, x, y, FONT_3D80_W, FONT_3D80_H);
    return p;
}

void TOMkpFont3d80SmallString(char *text, int x, int y)
{
    g_TOPktCursor = TODrawFont3d80SmallString(g_TOPktCursor, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpFont3d80SmallStringColour(char *text, int x, int y, int clut)
{
    g_TOPktCursor = TODrawFont3d80SmallString(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, 0x80);
    TOCtrlPkt();
}

void TOMkpFont3d80SmallStringAlpha(char *text, int x, int y, int clut, int alpha)
{
    g_TOPktCursor = TODrawFont3d80SmallString(g_TOPktCursor, text, x, y, clut, 0x80, 0x80, 0x80, alpha);
    TOCtrlPkt();
}

void TOMkpFont3d80SmallStringRGBA(char *text, int x, int y, int clut, int r, int g, int b, int a)
{
    g_TOPktCursor = TODrawFont3d80SmallString(g_TOPktCursor, text, x, y, clut, r, g, b, a);
    TOCtrlPkt();
}

void *TODrawFont3d80SmallString(void *list, char *text, int x, int y, int clut, int r, int g, int b, int a)
{

    list = TOAdpSetEnvSubFont(list);
    while (*text != 0) {
        list = TODrawFont3d80SmallGlyph(list, text, x, y, clut, r, g, b, a);
        text++;
        x += FONT_3D80_STEP;
    }
    return list;
}

void *TODrawFont3d80SmallGlyph(void *list, char *text, int x, int y, int clut, int r, int g, int b, int alpha)
{
    Qword *p = list;
    int ch = *text - ' ';
    int u0 = ((ch % FONT_3D80_ROW) / 2) * FONT_3D80_W;
    int v0 = (ch / FONT_3D80_ROW) * FONT_3D80_SMALL_H + FONT_3D80_SMALL_V;
    int csa0 = (clut & 0xF) * 2 + (ch & 1);
    int csa1 = ((clut >> 4) & 0xF) * 2 + (ch & 1);

    ASCII_FONT_SPRITE(p, x, y, FONT_3D80_W, FONT_3D80_SMALL_H);
    return p;
}

void TOInitAddPkt(void)
{
    g_TOAddPktEnabled = 0;
}

void TOSetAddPkt(void)
{
    g_TOAddPktEnabled = 1;
}

u64 TOGetGsRegWord(void)
{
    return SCE_GS_SET_TEX0(TO_VRAM_MENU, 4, SCE_GS_PSMT8, 8, 8, 1, 0, TO_CLUT_MENU, SCE_GS_PSMCT32, 0, 0, 1);
}

/* The GS block after the four of TO_CLUT_SMALL_FACE. No caller is known. */
s32 func_001F6EC0(void)
{
    return TO_CLUT_SMALL_FACE + 4;
}

void *TOAdpSetEnvScreenScissor(void *list)
{
    g_TOPktCursor = list;
    GIF_AD_TAG(5);
    TOGsTEXFLUSH();
    GIF_AD(SCE_GS_SET_SCISSOR(0, MENU_SCREEN_W - 1, 0, MENU_SCREEN_H - 1), GS_REG_SCISSOR_1);
    GIF_AD(SCE_GS_SET_CLAMP(0, 0, 0, 0, 0, 0), GS_REG_CLAMP_1);
    GIF_AD(SCE_GS_SET_ALPHA(0, 1, 0, 1, 0x80), GS_REG_ALPHA_1);
    GIF_AD(SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 0, 0), GS_REG_TEST_1);
    return g_TOPktCursor;
}

/* A frame of nine parts: the corners keep their size, the edges and the middle are stretched. */
void *TOAdpWindowFrameSheet3E00(void *list, int x0, int y0, int x1, int y1)
{
    int middleW;
    int middleH;

    g_TOPktCursor = list;
    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(6, 0, 0, 0, 0, 1);
    GIF_CUR()->ul64[1] = GIF_REG_AD;
    GIF_NEXT();
    TOGsTEXFLUSH();
    GIF_AD(SCE_GS_SET_SCISSOR(0, MENU_SCREEN_W - 1, 0, MENU_SCREEN_H - 1), GS_REG_SCISSOR_1);
    GIF_AD(SCE_GS_SET_CLAMP(0, 0, 0, 0, 0, 0), GS_REG_CLAMP_1);
    GIF_AD(SCE_GS_SET_ALPHA(0, 1, 0, 1, 0x80), GS_REG_ALPHA_1);
    GIF_AD(SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 0, 0), GS_REG_TEST_1);
    GIF_AD(SCE_GS_SET_TEX0(TO_VRAM_MENU, 4, SCE_GS_PSMT8, 8, 8, 1, 0, TO_CLUT_MENU, SCE_GS_PSMCT32, 0, 0, 2), GS_REG_TEX0_1);
    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(9, 1, 1, MENU_PRIM_SPRITE, 0, 5);
    GIF_CUR()->ul64[1] = 0x43431;
    GIF_NEXT();
    middleW = (x1 - x0) - (0x11 + 0x11);
    middleH = (y1 - y0) - (0xA + 0xA);

    FRAME_CELL(x0, y0, x0 + 0x11, y0 + 0xA, 0x88, 0, 0x99, 0xA);
    FRAME_CELL(x0 + 0x11, y0, x0 + 0x11 + middleW, y0 + 0xA, 0x99, 0, 0x9C, 0xA);
    FRAME_CELL(x0 + 0x11 + middleW, y0, x0 + 0x11 + middleW + 0x11, y0 + 0xA, 0x9D, 0, 0xAE, 0xA);
    FRAME_CELL(x0, y0 + 0xA, x0 + 0x11, y0 + 0xA + middleH, 0x88, 0xA, 0x99, 0xD);
    FRAME_CELL(x0 + 0x11, y0 + 0xA, x0 + 0x11 + middleW, y0 + 0xA + middleH, 0x99, 0xA, 0x9C, 0xD);
    FRAME_CELL(x0 + 0x11 + middleW, y0 + 0xA, x0 + 0x11 + middleW + 0x11, y0 + 0xA + middleH, 0x9D, 0xA, 0xAE, 0xD);
    FRAME_CELL(x0, y0 + 0xA + middleH, x0 + 0x11, y0 + 0xA + middleH + 0xA, 0x88, 0xE, 0x99, 0x18);
    FRAME_CELL(x0 + 0x11, y0 + 0xA + middleH, x0 + 0x11 + middleW, y0 + 0xA + middleH + 0xA, 0x99, 0xE, 0x9C, 0x18);
    FRAME_CELL(x0 + 0x11 + middleW, y0 + 0xA + middleH, x0 + 0x11 + middleW + 0x11, y0 + 0xA + middleH + 0xA, 0x9D, 0xE, 0xAE, 0x18);
    return g_TOPktCursor;
}

/* The same with a frame from the sheet of the battle menu */
void *TOAdpWindowFrameSheet3F00(void *list, int x0, int y0, int x1, int y1)
{
    int middleW;
    int middleH;

    g_TOPktCursor = list;
    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(6, 0, 0, 0, 0, 1);
    GIF_CUR()->ul64[1] = GIF_REG_AD;
    GIF_NEXT();
    TOGsTEXFLUSH();
    GIF_AD(SCE_GS_SET_SCISSOR(0, MENU_SCREEN_W - 1, 0, MENU_SCREEN_H - 1), GS_REG_SCISSOR_1);
    GIF_AD(SCE_GS_SET_CLAMP(0, 0, 0, 0, 0, 0), GS_REG_CLAMP_1);
    GIF_AD(SCE_GS_SET_ALPHA(0, 1, 0, 1, 0x80), GS_REG_ALPHA_1);
    GIF_AD(SCE_GS_SET_TEST(1, 7, 0, 0, 0, 0, 0, 0), GS_REG_TEST_1);
    GIF_AD(SCE_GS_SET_TEX0(TO_VRAM_BTL_MENU, 4, SCE_GS_PSMT8, 8, 8, 1, 0, TO_CLUT_BTL_MENU, SCE_GS_PSMCT32, 0, 0, 2), GS_REG_TEX0_1);
    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(9, 1, 1, MENU_PRIM_SPRITE, 0, 5);
    GIF_CUR()->ul64[1] = 0x43431;
    GIF_NEXT();
    middleW = (x1 - x0) - (8 + 9);
    middleH = (y1 - y0) - (8 + 9);

    FRAME_CELL(x0, y0, x0 + 8, y0 + 8, 0x93, 0x98, 0x9B, 0xA0);
    FRAME_CELL(x0 + 8, y0, x0 + 8 + middleW, y0 + 8, 0x9B, 0x98, 0xA0, 0xA0);
    FRAME_CELL(x0 + 8 + middleW, y0, x0 + 8 + middleW + 9, y0 + 8, 0xA0, 0x98, 0xA9, 0xA0);
    FRAME_CELL(x0, y0 + 8, x0 + 8, y0 + 8 + middleH, 0x93, 0xA0, 0x9B, 0xA3);
    FRAME_CELL(x0 + 8, y0 + 8, x0 + 8 + middleW, y0 + 8 + middleH, 0x9B, 0xA0, 0xA0, 0xA3);
    FRAME_CELL(x0 + 8 + middleW, y0 + 8, x0 + 8 + middleW + 9, y0 + 8 + middleH, 0xA0, 0xA0, 0xA9, 0xA3);
    FRAME_CELL(x0, y0 + 8 + middleH, x0 + 8, y0 + 8 + middleH + 9, 0x93, 0xA3, 0x9B, 0xAC);
    FRAME_CELL(x0 + 8, y0 + 8 + middleH, x0 + 8 + middleW, y0 + 8 + middleH + 9, 0x9B, 0xA3, 0xA0, 0xAC);
    FRAME_CELL(x0 + 8 + middleW, y0 + 8 + middleH, x0 + 8 + middleW + 9, y0 + 8 + middleH + 9, 0xA0, 0xA3, 0xA9, 0xAC);
    return g_TOPktCursor;
}

extern TOGlyphInfo g_TOGlyphInfo;
extern TextItem g_TOTextItem;

void *TOAddPktMesFontLChar(void *list, u8 *text, int x, int y)
{
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    TextItem *item;

    memset(glyph, 0, sizeof(*glyph));
    memset(&g_TOTextItem, 0, sizeof(g_TOTextItem));
    g_TOPktCursor = list;
    item = &g_TOTextItem;
    item->box.x0 = x;
    item->box.y0 = y;
    item->col.c[0] = 0x80;
    item->col.c[1] = 0x80;
    item->col.c[2] = 0x80;
    item->col.c[3] = 0x80;
    item->clut = 0;
    item->fontMode = FONT_MODE_SHADOW;
    TOGetFontInfo(text, glyph);
    messageAddChar(item, glyph);
    return g_TOPktCursor;
}

void *TOAddPktMesFontL(void *list, u8 *text, int x, int y)
{
    return TOAddPktMesFontLRGBA(list, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktMesFontLStyle(void *list, void *text, int x, int y, int clut)
{
    return TOAddPktMesFontLRGBA(list, text, x, y, clut, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktMesFontLStyleAlpha(void *list, u8 *text, int x, int y, int clut, int alpha)
{
    return TOAddPktMesFontLRGBA(list, text, x, y, clut, 0x80, 0x80, 0x80, alpha);
}

void *TOAddPktMesFontLRGBA(void *list, u8 *text, int x, int y, int clut, int r, int g, int b, int a)
{
    int rx = x;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    TextItem *item = &g_TOTextItem;

    memset(glyph, 0, sizeof(*glyph));
    memset(item, 0, sizeof(*item));
    g_TOPktCursor = list;
    messageItemInit(item, rx, y, r, g, b, a, FONT_MODE_SHADOW, clut);
    while (*text != 0) {
        switch (TOGetGroup(*text)) {
        case MESSAGE_GROUP_CHARACTER:
            TOGetFontInfo(text, glyph);
            messageAddChar(item, glyph);
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*text == MESSAGE_COLOR) {
                messageSetColor(item, text);
            }
            if (*text == MESSAGE_BUTTON) {
                list = TOAdpButtonIcon(g_TOPktCursor, text[1], item->box.x0, item->box.y0);
                g_TOPktCursor = list;
                item->box.x0 += BUTTON_ICON_STEP;
            }
            break;
        }
        text = TOSkipCode(text);
    }
    return g_TOPktCursor;
}

void *TOAddPktMesFontLKey(void *list, int id, u8 *text, int x, int y)
{
    return TOAddPktMesFontLKeyRGBA(list, id, text, x, y, 0, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktMesFontLKeyStyle(void *list, int id, u8 *text, int x, int y, int clut)
{
    return TOAddPktMesFontLKeyRGBA(list, id, text, x, y, clut, 0x80, 0x80, 0x80, 0x80);
}

void *TOAddPktMesFontLKeyStyleAlpha(void *list, int id, u8 *text, int x, int y, int clut, int alpha)
{
    return TOAddPktMesFontLKeyRGBA(list, id, text, x, y, clut, 0x80, 0x80, 0x80, alpha);
}

void *TOAddPktChangeMacro(int id, u8 *text, TextItem *item);

void *TOAddPktMesFontLKeyRGBA(void *list, int id, u8 *text, int x, int y, int clut, int r, int g, int b, int a)
{
    TextItem *item = &g_TOTextItem;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;

    memset(glyph, 0, sizeof(*glyph));
    memset(item, 0, sizeof(*item));
    g_TOPktCursor = list;
    messageItemInit(item, x, y, r, g, b, a, FONT_MODE_SHADOW, clut);
    while (*text != 0) {
        switch (TOGetGroup(*text)) {
        case MESSAGE_GROUP_CHARACTER:
            TOGetFontInfo(text, glyph);
            messageAddChar(item, glyph);
            break;
        case MESSAGE_GROUP_BREAK:
            item->box.x0 = x;
            item->box.y0 += MESSAGE_LINE_H;
            break;
        case MESSAGE_GROUP_CONTROL:
            if (*text == MESSAGE_INPUT && (text[1] >= MESSAGE_INPUT_DIGITS && text[1] < MESSAGE_INPUT_DIGITS + MESSAGE_INPUT_DIGITS_MAX)) {
                TOAddPktChangeMacro(id, text, item);
                break;
            }
            if (*text == MESSAGE_COLOR) {
                messageSetColor(item, text);
            } else if (*text == MESSAGE_BUTTON) {
                g_TOPktCursor = TOAdpButtonIcon(g_TOPktCursor, text[1], item->box.x0, item->box.y0);
                item->box.x0 += BUTTON_ICON_STEP;
            }
            break;
        case MESSAGE_GROUP_MACRO:
            TOAddPktChangeMacro(id, text, item);
            break;
        }
        text = TOSkipCode(text);
    }
    return g_TOPktCursor;
}

/* Draws the text that a macro code stands for. It can contain macros itself. */
void *TOAddPktChangeMacro(int id, u8 *text, TextItem *item)
{
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    u8 code;

    memset(glyph, 0, sizeof(*glyph));
    text = TOGetChangeMacroAddress(id, text);
    if (text == 0) {
        return g_TOPktCursor;
    }
    while ((code = *text) != 0) {
        if (code == MESSAGE_POSITION) {
            if (text[1] >= MESSAGE_POSITION_FURTHER && text[1] < MESSAGE_POSITION_FURTHER_END) { /* up to 15 pixels further */
                item->box.x0 += text[1] - MESSAGE_POSITION_FURTHER;
            }
            text = TOSkipCode(text);
        } else if (code >= MESSAGE_MACRO_COMMAND && code < MESSAGE_MACRO_KEY_ITEM) {
            TOAddPktChangeMacro(id, text, item);
            text = TOSkipCode(text);
        } else {
            /* TOGetFontInfo returns the same address for a code below MESSAGE_SHEET_MENU (a new line, a color,
             * MESSAGE_MACRO_KEY_ITEM). With one of them in the text this loop would never end. No text of the disc does this
             * (English texts). */
            text = TOGetFontInfo(text, glyph);
            if (item->fontMode == FONT_MODE_EDGE) {
                messageAddEdgedChar(item, glyph);
            } else {
                messageAddChar(item, glyph);
            }
        }
    }
    return g_TOPktCursor;
}

void *TOAdpStrFontS(void *list, u8 *text, int x, int y, int clut)
{
    TextItem *item = &g_TOTextItem;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;

    memset(glyph, 0, sizeof(*glyph));
    memset(item, 0, sizeof(*item));
    g_TOPktCursor = list;
    messageItemInit(item, x, y, 0x80, 0x80, 0x80, 0x80, FONT_MODE_SHADOW, clut);
    for (; *text; text = TOSkipCode(text)) {
        TOFontGlyphSprite(text, glyph);
        TOGlyphAdvance(item, glyph);
    }
    return g_TOPktCursor;
}

void *TOAdpNumStrFontS(void *list, const char *text, int x, int y, int clut)
{
    char buf[64];

    TONumberFontString(text, buf);
    return TOAdpStrFontS(list, buf, x, y, clut);
}

void *TOAdpValueFontS(void *list, int value, int x, int y, int clut)
{
    char buf[32];
    u8 *digit;
    TextItem *item;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    memset(glyph, 0, sizeof(*glyph));
    memset(&g_TOTextItem, 0, sizeof(g_TOTextItem));
    g_TOPktCursor = list;
    sprintf(buf, g_TOFmtDecimal, value);
    item = &g_TOTextItem;
    messageItemInit(item, x, y, 0x80, 0x80, 0x80, 0x80, FONT_MODE_SHADOW, clut);
    for (digit = (u8 *)buf; *digit; digit = TOSkipCode(digit)) {
        TOFontGlyphSprite(digit, glyph);
        TOGlyphAdvance(item, glyph);
    }
    return g_TOPktCursor;
}

void *TOAdpValueFontSRight(void *list, int value, int x, int y, int clut)
{
    char buf[32];
    u8 *digit;
    TextItem *item;
    TOGlyphInfo *glyph = &g_TOGlyphInfo;
    memset(glyph, 0, sizeof(*glyph));
    memset(&g_TOTextItem, 0, sizeof(g_TOTextItem));
    g_TOPktCursor = list;
    sprintf(buf, g_TOFmtDecimal, value);
    x -= strlen(buf) * FONT_S_DIGIT_STEP;
    item = &g_TOTextItem;
    messageItemInit(item, x, y, 0x80, 0x80, 0x80, 0x80, FONT_MODE_SHADOW, clut);
    for (digit = (u8 *)buf; *digit; digit = TOSkipCode(digit)) {
        TOFontGlyphSprite(digit, glyph);
        TOGlyphAdvance(item, glyph);
    }
    return g_TOPktCursor;
}

void *TOAdpValueFontLRight(void *list, int value, int x, int y, int clut)
{
    char buf[32];

    sprintf(buf, g_TOFmtDecimal, value);
    return TOAddPktMesFontLStyle(list, buf, x - strlen(buf) * FONT_L_DIGIT_W_JAPANESE, y, clut);
}
