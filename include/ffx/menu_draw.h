#ifndef FFX_MENU_DRAW_H
#define FFX_MENU_DRAW_H

/* Plates, cursors and frames of menu lists, and functions of menu that draw them. */

#include "ffx/types.h"

/* Plates behind a row of a list, TOAdpShapeByKind and TOMkpShapeByKind: a color pair, named after its key in the scene
 * data (col_bsoplt, col_bitemplt, col_babplt, col_lmtplt), and a line under the row, which can have a spot
 * for a number at its end (MENU_SHAPE_ROW_LINE_...). */
enum {
    MENU_ROW_EQUIP = 0, /* also key items, and the aeons in the ability list (TK_ROW_SUMMON) */
    MENU_ROW_ITEM = 8,
    MENU_ROW_ABILITY = 16,
    MENU_ROW_LIMIT = 24
};
enum {
    MENU_ROW_NO_LINE = 0,
    MENU_ROW_LINE = 1,
    MENU_ROW_LINE_COUNT = 2, /* rows with a number of items or MP, and the aeons */
    MENU_ROW_LINE_VALUE = 3
};
/* The shapes of the plate: left end and bar */
enum { MENU_SHAPE_ROW_PLATE = 0xDA, MENU_SHAPE_ROW_PLATE_BAR = 0xDB };

/* The shapes of the cursors, in sheet A. Which way they point follows from the limits in TOMakePktShapeCursor. */
enum { SHAPE_CURSOR_RIGHT = 8, SHAPE_CURSOR_LEFT = 9, SHAPE_CURSOR_ARROW = 0x2D };

/* Size of a cursor on the screen. CURSOR_U is the place in sheet A that TOAdpCursorFlip draws; none of the three shapes
 * lies there. */
enum { CURSOR_U = 0x40, CURSOR_W = 0x22, CURSOR_H = 0x12, CURSOR_HALF_H = 9 };

/* The picture at the origin of the battle menu sheet. It is also drawn as a bar: its two ends and between them its
 * middle, stretched. A second bar of the same size lies below it. */
enum { BTL_PICTURE_W = 0xB2, BTL_PICTURE_H = 0x41 };
enum { BTL_BAR_LEFT_W = 0x55, BTL_BAR_MIDDLE_W = 6, BTL_BAR_RIGHT_W = 0x57, BTL_BAR_2_V = 0x42 };

/* One part of a frame or bar: its corners on the screen, then those in the texture */
#define FRAME_CELL_RGBA(x0, y0, x1, y1, u0, v0, u1, v1, r, g, b, a) \
    { \
        TOGsWords4(r, g, b, a); \
        TOGsXY2(u0, v0); \
        TOGsXYZ2Offset(x0, y0); \
        TOGsXY2(u1, v1); \
        TOGsXYZ2Offset(x1, y1); \
    }
#define FRAME_CELL(x0, y0, x1, y1, u0, v0, u1, v1) FRAME_CELL_RGBA(x0, y0, x1, y1, u0, v0, u1, v1, 0x80, 0x80, 0x80, 0x80)

/* Large message font: the width of a digit in both sets of characters */
enum { FONT_L_DIGIT_W = 9, FONT_L_DIGIT_W_JAPANESE = 12 };

/* Each command returns the next free position in the display list. */
void *TOAdpMenuIconWeaponName2(void *list, SaveEquipment *it, int x, int y, int clut);
void *TOAddPktBaseMesFontRGBA(void *list, void *text, int x, int y, int clut, int r, int g, int b, int a);
void *TOAddPktBaseMesFontLClutRGBA(void *list, int id, void *text, int x, int y, int clut, int r, int g, int b, int a);
void *TOAdpShapeByKind(void *list, int x, int y, int kind);
void *TOAdpStrFontMCode(void *list, u8 *text, int x, int y, int clut, int r, int g, int b, int a);
void *TOAddPktMesFontLChar(void *list, u8 *text, int x, int y);
void *TOAddPktMesFontL(void *list, u8 *text, int x, int y);
void *TOAddPktMesFontLStyleAlpha(void *list, u8 *text, int x, int y, int clut, int alpha);
void *TOAddPktMesFontLKey(void *list, int id, u8 *text, int x, int y);
void *TOAdpValueFontS(void *list, int value, int x, int y, int clut);
void *TOAdpValueFontSRight(void *list, int value, int x, int y, int clut);
void *TOAdpValueFontLRight(void *list, int value, int x, int y, int clut);
void *TOAdpBarCapsDefault(void *list, int x, int y, int w);
void *TOAdpIconSpriteTriple(void *list, int x, int y);
void *TOAdpWindow1612Frame(void *list, int x, int y, int w, int h);
void *TOAdpThreePartBarH14(void *list, int x, int y, int w);
void *TOAddPktMenuWeaponNameIcon(void *list, int id, int x, int y, int clut);
void *TOAddPktMenuActionNameIcon(void *list, s32 id, s32 x, s32 y, s32 clut);
void *TOAddPktMenuItemNameIcon(void *list, s32 id, s32 x, s32 y, s32 clut);
void *TOAddPktMenuAbilityNameIcon(void *list, s32 id, s32 x, s32 y, s32 clut);
void *TOAddPktMenuKeyItemNameIcon(void *list, s32 id, s32 x, s32 y, s32 clut);
void *TOAdpThreePartBarH18(void *list, int x, int y, int w);
void *TOAdpWindowFrame(void *list, int x, int y, int w, int h, u32 leftColor, u32 rightColor);
void *TOAdpShapePair(void *list, int leftId, int rightId, int x, int y, int w, u32 leftColor, u32 rightColor);
void *TOAdpShapeLeftRight(void *list, int leftId, int rightId, int x, int y, int w, u32 leftColor, u32 rightColor);
void *TOMenuDrawChrHpMpPlate(void *list, int chr, int x, int y, int clut);
void *TOMenuDrawChrNamePlate(void *list, int chr, int x, int y, int clut);
void *TOAddPktSheetCellPlate(void *list, int cell, int x, int y);

#endif
