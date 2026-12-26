/* tu_220 0x1f4818-0x1f5060: low; unk_1F4818 (config/tu_map.tsv) */
/* Draws the plate behind one row of a menu list: a left end, a bar that fills the width, and for some kinds a line
 * under it. A kind number chooses one of four color pairs and the line. One set of functions adds to a given
 * packet, for the lists of the main menu and the shops (through tk_226BF0.c); the other adds to the common menu
 * packet, for the item, weapon and ability lists of the battle result screen (tk_220F30.c). */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_panel.h"
#include "ffx/menu_track.h"
#include "ffx/menu_layout.h"

enum {
    ROW_PLATE_W = 0xD1,
    ROW_LINE_X = 0x61
};

#define ROW_LINE_COLOR 0x80000000 /* black */

/* The plate alone. The next three functions put a line under it. */
void *TOAdpShapeDaDb(void *list, int x, int y, int w, int color0, int color1)
{
    MenuShapePart *part;

    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE, x, y, 0, 0, color0, color0);
    part = TOGetWindowLayoutBank0(MENU_SHAPE_ROW_PLATE - MENU_SHAPE_SHEET_A2)->parts;
    return TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE_BAR, x + part->w, y, w - part->w, 0, color0, color1);
}

void *TOAdpShapeDaDbIconD7(void *list, int x, int y, int w, int color0, int color1)
{
    MenuShapePart *part;
    int lineColor;

    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE, x, y, 0, 0, color0, color0);
    part = TOGetWindowLayoutBank0(MENU_SHAPE_ROW_PLATE - MENU_SHAPE_SHEET_A2)->parts;
    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE_BAR, x + part->w, y, w - part->w, 0, color0, color1);
    lineColor = ROW_LINE_COLOR;
    return TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_LINE_A2, x + ROW_LINE_X, y, 0, 0, lineColor, lineColor);
}

void *TOAdpShapeDaDbIcon10b(void *list, int x, int y, int w, int color0, int color1)
{
    MenuShapePart *part;
    int lineColor;

    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE, x, y, 0, 0, color0, color0);
    part = TOGetWindowLayoutBank0(MENU_SHAPE_ROW_PLATE - MENU_SHAPE_SHEET_A2)->parts;
    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE_BAR, x + part->w, y, w - part->w, 0, color0, color1);
    lineColor = ROW_LINE_COLOR;
    return TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_LINE_COUNT_A2, x + ROW_LINE_X, y, 0, 0, lineColor, lineColor);
}

void *TOAdpShapeDaDbIcon10a(void *list, int x, int y, int w, int color0, int color1)
{
    MenuShapePart *part;
    int lineColor;

    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE, x, y, 0, 0, color0, color0);
    part = TOGetWindowLayoutBank0(MENU_SHAPE_ROW_PLATE - MENU_SHAPE_SHEET_A2)->parts;
    list = TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_PLATE_BAR, x + part->w, y, w - part->w, 0, color0, color1);
    lineColor = ROW_LINE_COLOR;
    return TOAdpEasyShapeXYWHC2(list, MENU_SHAPE_ROW_LINE_VALUE_A2, x + ROW_LINE_X, y, 0, 0, lineColor, lineColor);
}

void TOMkpShapeDaDb(int x, int y, int color0, int color1)
{
    g_TOPktCursor = TOAdpShapeDaDb(g_TOPktCursor, x, y, ROW_PLATE_W, color0, color1);
    TOCtrlPkt();
}

void TOMkpShapeDaDbIconD7(int x, int y, int color0, int color1)
{
    g_TOPktCursor = TOAdpShapeDaDbIconD7(g_TOPktCursor, x, y, ROW_PLATE_W, color0, color1);
    TOCtrlPkt();
}

void TOMkpShapeDaDbIcon10b(int x, int y, int color0, int color1)
{
    g_TOPktCursor = TOAdpShapeDaDbIcon10b(g_TOPktCursor, x, y, ROW_PLATE_W, color0, color1);
    TOCtrlPkt();
}

void TOMkpShapeDaDbIcon10a(int x, int y, int color0, int color1)
{
    g_TOPktCursor = TOAdpShapeDaDbIcon10a(g_TOPktCursor, x, y, ROW_PLATE_W, color0, color1);
    TOCtrlPkt();
}

