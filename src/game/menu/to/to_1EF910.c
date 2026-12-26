/* tu_217 0x1ef910-0x1f1eb8: low; ~TODrawKick (config/tu_map.tsv) */
/* Packet buffer of the 2D interface and its basic drawing. A caller sets and opens the buffer, the drawing functions
 * append GS packets, and closing and kicking sends them by DMA; a full buffer is sent early. On top of it are filled
 * and gradient boxes, scissor and frame settings, and the glyphs of the large message font with shadow, edge or
 * italic. Used by message windows, battle windows and menus. */
#include "common.h"
#include "ffx/menu_vram.h"
#include "ffx/gs_psm.h"
#include "ffx/dma_channel.h"
#include "ffx/menu_queue.h"
#include "ffx/battle_ui_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_layout.h"
#include "ffx/menu_screens.h"
#include "ffx/message_text.h"

void TOInitScreen(void)
{
    TOSetScreenWH(MENU_SCREEN_W, MENU_SCREEN_H);
    g_TODmaChannel = sceDmaGetChan(1);
}

void TOOpenPktbuff(void)
{
    g_TOPktCursor = g_TOPktBuf;
    GIF_CUR()->ul128 = 0;
    GIF_CUR()->ui32[0] = DMA_TAG_END(0);
    GIF_NEXT();
    GIF_CUR()->ul128 = 0;
    GIF_NEXT();
}

void TOClosePktbuff(void)
{
    u32 *buf = g_TOPktBuf;
    int qwc = ((char *)g_TOPktCursor - (char *)buf) >> 4;

    buf[0] |= qwc - 1;
    buf[7] = (qwc - 2) | 0x50000000; /* VIF code DIRECT */
}

void TODrawKick(void)
{
    /* The first two quadwords are the DMA tag and the VIF code. */
    if ((((char *)g_TOPktCursor - (char *)g_TOPktBuf) >> 4) >= 3) {
        FlushCache(0);
        sceGsSyncPath(0, 0);
        sceDmaSend(g_TODmaChannel, g_TOPktBuf);
        sceGsSyncPath(0, 0);
    }
}

void TOCtrlPkt(void)
{
    if (g_TOAddPktEnabled != 0) {
        if (!(g_TOPktCursor < (void *)g_TOPktBuffKickLimit)) {
            TOClosePktbuff();
            TODrawKick();
            EE_PROTO(int (*)(void), TOOpenPktbuff)(); /* DEBT(CAST): only the cast keeps this call from becoming a jump, not the type; the plain call is 3 instructions off */
        }
    }
}

void *TOGetPktAdrs(void)
{
    return g_TOPktCursor;
}

void *TOGetFreeBuffAdrs(void)
{
    return &g_TOFreeBuff;
}

void TOSetPktBuffAdrs(sptr base, s32 size, s32 kickLimit)
{
    g_TOPktBuf = (u32 *)base;
    g_TOPktBufEnd = base + size;
    g_TOPktBuffKickLimit = base + kickLimit;
}

void TOSetScreenWH(s16 w, s16 h)
{
    g_TOScreenWidth = w;
    g_TOScreenHeight = h;
}

void TOGetScreenWH(u16 *w, u16 *h)
{
    *w = g_TOScreenWidth;
    *h = g_TOScreenHeight;
}

void TOBtlInitGS(void)
{
    GIF_AD_TAG(6);
    TOGsTEXFLUSH();
    TOGsALPHA(0, 1, 0, 1, 0x80);
    TOGsTEST(1, 7, 0, 0, 0, 0, 0, 0);
    TOGsTEX0(TO_VRAM_FONT, 4, SCE_GS_PSMT8, 8, 9, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32, 0, 0, 1);
    TOGsTEX1(0, 0, 1, 1, 0, 0, 0);
    TOGsCLAMP(1, 1, 0, 0, 0, 0);
    TOCtrlPkt();
}

