/* Effect 09470 (Vitality, Stamina Tablet and Tonic): draws the triangles of a character once more, with another
 * texture and with fog by height. */
#include "common.h"
#include "chr_vu0.h"
#include "ffx/dma_channel.h"
#include "ovl_resident.h"

#define GIF_CHCR (*(volatile u32 *)EE_ADDR(0x1000A000)) /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
#define GIF_CHANNEL_BUSY 0x100 /* STR of CHCR */

/* Constant part of the packet: the tag of the triangles, TEST, ALPHA, ZBUF. Entry [-1] belongs to it: the GIF tag for the
 * three registers. The original counts from the second entry; from the first one the code differs. A port has to define all
 * five in one block. */
extern u_long128 g_chr_ovr_gif_consts[];

/* Starts the GIF channel on the packet in the scratchpad from `start` up to and with the quadword at `end`, the closing
 * GIF tag. */
static __inline__ void chr_gif_send(u8 *start, u8 *end)
{
    u8 *head = start - 0x10;

    DMA_STATUS = DMA_GIF_COMPLETE;
    DMA_GIF_MADR = DMA_SCRATCHPAD_ADDR(start);
    DMA_GIF_QWC = (u32)(end - head) >> 4;
    GIF_CHCR = GIF_CHANNEL_BUSY;
}

/* Closes the current buffer and sends it as soon as the channel is free. */
static __inline__ void chr_flush(ChrSpr *spr)
{
    *(u64 *)spr->cur = 0x8000; /* GIF tag without data, EOP */
    while (GIF_CHCR & GIF_CHANNEL_BUSY) {
    }
    chr_gif_send(spr->buf_start, spr->cur);
}

/* DEBT(FAKE): the unused result keeps the call from becoming a jump; op_spr_free alone is 3 instructions off. */
static __inline__ int chr_spr_free(int size)
{
    op_spr_free(size);
    return 0;
}

/* DEBT(FAKE): used for the first index only because the bytes ask for it (without it 63 instructions
 * off, for all three 18): it makes the loop two instructions longer for the compiler, and that decides which constants
 * move out of the loop. */
static __inline__ u16 chr_index(const u16 *index)
{
    return *index;
}

/* Walks the meshes and their groups of triangles. A group of another kind ends the walk. */
static __inline__ void chr_draw_meshes(ChrSpr *spr, ChrDrawCtx *ctx)
{
    spr->mesh = ctx->payload->meshes;
    for (spr->mesh_cnt = ctx->payload->mesh_cnt; spr->mesh_cnt != 0; spr->mesh_cnt--, spr->mesh++) {
        ChrModel *model;
        u8 *normals;

        CHR_VU0_MUL_MTX(spr, spr->mesh->local_mtx);
        model = spr->mesh->model;
        spr->model = model;
        spr->vtx_base = (u8 *)model + model->vtx_off;
        spr->prim = (ChrPrim *)((u8 *)model + model->prim_off);
        normals = (u8 *)model + model->nrm_off;
        do {
            ChrTri *tri;

            if (spr->prim->type != 0x10) {
                return;
            }
            tri = (ChrTri *)(spr->prim + 1);
            for (spr->tri_cnt = spr->prim->tri_cnt; (s16)spr->tri_cnt > 0; spr->tri_cnt--) {
                ChrVtx *first, *second, *third;
                u8 *limit = spr->buf_end - 0x10;

                if ((u32)(limit - spr->cur) < 0x160) { /* no room for the two packets of a triangle */
                    chr_flush(spr);
                    spr->buf_toggle++;
                    spr->buf_start = spr->cur = spr->dma_buf[spr->buf_toggle & 1];
                    spr->buf_end = spr->cur + sizeof(spr->dma_buf[0]);
                }
                first = (ChrVtx *)spr->vtx_base + chr_index(&tri->i0);
                second = (ChrVtx *)spr->vtx_base + tri->i1;
                third = (ChrVtx *)spr->vtx_base + tri->i2;
                spr->vp2_save = third;
                spr->st[0].u = tri->u0;
                spr->st[0].v = tri->v0;
                spr->st[1].u = tri->u1;
                spr->st[1].v = tri->v1;
                spr->st[2].u = tri->u2;
                spr->st[2].v = tri->v2;
                spr->vtx[0].x = first->x;
                spr->vtx[0].y = first->y;
                spr->vtx[0].z = first->z;
                spr->vtx[1].x = second->x;
                spr->vtx[1].y = second->y;
                spr->vtx[1].z = second->z;
                spr->vtx[2].x = third->x;
                spr->vtx[2].y = third->y;
                spr->vtx[2].z = third->z;
                spr->tex0 = ((u64)spr->prim->tex0_hi << 32) | spr->prim->tex0_lo;
                CHR_VU0_DRAW_TRI(spr, tri, normals);
                tri++;
            }
            spr->prim = (ChrPrim *)tri;
        } while (spr->prim->type != -1);
    }
}

/* Draws the triangles of a character with height fog through path 3, from two buffers in the scratchpad. */
void EgoChrOvr_draw_mdc(ChrDrawCtx *ctx)
{
    ChrSpr *spr = op_spr_alloc(sizeof(ChrSpr));

    spr->gif_tag = g_chr_ovr_gif_consts[0];
    spr->tex0_reg = 6;
    spr->buf_toggle = 0;
    spr->buf_start = spr->dma_buf[0];
    spr->buf_end = spr->dma_buf[1];
    spr->cur = spr->dma_buf[0];
    spr->fog_tex0 = ctx->fog_tex0;
    spr->fog_reg = 6;
    {
        void *matrix = ctx->matrix, *color = ctx->color, *scale = ctx->scale;

        CHR_VU0_INIT_STATE(spr, ctx, g_chr_ovr_gif_consts - 1, matrix, scale, color, *ctx);
    }
    chr_draw_meshes(spr, ctx);
    if (spr->cur != spr->buf_start) {
        chr_flush(spr);
        while (GIF_CHCR & GIF_CHANNEL_BUSY) {
        }
    }
    chr_spr_free(sizeof(ChrSpr));
}
