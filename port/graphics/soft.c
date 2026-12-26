/* The software renderer: slow, and the reference. Draws every pixel with the rules of gs_pixel.h. */
#include "gs.h"
#include <stdlib.h>
#include <string.h>

static const GsState *s_State;
static const GsPrim *s_Prim;
static const u32 *s_Palette;
static const u32 *s_Texels;
static u32 *s_Copy;            /* of the memory, for primitives that read what they draw to */

#define FN static inline __attribute__((unused))
#define S (*s_State)
#define P (*s_Prim)
#define MEMORY(i) gsMemory[i]
#define TEXEL(i) s_Texels[i]
#define PALETTE(i) s_Palette[i]
#include "gs_pixel.h"

static const char *softOpen(void)
{
    if (!s_Copy) {
        s_Copy = malloc(GS_WORDS * sizeof(u32));
    }
    return s_Copy ? 0 : "no memory";
}

static void softClose(void)
{
}

static void drawOne(void)
{
    const GsState *s = s_State;
    const GsPrim *p = s_Prim;
    int frame16 = (s->fpsm & 7) == 2, z16 = (s->zpsm & 7) == 2, x, y;

    for (y = p->y0; y < p->y1; y++) {
        for (x = p->x0; x < p->x1; x++) {
            u32 fa, za, *fw, *zw;
            GsPixel old, new;

            if (!(s->flags & (GS_AA_TRIANGLE | GS_AA_LINE)) && ((p->e0 + p->e0x * (x - p->x0) + p->e0y * (y - p->y0)) < 0 || (p->e1 + p->e1x * (x - p->x0) + p->e1y * (y - p->y0)) < 0 ||
                (p->e2 + p->e2x * (x - p->x0) + p->e2y * (y - p->y0)) < 0)) {
                continue;
            }
            fa = gsAddress(s->fpsm, s->fbp, s->fbw, (u32)x, (u32)y);
            za = gsAddress(s->zpsm, s->zbp, s->fbw, (u32)x, (u32)y);
            fw = &gsMemory[fa >> 3];
            zw = &gsMemory[za >> 3];
            old.color = frame16 ? *fw >> (fa & 7) * 4 & 0xFFFF : *fw;
            old.z = z16 ? *zw >> (za & 7) * 4 & 0xFFFF : *zw;
            new = gsDraw(old, x, y);
            if (new.color != old.color) {
                *fw = frame16 ? (*fw & ~(0xFFFFu << (fa & 7) * 4)) | new.color << (fa & 7) * 4 : new.color;
            }
            if (new.z != old.z) {
                *zw = z16 ? (*zw & ~(0xFFFFu << (za & 7) * 4)) | new.z << (za & 7) * 4 : new.z;
            }
        }
    }
}

static void softDraw(const GsState *states, u32 stateCount, const u32 (*palettes)[256], u32 paletteCount, const GsPrim *prims, u32 count)
{
    u32 i;

    (void)stateCount, (void)paletteCount;
    for (i = 0; i < count; i++) {
        s_Prim = &prims[i];
        s_State = &states[s_Prim->state];
        s_Palette = palettes[s_Prim->palette];
        s_Texels = gsMemory;
        if (s_State->flags & GS_FEEDBACK) {
            memcpy(s_Copy, gsMemory, GS_WORDS * sizeof(u32));
            s_Texels = s_Copy;
        }
        drawOne();
    }
}

static void softWritten(const FfxBlockWrite *blocks, u32 count)
{
    (void)blocks, (void)count;
}

static void softRead(const u64 *pages)
{
    (void)pages;
}

static void softVsync(void)
{
}

const FfxRenderer ffxRendererSoft = {
    "soft", "software, slow and exact", softOpen, softClose, softDraw, softWritten, softRead, gsReadDisplay, softVsync, 0, 0, 0,
};