void TOMakePktSampleBlueWindowXY2(int x0, int y0, int x1, int y1)
{
    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, GS_PRIM_TRIANGLE_STRIP | GS_PRIM_GOURAUD | GS_PRIM_BLEND | GS_PRIM_UV, 0, 7);
    GIF_CUR()->ul64[1] = 0x441441E;
    GIF_NEXT();
    TOGsALPHA(0, 1, 0, 1, 0x80);
    TOGsWords4(0x10, 0x10, 0x70, 0x58);
    TOGsXYZ2Offset(x0, y0);
    TOGsXYZ2Offset(x1, y0);
    TOGsWords4(0x50, 0x50, 0x50, 0x60);
    TOGsXYZ2Offset(x0, y1);
    TOGsXYZ2Offset(x1, y1);
    TOCtrlPkt();
}

Quad32 *TOAdpBoxXY2RGBA(GsAdPacket *p, int x0, int y0, int x1, int y1, int r, int g, int b, int a)
{
    Quad32 *vertex;

    p->data = SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_BOX_UV, 0, 5);
    p->reg = 0x441EE;
    p = TOAdpALPHA(p + 1, 0, 1, 0, 1, 0x80);
    p = TOAdpTEST(p, 1, 7, 0, 0, 0, 0, 0, 0);
    vertex = TOAdpWords4((Quad32 *)p, r, g, b, a);
    vertex = TOAdpXYZ2Offset(vertex, x0, y0);
    return TOAdpXYZ2Offset(vertex, x1, y1);
}

/* Box in the color r, g, b, a, and one whose color changes from left to right */
#define DRAW_BOX(x0, y0, x1, y1, r, g, b, a) \
    { \
        GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_BOX_UV, 0, 5); \
        GIF_CUR()->ul64[1] = 0x441EE; \
        GIF_NEXT(); \
        TOGsALPHA(0, 1, 0, 1, 0x80); \
        TOGsTEST(1, 7, 0, 0, 0, 0, 0, 0); \
        TOGsWords4(r, g, b, a); \
        TOGsXYZ2Offset(x0, y0); \
        TOGsXYZ2Offset(x1, y1); \
        TOCtrlPkt(); \
    }

#define DRAW_BOX_TWO_COLORS(x0, y0, x1, y1, leftColor, rightColor) \
    { \
        GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, GS_PRIM_TRIANGLE_STRIP | GS_PRIM_GOURAUD | GS_PRIM_BLEND, 0, 10); \
        GIF_CUR()->ul64[1] = 0x41414141EEUL; \
        GIF_NEXT(); \
        TOGsALPHA(0, 1, 0, 1, 0x80); \
        TOGsTEST(1, 7, 0, 0, 0, 0, 0, 0); \
        TOGsDirectRGBA2(leftColor); \
        TOGsXYZ2Offset(x0, y0); \
        TOGsDirectRGBA2(rightColor); \
        TOGsXYZ2Offset(x1, y0); \
        TOGsDirectRGBA2(leftColor); \
        TOGsXYZ2Offset(x0, y1); \
        TOGsDirectRGBA2(rightColor); \
        TOGsXYZ2Offset(x1, y1); \
        TOCtrlPkt(); \
    }

void TOMakePktBoxXY2RGBA(int x0, int y0, int x1, int y1, int r, int g, int b, int a)
{
    DRAW_BOX(x0, y0, x1, y1, r, g, b, a);
}

void TOMakePktBoxXYWHRGBA(int x, int y, int w, int h, int r, int g, int b, int a)
{
    DRAW_BOX(x, y, x + w, y + h, r, g, b, a);
}

