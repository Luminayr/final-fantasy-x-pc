#ifndef OVERLAYS_CHR_VU0_H
#define OVERLAYS_CHR_VU0_H

#include "ffx/int64.h"
#include "vu0.h"
#include "vu0_overlay.h"

/*
 * Shared VU0/MMI macro-mode helpers and scratchpad/model types for two-pass
 * height-fog character mesh rendering (overlays 09470:0x01B03F40 and
 * 09341:0x01B02B28).
 */

typedef struct {
    float x;
    float y;
    float z;
    float w;
} ChrVtx;

typedef struct {
    u32 u;
    u32 v;
    u32 pad08;
    u32 pad0C;
} ChrSt;

typedef struct {
    u16 i0;
    u16 i1;
    u16 i2;
    u16 pad06;
    u16 u0;
    u16 v0;
    u16 u1;
    u16 v1;
    u16 u2;
    u16 v2;
    u16 n0;
    u16 n1;
    u16 n2;
    u16 pad1A;
} ChrTri;

typedef struct {
    u8 type0;
    s8 type;
    u16 tri_cnt;
    u8 pad04[4];
    u32 tex0_lo;
    u32 tex0_hi;
    u8 pad10[0x10];
} ChrPrim;

typedef struct {
    u32 flags;
    u32 prim_off;
    u32 vtx_off;
    u32 nrm_off;
} ChrModel;

typedef struct {
    ChrModel *model;
    void *local_mtx;
    u32 pad08;
    u32 pad0C;
} ChrMesh;

typedef struct {
    u8 pad00[4];
    u8 mesh_cnt;
    u8 pad05[0xB];
    ChrMesh meshes[1];
} ChrPayload;

typedef struct {
    u8 pad00[8];
    u64 fog_tex0;     /* GS TEX0 of the fog texture */
    void *light_colors;
    void *light_directions;
    u8 pad18[0x18];
    void *color;
    u8 pad34[0x10];
    void *matrix;
    ChrPayload *payload;
    void *scale;
    float f50;                  /* height where the fog is full; at fog_end it is gone. y of the model, downwards */
    float fog_end;
    u64 q58;          /* ZBUF register of the frame, ANDed into the first packet */
} ChrDrawCtx;

typedef struct {
    u_long128 gif_tag;       /* 0x0000 */
    u64 tex0;      /* 0x0010 */
    u64 tex0_reg;  /* 0x0018 */
    u8 pad20[0x40];          /* 0x0020 */
    ChrVtx vtx[3];           /* 0x0060 */
    u8 pad90[0x40];          /* 0x0090 */
    ChrSt st[3];             /* 0x00D0 */
    u32 buf_toggle;          /* 0x0100 */
    u8 *buf_start;           /* 0x0104 */
    u8 *buf_end;             /* 0x0108 */
    u8 *cur;                 /* 0x010C */
    u64 fog_tex0;  /* 0x0110 */
    u64 fog_reg;   /* 0x0118 */
    u8 vu0_state[0xB0];      /* 0x0120 */
    ChrModel *model;         /* 0x01D0 */
    u8 *vtx_base;            /* 0x01D4 */
    ChrPrim *prim;           /* 0x01D8 */
    ChrMesh *mesh;           /* 0x01DC */
    u8 dma_buf[2][0x1C00];   /* 0x01E0 */
    ChrVtx *vp2_save;        /* 0x39E0 */
    u16 tri_cnt;             /* 0x39E4 */
    u8 mesh_cnt;             /* 0x39E6 */
    u8 pad39E7[9];           /* 0x39E7 */
} ChrSpr;

/* CHR_VU0_INIT_STATE(spr, ctx, tbl, mtx, scale, col, context): the constants for the whole model, and the GIF state at spr->cur.
 * context is what ctx points to. CHR_VU0_MUL_MTX: the matrices of one mesh. CHR_VU0_DRAW_TRI: the triangle in spr->vtx and spr->st,
 * once textured and, if a corner lies below the end of the height fog, once more with the fog texture; only the second when
 * all corners are in the full fog. */
/* $vf1..3: light colours, $vf4: model colour, $vf5: GIF tag, $vf7: fog texture, $vf10: fog start, end and 1 / (start - end),
 * $vf23: GS screen size */
static inline void chrInitState(ChrSpr *spr, const void *setup, unsigned long long clampMask, const void *projection, const void *scale,
                                const void *color, const float *fog, const void *lightColors, const void *lightDirections)
{
    const u8 *in = setup, *lights = lightColors;
    Vu0Vec *vf = vu0_regs.vf, v = vu0m_load(scale), row[4];
    unsigned long long clamp;
    int i;

    vu0m_copy(spr->cur, in);
    vu0m_copy(spr->cur + 0x20, in + 0x20);
    vu0m_copy(spr->cur + 0x30, in + 0x30);
    vu0m_copy(spr->cur + 0x10, in + 0x40);
    __builtin_memcpy(&clamp, in + 0x40, sizeof(clamp));
    clamp &= clampMask;
    __builtin_memcpy(spr->cur + 0x10, &clamp, sizeof(clamp));
    spr->cur += 0x40;

    vu0m_load4(row, projection);
    for (i = 0; i < 3; i++) {
        row[i] = vu0m_scalev(row[i], v.f[i] * v.f[3], 4);
    }
    __builtin_memcpy(spr->vu0_state, row, sizeof(row));
    vf[10] = vu0m_vec(fog[0], fog[1], vu0m_div(1.0f, fog[0] - fog[1]), 0.0f);
    vf[5] = vu0m_load(&spr->gif_tag);
    vf[7] = vu0m_load(&spr->fog_tex0);
    vf[23] = vu0m_vec(4096.0f, 4096.0f, 0.5f, -1.0f);
    v = vu0m_load(color);
    vf[4] = vu0m_scalev(v, 255.0f, 3);
    vf[4].f[3] = v.f[3] * 128.0f;
    for (i = 0; i < 3; i++) {
        vf[1 + i] = vu0m_load(lights + 16 * i);
    }
    vu0m_copy(spr->vu0_state + 0x70, lights + 0x30);
    __builtin_memcpy(spr->vu0_state + 0x80, lightDirections, 0x30);
}

