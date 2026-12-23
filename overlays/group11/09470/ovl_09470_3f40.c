#include "common.h"
#include "chr_vu0.h"

#include "ovl_resident.h"
extern u_long128 D_01B02E30[];

void EgoChrOvr_draw_mdc(void *ctxArg)
{
    ChrSpr *spr;
    u8 *nrm_base;
    u8 *cur;
    ChrTri *tri;
    ChrPrim *prim;
    u32 r5;
    u8 *r6;
    ChrTri *next_tri;
    u_long128 *tbl;
    u32 init_cnt;
    u32 mesh_cnt;

    {
        ChrDrawCtx *ctx;

        spr = op_spr_alloc(sizeof(ChrSpr));

        {
            ctx = ctxArg;
            spr->gif_tag = D_01B02E30[0];
            spr->tex0_reg = 6UL;
            spr->buf_toggle = 0;
            spr->buf_start = spr->dma_buf[0];
            spr->buf_end = spr->dma_buf[1];
            spr->cur = spr->dma_buf[0];
            spr->fog_tex0 = ctx->q08;
            spr->fog_reg = 6UL;
            tbl = D_01B02E30 - 1;
        }

        {
            void *mtx = ctx->mtx;
            void *col = ctx->col;
            void *scl = ctx->scl;
            CHR_VU0_INIT_STATE(spr, ctx, tbl, mtx, scl, col, *ctx);
        }

        {
            ChrPayload *pl = ctx->payload;
            spr->mesh = pl->meshes;
            init_cnt = (spr->mesh_cnt = pl->mesh_cnt);
        }
    }

    if (init_cnt != 0) {
        cur = spr->cur;
        do {
            ChrMesh *mesh = spr->mesh;
            ChrModel *model;
            u8 *vtx;
            ChrPrim *pr;
            u32 offC;
            CHR_VU0_MUL_MTX(spr, mesh->local_mtx);
            model = mesh->model;
            vtx = (u8 *)model + model->vtx_off;
            pr = (ChrPrim *)((u8 *)model + model->prim_off);
            offC = model->nrm_off;
            spr->vtx_base = vtx;
            spr->prim = pr;
            nrm_base = (u8 *)model + offC;
            spr->model = model;
            do {
                s32 tri_cnt;
                prim = spr->prim;
                if (prim->type != 0x10) {
                    goto flush_cur_live; /* DEBT(GOTO): preserve ee-gcc CFG */
                }
                tri = (ChrTri *)(prim + 1);
                tri_cnt = prim->tri_cnt;
                spr->tri_cnt = tri_cnt;
                if ((tri_cnt << 16) > 0) {

                    volatile u32 *d_stat = (volatile u32 *)EE_ADDR(0x1000E010); /* volatile: DMA D_STAT (HW MMIO) */
                    volatile u32 *d2_madr = (volatile u32 *)EE_ADDR(0x1000A010); /* volatile: DMA D2_MADR (GIF) (HW MMIO) */
                    volatile u32 *d2_qwc = (volatile u32 *)EE_ADDR(0x1000A020); /* volatile: DMA D2_QWC (GIF) (HW MMIO) */
                    volatile u32 *d2_chcr = (volatile u32 *)EE_ADDR(0x1000A000); /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
                    u32 c4 = 4;
                    goto tri_loop_entry; /* DEBT(GOTO): preserve ee-gcc CFG */
                    do {
                        prim = spr->prim;
                        cur = spr->cur;
                    tri_loop_entry:
                        {
                            u8 *lim = spr->buf_end - 0x10;
                            /* DEBT(TYPE): pinned $3 holds buf_start-0x10 (u8 *) in flush branch and i2<<4 (u32) below. */
                            register union { u8 *p; u32 u; } r3;
                            u32 i0;
                            u32 i1;
                            u32 i2;
                            u32 u0;
                            u32 v0;
                            u32 u1;
                            u32 v1;
                            u32 u2;
                            u32 v2;
                            ChrVtx *vp0;
                            ChrVtx *vp1;
                            ChrVtx *vp2;
                            if ((u32)(lim - cur) < 0x160U) {
                                u8 *buf_start;
                                u32 toggle;
                                u8 *new_buf;
                                *(unsigned long long *)cur = 0x8000UL;
                                next_tri = tri + 1;
                                buf_start = spr->buf_start;
                                i0 = tri->i0;
                                r6 = spr->vtx_base;
                                i1 = tri->i1;
                                i2 = tri->i2;
                                u0 = tri->u0;
                                v0 = tri->v0;
                                u1 = tri->u1;
                                v1 = tri->v1;
                                u2 = tri->u2;
                                v2 = tri->v2;
                                while (*(volatile u32 *)EE_ADDR(0x1000A000) & 0x100) { /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
                                }
                                r3.p = buf_start - 0x10;
                                {
                                    uptr madr = 0x80000000U;
                                    u32 qwc;
                                    u32 c256;
                                    *d_stat = c4;
                                    madr = (uptr)buf_start | madr;
                                    qwc = (u32)(cur - r3.p);
                                    *d2_madr = (u32)madr;
                                    qwc >>= 4;
                                    c256 = 0x100;
                                    *d2_qwc = qwc;
                                    r5 = 0x1C00;
                                    *d2_chcr = c256;
                                    toggle = spr->buf_toggle + 1;
                                    spr->buf_toggle = toggle;
                                    new_buf = (u8 *)spr + ((toggle & 1) * r5 + 0x1E0);
                                }
                                spr->cur = new_buf;
                                spr->buf_start = new_buf;
                                spr->buf_end = new_buf + 0x1C00;
                            } else {
                                i0 = tri->i0;
                                next_tri = tri + 1;
                                r6 = spr->vtx_base;
                                i1 = tri->i1;
                                i2 = tri->i2;
                                u0 = tri->u0;
                                v0 = tri->v0;
                                u1 = tri->u1;
                                v1 = tri->v1;
                                u2 = tri->u2;
                                v2 = tri->v2;
                            }
                            {
                                u32 o0 = i0 << 4;
                                u32 o1 = i1 << 4;
                                vp0 = (ChrVtx *)(r6 + o0);
                                vp1 = (ChrVtx *)(r6 + o1);
                                r3.u = i2 << 4;
                                vp2 = (ChrVtx *)(r6 + r3.u);
                                spr->st[0].u = u0;
                                spr->st[0].v = v0;
                                spr->st[1].u = u1;
                                spr->st[1].v = v1;
                                spr->st[2].u = u2;
                                spr->st[2].v = v2;
                                spr->vtx[0].x = vp0->x;
                                spr->vtx[0].y = vp0->y;
                                spr->vtx[0].z = vp0->z;
                                spr->vp2_save = vp2;
                                spr->vtx[1].x = vp1->x;
                                spr->vtx[1].y = vp1->y;
                                spr->vtx[1].z = vp1->z;
                                spr->vtx[2].x = vp2->x;
                                spr->vtx[2].y = vp2->y;
                                spr->vtx[2].z = vp2->z;
                            }
                            spr->tex0 = ((unsigned long long)prim->tex0_hi << 32) | (unsigned long long)prim->tex0_lo;
                            CHR_VU0_DRAW_TRI(spr, tri, nrm_base);
                            tri = next_tri;
                        }
                        {
                            s32 tc = spr->tri_cnt - 1;
                            spr->tri_cnt = tc;
                            tri_cnt = tc;
                        }
                    } while ((tri_cnt << 16) > 0);
                    cur = spr->cur;
                }
                spr->prim = (ChrPrim *)tri;
            } while (((ChrPrim *)tri)->type != -1);
            {
                u32 rem = spr->mesh_cnt - 1;
                spr->mesh++;
                spr->mesh_cnt = rem;
                mesh_cnt = rem & 0xFF;
            }
        } while (mesh_cnt != 0);
    } else {
        cur = spr->cur;
    }

flush_cur_live:
    {
        u8 *buf_start = spr->buf_start;
        if (cur != buf_start) {
            *(unsigned long long *)cur = 0x8000UL;
            while (*(volatile u32 *)EE_ADDR(0x1000A000) & 0x100) { /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
            }
            r6 = buf_start - 0x10;
            {
                u32 v_stat = 4;
                volatile u32 *r_madr = (volatile u32 *)EE_ADDR(0x1000A010); /* volatile: DMA D2_MADR (GIF) (HW MMIO) */
                u32 v_madr = (u32)((uptr)buf_start | 0x80000000U);
                *((volatile u32 *)EE_ADDR(0x1000E010)) = v_stat; /* volatile: DMA D_STAT (HW MMIO) */
                *r_madr = v_madr;
            }
            *(volatile u32 *)EE_ADDR(0x1000A020) = (u32)(cur - r6) >> 4; /* volatile: DMA D2_QWC (GIF) (HW MMIO) */
            *(volatile u32 *)EE_ADDR(0x1000A000) = 0x100; /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
            while (*(volatile u32 *)EE_ADDR(0x1000A000) & 0x100) { /* volatile: DMA D2_CHCR (GIF) (HW MMIO) */
            }
        }
    }
    op_spr_free(sizeof(ChrSpr));
}