void TOMakePktDirectBoxXYWH(int x, int y, int w, int h, int r, int g, int b, int a)
{
    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, GS_PRIM_SPRITE, 0, 4);
    GIF_CUR()->ul64[1] = 0x441E;
    GIF_NEXT();
    TOGsTEST(1, 1, 0, 0, 0, 0, 0, 0);
    TOGsWords4(r, g, b, a);
    TOGsXYZ2Offset(x, y);
    TOGsXYZ2Offset(x + w, y + h);
    TOCtrlPkt();
}

void TODrawBoxXY2RGBA(int x0, int y0, int x1, int y1, int r, int g, int b, int a)
{
    DRAW_BOX(x0, y0, x1, y1, r, g, b, a);
}

void TODrawBoxXYWHRGBA(int x, int y, int w, int h, int r, int g, int b, int a)
{
    DRAW_BOX(x, y, x + w, y + h, r, g, b, a);
}

void TODrawBoxXYWHC2(int x, int y, int w, int h, u32 leftColor, u32 rightColor)
{
    DRAW_BOX_TWO_COLORS(x, y, x + w, y + h, leftColor, rightColor);
}

void TODrawBoxXY2C2(int x0, int y0, int x1, int y1, u32 leftColor, u32 rightColor)
{
    DRAW_BOX_TWO_COLORS(x0, y0, x1, y1, leftColor, rightColor);
}

void TODrawBoxXYWHC2FW(int x, int y, int w, int h, u32 leftColor, u32 fullColor, int maxw)
{
    int r0 = leftColor & 0xFF;
    int g0 = (leftColor >> 8) & 0xFF;
    int b0 = (leftColor >> 16) & 0xFF;
    int dr = (fullColor & 0xFF) - r0;
    int dg = ((fullColor >> 8) & 0xFF) - g0;
    int db = ((fullColor >> 16) & 0xFF) - b0;
    int r = dr * w / maxw + r0;
    int g = dg * w / maxw + g0;
    int b = db * w / maxw + b0;
    u32 rightColor;

    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, GS_PRIM_TRIANGLE_STRIP | GS_PRIM_GOURAUD | GS_PRIM_BLEND, 0, 10);
    GIF_CUR()->ul64[1] = 0x41414141EEUL;
    GIF_NEXT();
    TOGsALPHA(0, 1, 0, 1, 0x80);
    TOGsTEST(1, 7, 0, 0, 0, 0, 0, 0);
    TOGsDirectRGBA2(leftColor);
    TOGsXYZ2Offset(x, y);
    rightColor = (r | 0x80000000U);
    rightColor |= (b << 16) | (g << 8);
    TOGsDirectRGBA2(rightColor);
    TOGsXYZ2Offset(x + w, y);
    TOGsDirectRGBA2(leftColor);
    TOGsXYZ2Offset(x, y + h);
    TOGsDirectRGBA2(rightColor);
    TOGsXYZ2Offset(x + w, y + h);
    TOCtrlPkt();
}

void TOMakePktMovieFont1612Font(TextItem *, TOGlyphInfo *);
void TOMakePktMovieFont1612Edge(TextItem *, TOGlyphInfo *);

/* The font of messages during a movie: every character is drawn twice, the second time one line lower. */
void TOMakePktMovieFont1612(TextItem *item, TOGlyphInfo *glyph)
{
    TextItem lowerItem = *item;

    lowerItem.box.y0++;
    switch (item->fontMode) {
    case FONT_MODE_EDGE:
        TOMakePktMovieFont1612Edge(item, glyph);
        TOMakePktMovieFont1612Edge(&lowerItem, glyph);
        TOMakePktMovieFont1612Font(item, glyph);
        TOMakePktMovieFont1612Font(&lowerItem, glyph);
        item->box.x0 += glyph->width + FONT_EDGE_GAP;
        break;
    case FONT_MODE_ITALIC:
        TOMakePktFontLItalicEdge(item, glyph);
        TOMakePktFontLItalicEdge(&lowerItem, glyph);
        TOMakePktFontLItalicFont(item, glyph);
        TOMakePktFontLItalicFont(&lowerItem, glyph);
        item->box.x0 += glyph->width + FONT_EDGE_GAP;
        break;
    default:
        TOMakePktMovieFont1612Edge(item, glyph);
        TOMakePktMovieFont1612Edge(&lowerItem, glyph);
        TOMakePktMovieFont1612Font(item, glyph);
        TOMakePktMovieFont1612Font(&lowerItem, glyph);
        item->box.x0 += glyph->width + FONT_EDGE_GAP;
        break;
    }
}