/* kind: MENU_ROW_..., with MENU_ROW_LINE... added */
void *TOAdpShapeByKind(void *list, int x, int y, int kind)
{
    switch (kind) {
    case MENU_ROW_EQUIP:
        list = TOAdpShapeDaDb(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_EQUIP + MENU_ROW_LINE:
        list = TOAdpShapeDaDbIconD7(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_EQUIP + MENU_ROW_LINE_COUNT:
        list = TOAdpShapeDaDbIcon10b(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_EQUIP + MENU_ROW_LINE_VALUE:
        list = TOAdpShapeDaDbIcon10a(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_ITEM:
        list = TOAdpShapeDaDb(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ITEM + MENU_ROW_LINE:
        list = TOAdpShapeDaDbIconD7(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ITEM + MENU_ROW_LINE_COUNT:
        list = TOAdpShapeDaDbIcon10b(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ITEM + MENU_ROW_LINE_VALUE:
        list = TOAdpShapeDaDbIcon10a(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ABILITY:
        list = TOAdpShapeDaDb(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_ABILITY + MENU_ROW_LINE:
        list = TOAdpShapeDaDbIconD7(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_ABILITY + MENU_ROW_LINE_COUNT:
        list = TOAdpShapeDaDbIcon10b(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_ABILITY + MENU_ROW_LINE_VALUE:
        list = TOAdpShapeDaDbIcon10a(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_LIMIT:
        list = TOAdpShapeDaDb(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    case MENU_ROW_LIMIT + MENU_ROW_LINE:
        list = TOAdpShapeDaDbIconD7(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    case MENU_ROW_LIMIT + MENU_ROW_LINE_COUNT:
        list = TOAdpShapeDaDbIcon10b(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    case MENU_ROW_LIMIT + MENU_ROW_LINE_VALUE:
        list = TOAdpShapeDaDbIcon10a(list, x, y, ROW_PLATE_W, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    }
    return list;
}

int TOMkpShapeByKind(int x, int y, int kind)
{
    switch (kind) {
    case MENU_ROW_EQUIP:
        TOMkpShapeDaDb(x, y, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_EQUIP + MENU_ROW_LINE:
        TOMkpShapeDaDbIconD7(x, y, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_EQUIP + MENU_ROW_LINE_COUNT:
        TOMkpShapeDaDbIcon10b(x, y, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_EQUIP + MENU_ROW_LINE_VALUE:
        TOMkpShapeDaDbIcon10a(x, y, g_TOSeqShapeKindGroup0ColorA, g_TOSeqShapeKindGroup0ColorB);
        break;
    case MENU_ROW_ITEM:
        TOMkpShapeDaDb(x, y, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ITEM + MENU_ROW_LINE:
        TOMkpShapeDaDbIconD7(x, y, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ITEM + MENU_ROW_LINE_COUNT:
        TOMkpShapeDaDbIcon10b(x, y, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ITEM + MENU_ROW_LINE_VALUE:
        TOMkpShapeDaDbIcon10a(x, y, g_TOSeqShapeKindGroup1ColorA, g_TOSeqShapeKindGroup1ColorB);
        break;
    case MENU_ROW_ABILITY:
        TOMkpShapeDaDb(x, y, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_ABILITY + MENU_ROW_LINE:
        TOMkpShapeDaDbIconD7(x, y, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_ABILITY + MENU_ROW_LINE_COUNT:
        TOMkpShapeDaDbIcon10b(x, y, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_ABILITY + MENU_ROW_LINE_VALUE:
        TOMkpShapeDaDbIcon10a(x, y, g_TOSeqShapeKindGroup2ColorA, g_TOSeqShapeKindGroup2ColorB);
        break;
    case MENU_ROW_LIMIT:
        TOMkpShapeDaDb(x, y, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    case MENU_ROW_LIMIT + MENU_ROW_LINE:
        TOMkpShapeDaDbIconD7(x, y, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    case MENU_ROW_LIMIT + MENU_ROW_LINE_COUNT:
        TOMkpShapeDaDbIcon10b(x, y, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    case MENU_ROW_LIMIT + MENU_ROW_LINE_VALUE:
        TOMkpShapeDaDbIcon10a(x, y, g_TOSeqShapeKindGroup3ColorA, g_TOSeqShapeKindGroup3ColorB);
        break;
    }
    NO_RESULT;
}
