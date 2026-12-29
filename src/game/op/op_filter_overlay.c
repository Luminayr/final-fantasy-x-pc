/* Korean model effect. The second PATH3 pass draws only lit textured quads.
 * The vertex stage supplies a light-dependent UV offset for each corner. */
#ifdef FFX_TARGET_INTL
#include "common.h"
#include "ffx/gs_regs.h"
#include "ffx/gs_prim.h"
#include "ffx/gs_values.h"
#include "ffx/disc_ptr.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "ffx/menu_to_ext.h"
#include "ffx/model_draw.h"
#include "ffx/oef2.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_slot.h"
#include "ffx/platform_cd.h"
#include "op_vu0.h"
#include "op_md_scratch.h"

#define MODEL_SCRATCH_SIZE 0x1800
enum { QUAD_VERTICES = 4, REGISTERS_PER_VERTEX = 3, VECTORS_PER_VERTEX = 2 };

/* Each corner sends texture coordinates, color and a fogged position. */
#define OVERLAY_VERTEX_REGS GIF_REGS3(GIF_REG_ST, GIF_REG_RGBAQ, GIF_REG_XYZF2)
#define MODEL_REGS_TEX_QUAD (OVERLAY_VERTEX_REGS | (OVERLAY_VERTEX_REGS << 12) | \
                             (OVERLAY_VERTEX_REGS << 24) | (OVERLAY_VERTEX_REGS << 36))
#define MODEL_OVERLAY_PRIM (GS_PRIM_TRIANGLE_STRIP | GS_PRIM_GOURAUD | GS_PRIM_BLEND | GS_PRIM_TEXTURED)

extern u32 g_OpTexSizeTable[];
OpMdDrawReq *op_md_spr_init(OmdH *omd, OpMdDrawReq *req, void *spr);
void op_md_vertex_point4_overlay_s16(OmdH *omd, OpMdDrawReq *req, ModelRenderScratch *scratch,
                                     float strength, float radius);

#include "op_md_vu0.h"

#define OP_OVERLAY_DRAW_QUADS(prim, count, spr, vtx, rows) \
    OP_MD_DIRECT(prim, count, spr, vtx, rows, MD_LIT | MD_QUAD | MD_TEX | MD_OVERLAY)

u8 *op_md_point4_overlay_draw(OmdH *omd, OpMdDrawReq *req, float strength, float radius)
{
    u8 *spr;
    OmdPrimH *prim;

    u8 *vertices EE_ONLY();
    u8 *normals;

    EE_ONLY((void)0;)
    spr = op_spr_alloc(MODEL_SCRATCH_SIZE);
    req = op_md_spr_init(omd, req, spr);
    MMI_SQ_ZERO(0x1E0, spr); /* triangles and quads, checked by op_md_vu0.h */
    OP_MD_UNPACK_COLOR_STORE(req->color.packed, spr);
    OP_MD_UNPACK_SPECULAR(&req->specular, spr);

    /* One position and one quadword of UV offsets per vertex, then the lighting rows. */
    MODEL_ROWS(spr)->normals = req->workBuffer + omd->vc * (VECTORS_PER_VERTEX * sizeof(Vec4));
    op_md_vertex_point4_overlay_s16(omd, req, MODEL_RENDER(spr), strength, radius);
    vertices = MODEL_RENDER(spr)->vertices;
    normals = MODEL_RENDER(spr)->normals;
    prim = omdPrimitives(omd);
    OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);

    /* DEBT(GOTO): while and loop-with-break both add a saved register
     * for the group test and grow the EE frame from 160 to 176 bytes. */
nextGroup:
    if (prim->ptype == OMD_GT4L) {
        s32 count;
        u32 scrollU, scrollV;

        const u32 *tex0 = prim->tex0.words;
        const u16 *texture = &req->textureOffsets.base.texture;
        const u16 *palette = &req->textureOffsets.base.palette;

        MODEL_RENDER(spr)->primitiveTag.tag =
            SCE_GIF_SET_TAG(1, 1, 1, MODEL_OVERLAY_PRIM, 0, QUAD_VERTICES * REGISTERS_PER_VERTEX);
        MODEL_DRAW(spr)->tex0.words[0] = tex0[0] + *texture;
        MODEL_RENDER(spr)->primitiveTag.registers = MODEL_REGS_TEX_QUAD;
        MODEL_DRAW(spr)->tex0.words[1] = tex0[1] + (*palette << 5);
        scrollU = req->uv.offset.u;
        scrollV = req->uv.offset.v;
        OP_MD_ENV_UV_SCROLL_AND_KICK(spr, g_OpTexSizeTable, scrollU, scrollV);
        count = prim->pc;
        g_OpDrawStats.submittedQuads += count;
        prim++;
        OP_OVERLAY_DRAW_QUADS(prim, count, spr, vertices, normals);
        goto nextGroup;
    }
    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_WAIT_GIF_DMA();
    op_spr_free(MODEL_SCRATCH_SIZE);
    return MODEL_RENDER(spr)->state.request.packet;
}
#endif