/* The character itself, and its edge: copies around it. The second uses i of the function. */
enum { FONT_EDGE_COPIES = 10 };
#define DRAW_FONT_SPRITE(item, glyph) \
    { \
        TOGsXY2(glyph->u0, glyph->v0); \
        TOGsXYZOffset(item->box.x0, item->box.y0 + glyph->offsetY, 1); \
        TOGsXY2(glyph->u1, glyph->v1); \
        TOGsXYZ2Offset(item->box.x0 + glyph->width, item->box.y0 + glyph->offsetY + glyph->height); \
        TOCtrlPkt(); \
    }

#define DRAW_EDGE_SPRITES(item, glyph, offsets) \
    { \
        GIF_AD(SCE_GIF_SET_TAG(FONT_EDGE_COPIES, 1, 1, MENU_PRIM_SPRITE_GOURAUD, 0, 4), 0x4343UL); \
        for (i = 0; i < FONT_EDGE_COPIES; i++) { \
            TOGsXY2(glyph->u0, glyph->v0); \
            TOGsXYZ2Offset(item->box.x0 + offsets.xy[i][0], item->box.y0 + glyph->offsetY + offsets.xy[i][1]); \
            TOGsXY2(glyph->u1, glyph->v1); \
            TOGsXYZ2Offset(item->box.x0 + glyph->width + offsets.xy[i][0], \
                           item->box.y0 + glyph->offsetY + glyph->height + offsets.xy[i][1]); \
        } \
    }

void TOMakePktMovieFont1612Font(TextItem *item, TOGlyphInfo *glyph)
{
    int cbp = TO_CLUT_FONT;
    int pal;

    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE, 0, 9), 0x00043431EEEEUL);
    pal = item->clut & 0xF;
    if (pal >= 8) {
        cbp = TO_CLUT_FONT_2;
        pal -= 8;
    }
    TOGsTEST(1, 7, 0, 0, 0, 0, 0, 0);
    TOGsALPHA(0, 1, 0, 1, 0x80);
    TOGsTEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, 0, 1);
    TOGsTEX0(glyph->tbp, 2, glyph->psm, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, pal * 2 + glyph->clut, 0);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], 0x60);
    DRAW_FONT_SPRITE(item, glyph);
}

typedef struct {
    s8 xy[FONT_EDGE_COPIES][2];
} GlyphEdgeOffsets;
extern GlyphEdgeOffsets g_TOMovieFontEdgeOffsets;
extern GlyphEdgeOffsets g_TOFontEdgeOffsets;
void TOGsXY2(int x, int y);
void TOGsXYFrac(int x, int xo, int y, int yo);
void TOGsXYZ2Offset(int x, int y);

void TOMakePktMovieFont1612Edge(TextItem *item, TOGlyphInfo *glyph)
{
    GlyphEdgeOffsets offsets = g_TOMovieFontEdgeOffsets;
    int i;

    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, GS_PRIM_POINT, 0, 5), 0x1EEEEUL);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 1), GS_REG_TEX0_1);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, glyph->psm, 7, 10, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32,
                           0, ((item->clut >> 4) << 1) + glyph->clut, 0), GS_REG_TEX0_1);
    TOGsALPHA(0, 1, 0, 1, 0x80);
    TOGsTEST(1, 7, 0, 0, 0, 0, 0, 0);
    TOGsWords4(0x80, 0x80, 0x80, 0x28);
    DRAW_EDGE_SPRITES(item, glyph, offsets);
    TOCtrlPkt();
}