static inline float chrClamp(float x) { return x < 0.0f ? 0.0f : x > 1.0f ? 1.0f : x; }

/* the sum of the three lights and the ambient light, times the model colour */
static inline Vu0Vec chrLight(const ChrSpr *spr, Vu0Vec normal)
{
    Vu0Vec sum = vu0m_load(spr->vu0_state + 0x70);
    int i;

    for (i = 0; i < 3; i++) {
        float d = vu0m_dot3v(normal, vu0m_load(spr->vu0_state + 0x80 + 16 * i));

        sum = vu0m_addv(sum, vu0m_scalev(vu0_regs.vf[1 + i], vu0m_max(d, 0.0f), 3), 3);
    }
    for (i = 0; i < 3; i++) {
        sum.f[i] = chrClamp(sum.f[i]) * vu0_regs.vf[4].f[i];
    }
    return sum;
}

static inline void chrPutPass(ChrSpr *spr, Vu0Vec texture, const Vu0Vec *screen, const Vu0Vec *color, Vu0Vec weight)
{
    u8 *p = spr->cur;
    int i;

    vu0m_store(p, vu0_regs.vf[5]);
    vu0m_store(p + 0x10, texture);
    p += 0x20;
    for (i = 0; i < 3; i++, p += 0x30) {
        Vu0Vec st = vu0m_scalev(vu0m_itofv(vu0m_load(&spr->st[i]), 12, 4), screen[i].f[3], 2), rgba = color[i];

        st.f[2] = screen[i].f[3];
        rgba.f[3] = vu0_regs.vf[4].f[3] * weight.f[i];
        vu0m_store(p, st);
        vu0m_store(p + 0x10, vu0m_ftoiv(rgba, 0, 4));
        ovl_put_screen_point(p + 0x20, screen[i]);
    }
    spr->cur = p;
}

static inline void chrDrawTriangle(ChrSpr *spr, const ChrTri *triangle, const u8 *normals)
{
    float start = vu0_regs.vf[10].f[0], end = vu0_regs.vf[10].f[1];
    Vu0Vec screen[3], color[3], weight;
    u16 index[3];
    int i, below = 0, above = 0;

    for (i = 0; i < 3; i++) {
        Vu0Vec v = vu0m_load(&spr->vtx[i]);
        float w;

        v.f[3] = 1.0f;
        v = ovl_xform(16, v);
        w = v.f[3];
        screen[i] = v = ovl_perspective(v);
        if (!(w > 1.0f && v.f[0] > 0.0f && v.f[1] > 0.0f && v.f[0] < vu0_regs.vf[23].f[0] && v.f[1] < vu0_regs.vf[23].f[1])) {
            return;
        }
    }
    if (!(vu0m_crossv(vu0m_subv(screen[1], screen[0], 3), vu0m_subv(screen[2], screen[1], 3)).f[2] < 0.0f)) {
        return;
    }
    index[0] = triangle->n0;
    index[1] = triangle->n1;
    index[2] = triangle->n2;
    for (i = 0; i < 3; i++) {
        float y = spr->vtx[i].y;

        color[i] = chrLight(spr, vu0m_load(normals + 16 * index[i]));
        below |= y < start;
        above |= y > end;
        weight.f[i] = 1.0f;
    }
    if (below) {
        chrPutPass(spr, vu0m_load(&spr->tex0), screen, color, weight);
        if (!above) {
            return;
        }
        for (i = 0; i < 3; i++) {
            weight.f[i] = chrClamp((spr->vtx[i].y - end) * vu0_regs.vf[10].f[2]);
        }
    }
    chrPutPass(spr, vu0_regs.vf[7], screen, color, weight);
}

#define CHR_VU0_INIT_STATE(spr, ctx, tbl, mtx, scale, col, context) \
    chrInitState(spr, tbl, (context).q58, mtx, scale, col, &(context).f50, (context).light_colors, (context).light_directions)
#define CHR_VU0_MUL_MTX(spr, local_mtx) \
    (OVL_LOAD_ROWS4(27, 28, 29, 30, local_mtx), vu0m_mul_matrix(&vu0_regs.vf[16], (spr)->vu0_state, local_mtx))
#define CHR_VU0_DRAW_TRI(spr, tri_ptr, nrm_base) chrDrawTriangle(spr, tri_ptr, nrm_base)

#endif /* OVERLAYS_CHR_VU0_H */
