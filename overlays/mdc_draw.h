#ifndef FFX_OVERLAY_MDC_DRAW_H
#define FFX_OVERLAY_MDC_DRAW_H

#include "ffx/mdc_model.h"
#include "ffx/model_draw_types.h"

/* OpMdDrawBlock (ffx/model_draw_types.h), member for member, as the overlays write it: ALPHA_1 and its FIX (drawId
 * there), the specular color and x40 in parts, and no unions, which would change the order of loads and stores. */
typedef struct {
    s32 flags;
    void *workBuffer;
    struct { u8 alpha, fix; } blend;
    u8 x0A, pad0B;
    struct { u16 texture, palette; } textureOffsets;
    s32 u, v;                   /* 16.16 texture coordinates */
    u8 red, green, blue, alpha;
    s8 specular[4];
    void *matrix, *lightColors, *lightPositions, *localMatrix, *viewMatrix;
    void *packet, *points, *normals;
    u16 x40[2];
    void *secondMatrix, *x48;
    u8 baseLevel, lightLevel;
    u8 pad4E[0x22];
} __attribute__((aligned(8))) OverlayDraw;

/* The renderer consumes the same prefix through its resident request type. */
static __inline__ OpMdDrawReq *mdcRequest(OverlayDraw *draw)
{
    return (OpMdDrawReq *)draw;
}

/* Resident model renderers (see include/ffx/model_draw.h). */
struct OmdH;
u8 *op1_mdc_draw(MdcHdr *, OpMdDrawReq *, void *, void *, void *);
u8 *op1_md_draw(struct OmdH *, OpMdDrawReq *);

#endif