void TOMakePktFont1612(TextItem *item, TOGlyphInfo *glyph)
{
    switch (item->fontMode) {
    case FONT_MODE_EDGE:
        TOMakePktFont1612Edge(item, glyph);
        TOMakePktFont1612Font(item, glyph);
        item->box.x0 += glyph->width + FONT_EDGE_GAP;
        break;
    case FONT_MODE_ITALIC:
        TOMakePktFontLItalicEdge(item, glyph);
        TOMakePktFontLItalicFont(item, glyph);
        item->box.x0 += glyph->width + FONT_EDGE_GAP;
        break;
    case FONT_MODE_SHADOW:
    default:
        TOMakePktFont1612Shadow(item, glyph);
        TOMakePktFont1612Font(item, glyph);
        item->box.x0 += glyph->width + FONT_SHADOW_GAP;
        break;
    }
}

void TOMakePktFont1612Font(TextItem *item, TOGlyphInfo *glyph)
{
    int cbp = TO_CLUT_FONT;
    int pal;

    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE, 0, 7);
    GIF_CUR()->ul64[1] = 0x43431EE;
    GIF_NEXT();
    pal = item->clut & 0xF;
    if (pal >= 8) {
        cbp = TO_CLUT_FONT_2;
        pal -= 8;
    }
    TOGsTEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, 0, 1);
    TOGsTEX0(glyph->tbp, 2, glyph->psm, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, pal * 2 + glyph->clut, 0);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    DRAW_FONT_SPRITE(item, glyph);
}

/* The functions with _ draw the same, but _TOMakePktFont1612Shadow sets the GS registers itself, and it and
 * _TOMakePktFont1612Edge do not check if the buffer is full. */
void _TOMakePktFont1612Font(TextItem *item, TOGlyphInfo *glyph)
{
    int cbp = TO_CLUT_FONT;
    int pal;

    GIF_CUR()->ul64[0] = SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE, 0, 7);
    GIF_CUR()->ul64[1] = 0x43431EE;
    GIF_NEXT();
    pal = item->clut & 0xF;
    if (pal >= 8) {
        cbp = TO_CLUT_FONT_2;
        pal -= 8;
    }
    TOGsTEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, 0, 1);
    TOGsTEX0(glyph->tbp, 2, glyph->psm, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, pal * 2 + glyph->clut, 0);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    DRAW_FONT_SPRITE(item, glyph);
}

void TOMakePktFont1612Shadow(TextItem *item, TOGlyphInfo *glyph)
{
    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE, 0, 7), 0x043431EEUL);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 2), GS_REG_TEX0_1);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, glyph->psm, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32,
                           0, ((item->clut >> 4) << 1) + glyph->clut, 0), GS_REG_TEX0_1);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    GIF_CUR()->ui32[0] = (glyph->u0 << 4) + 8;
    GIF_CUR()->ui32[1] = (glyph->v0 << 4) + 8;
    GIF_NEXT();
    TOGsXYZOffset(item->box.x0 + 2, item->box.y0 + glyph->offsetY + 2, 1);
    GIF_CUR()->ui32[0] = (glyph->u1 << 4) + 8;
    GIF_CUR()->ui32[1] = (glyph->v1 << 4) + 8;
    GIF_NEXT();
    TOGsXYZ2Offset(item->box.x0 + glyph->width + 2, item->box.y0 + glyph->offsetY + glyph->height + 2);
    TOCtrlPkt();
}

void _TOMakePktFont1612Shadow(TextItem *item, TOGlyphInfo *glyph)
{
    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE_GOURAUD, 0, 10), 0x43431EEEEEUL);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 2), GS_REG_TEX0_1);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, glyph->psm, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32,
                           0, ((item->clut >> 4) << 1) + glyph->clut, 0), GS_REG_TEX0_1);
    TOGsALPHA(0, 1, 0, 1, 0x80);
    TOGsTEST(1, 7, 0, 0, 0, 0, 0, 1);
    TOGsTEX1(0, 0, 1, 0, 0, 0, 0);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    GIF_CUR()->ui32[0] = (glyph->u0 << 4) + 8;
    GIF_CUR()->ui32[1] = (glyph->v0 << 4) + 8;
    GIF_NEXT();
    TOGsXYZOffset(item->box.x0 + 2, item->box.y0 + glyph->offsetY + 2, 1);
    GIF_CUR()->ui32[0] = (glyph->u1 << 4) + 8;
    GIF_CUR()->ui32[1] = (glyph->v1 << 4) + 8;
    GIF_NEXT();
    TOGsXYZ2Offset(item->box.x0 + glyph->width + 2, item->box.y0 + glyph->offsetY + glyph->height + 2);
}

void TOMakePktFont1612Edge(TextItem *item, TOGlyphInfo *glyph)
{
    GlyphEdgeOffsets offsets = g_TOFontEdgeOffsets;
    int i;

    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE_GOURAUD, 0, 3), 0x01EEUL);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 1), GS_REG_TEX0_1);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, glyph->psm, 7, 10, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32,
                           0, ((item->clut >> 4) << 1) + glyph->clut, 0), GS_REG_TEX0_1);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    DRAW_EDGE_SPRITES(item, glyph, offsets);
    TOCtrlPkt();
}

void _TOMakePktFont1612Edge(TextItem *item, TOGlyphInfo *glyph)
{
    GlyphEdgeOffsets offsets = g_TOFontEdgeOffsets;
    int i;

    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE_GOURAUD, 0, 3), 0x01EEUL);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 1), GS_REG_TEX0_1);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, glyph->psm, 7, 10, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32,
                           0, ((item->clut >> 4) << 1) + glyph->clut, 0), GS_REG_TEX0_1);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    DRAW_EDGE_SPRITES(item, glyph, offsets);
}

void TOMakePktFontLItalicFont(TextItem *item, TOGlyphInfo *glyph)
{
    int cbp = TO_CLUT_FONT;
    int pal;

    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, GS_PRIM_TRIANGLE_STRIP | GS_PRIM_TEXTURED | GS_PRIM_BLEND | GS_PRIM_UV, 0, 11), 0x0434343431EEUL);
    pal = item->clut & 0xF;
    if (pal >= 8) {
        cbp = TO_CLUT_FONT_2;
        pal -= 8;
    }
    TOGsTEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, 0, 1);
    TOGsTEX0(glyph->tbp, 2, glyph->psm, 7, 0xA, 1, 0, cbp, SCE_GS_PSMCT32, 0, pal * 2 + glyph->clut, 0);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    TOGsXYFrac(glyph->u0, 8, glyph->v0, 8);
    TOGsXYZOffset(item->box.x0 + FONT_ITALIC_LEAN, item->box.y0 + glyph->offsetY, 1);
    TOGsXYFrac(glyph->u1, -4, glyph->v0, 8);
    TOGsXYZOffset(item->box.x0 + glyph->width + FONT_ITALIC_LEAN, item->box.y0 + glyph->offsetY, 1);
    TOGsXYFrac(glyph->u0, 8, glyph->v1, 8);
    TOGsXYZOffset(item->box.x0, item->box.y0 + glyph->offsetY + glyph->height, 1);
    TOGsXYFrac(glyph->u1, -4, glyph->v1, 8);
    TOGsXYZOffset(item->box.x0 + glyph->width, item->box.y0 + glyph->offsetY + glyph->height, 1);
    TOCtrlPkt();
}

void TOMakePktFontLItalicEdge(TextItem *item, TOGlyphInfo *glyph)
{
    GlyphEdgeOffsets offsets = g_TOFontEdgeOffsets;
    int i;

    GIF_AD(SCE_GIF_SET_TAG(1, 1, 1, MENU_PRIM_SPRITE_GOURAUD, 0, 3), 0x01EEUL);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, SCE_GS_PSMT8, 7, 10, 1, 0, TO_CLUT_FONT_2, SCE_GS_PSMCT32, 0, 0, 1), GS_REG_TEX0_1);
    GIF_AD(SCE_GS_SET_TEX0(glyph->tbp, 2, glyph->psm, 7, 10, 1, 0, TO_CLUT_FONT, SCE_GS_PSMCT32,
                           0, ((item->clut >> 4) << 1) + glyph->clut, 0), GS_REG_TEX0_1);
    TOGsWords4(item->col.c[0], item->col.c[1], item->col.c[2], item->col.c[3]);
    GIF_AD(SCE_GIF_SET_TAG(FONT_EDGE_COPIES, 1, 1, MENU_PRIM_QUAD, 0, 8), 0x43434343UL);
    for (i = 0; i < FONT_EDGE_COPIES; i++) {
        TOGsXYFrac(glyph->u0, 8, glyph->v0, 8);
        TOGsXYZ2Offset(item->box.x0 + offsets.xy[i][0] + FONT_ITALIC_LEAN, item->box.y0 + glyph->offsetY + offsets.xy[i][1]);
        TOGsXYFrac(glyph->u1, -4, glyph->v0, 8);
        TOGsXYZ2Offset(item->box.x0 + glyph->width + offsets.xy[i][0] + FONT_ITALIC_LEAN, item->box.y0 + glyph->offsetY + offsets.xy[i][1]);
        TOGsXYFrac(glyph->u0, 8, glyph->v1, 8);
        TOGsXYZ2Offset(item->box.x0 + offsets.xy[i][0], item->box.y0 + glyph->offsetY + glyph->height + offsets.xy[i][1]);
        TOGsXYFrac(glyph->u1, -4, glyph->v1, 8);
        TOGsXYZ2Offset(item->box.x0 + glyph->width + offsets.xy[i][0], item->box.y0 + glyph->offsetY + glyph->height + offsets.xy[i][1]);
    }
    TOCtrlPkt();
}

void TOMakePktScissor(int x0, int y0, int x1, int y1)
{
    GIF_AD_TAG(1);
    GIF_CUR()->ul64[0] = SCE_GS_SET_SCISSOR(x0, x1, y0, y1);
    GIF_CUR()->ul64[1] = GS_REG_SCISSOR_1;
    GIF_NEXT();
}

void TODrawScissorXY2(int x0, int y0, int x1, int y1)
{
    GIF_AD_TAG(1);
    GIF_CUR()->ul64[0] = SCE_GS_SET_SCISSOR(x0, x1, y0, y1);
    GIF_CUR()->ul64[1] = GS_REG_SCISSOR_1;
    GIF_NEXT();
}

void TODrawScissorXYWH(int x, int y, int w, int h)
{
    GIF_AD_TAG(1);
    GIF_CUR()->ul64[0] = SCE_GS_SET_SCISSOR(x, x + w, y, y + h);
    GIF_CUR()->ul64[1] = GS_REG_SCISSOR_1;
    GIF_NEXT();
}

void TOMakePktFrame(int fbp, int fbw, int psm, int fbmsk)
{
    GIF_AD_TAG(1);
    GIF_CUR()->ul64[0] = SCE_GS_SET_FRAME(fbp, fbw, psm, fbmsk);
    GIF_CUR()->ul64[1] = GS_REG_FRAME_1;
    GIF_NEXT();
}

void TOMakePktXYOffset(int x, int y)
{
    GIF_AD_TAG(1);
    GIF_CUR()->ul64[0] = ((u64)y << 32) | x;
    GIF_CUR()->ul64[1] = GS_REG_XYOFFSET_1;
    GIF_NEXT();
}
