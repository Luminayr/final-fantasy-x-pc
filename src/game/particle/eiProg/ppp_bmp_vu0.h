#ifndef FFX_PPP_BMP_VU0_H
#define FFX_PPP_BMP_VU0_H

/* VU0 blocks of the bump-mapped model drawer (pppMaterial.c): the texture gradients built once per model and the packet
 * builder. Needs vu0.h; C versions for other compilers follow each asm part. */

/* Texture gradient of a triangle. buf holds two edges in texture space (float du, dv) and the three integer vertex
 * positions. The result stays in $vf22: (p2 - p0) + (p1 - p2) * (|edge1| / |edge0|) * cos(edge0, edge1), and MAC flag 0x40
 * (VU0_GET_MAC_FLAGS) is set if edge1.v < edge1.z, the winding value the caller put there. */

static inline void pppBuildTextureGradient(const void *buf)
{
    const Vu0Vec *in = buf;
    Vu0Vec e0 = vu0m_load(&in[0]), e1 = vu0m_load(&in[1]);
    Vu0Vec p0 = vu0m_itofv(vu0m_load(&in[2]), 0, 4);
    Vu0Vec p1 = vu0m_itofv(vu0m_load(&in[3]), 0, 4);
    Vu0Vec p2 = vu0m_itofv(vu0m_load(&in[4]), 0, 4);
    float len0 = vu0m_sqrt(e0.f[0] * e0.f[0] + e0.f[1] * e0.f[1]);
    float len1 = vu0m_sqrt(e1.f[0] * e1.f[0] + e1.f[1] * e1.f[1]);
    float inv0 = vu0m_div(1.0f, len0), inv1 = vu0m_div(1.0f, len1);
    float cosine = (e0.f[0] * inv0) * (e1.f[0] * inv1) + (e0.f[1] * inv0) * (e1.f[1] * inv1);
    Vu0Vec edge = vu0m_scalev(vu0m_scalev(vu0m_subv(p1, p2, 3), vu0m_div(len1, len0), 3), cosine, 3);

    vu0_regs.vf[22] = vu0m_subv(vu0m_addv(p2, edge, 3), p0, 3);
    vu0_regs.mac = e1.f[1] - e1.f[2] < 0.0f ? 0x40 : 0;
}

/* $vf22.xyz = -$vf22.xyz */
static inline void pppReverseTextureGradient(void)
{
    vu0_regs.vf[22] = vu0m_scalev(vu0_regs.vf[22], -1.0f, 3);
}

/* buf[2] = $vf22 with xyz normalised */
static inline void pppStoreTextureNormal(void *buf)
{
    Vu0Vec v = vu0_regs.vf[22];

    vu0m_store((u8 *)buf + 0x20, vu0m_scalev(v, vu0m_div(1.0f, vu0m_len3v(v)), 3));
}

typedef struct KeBmpReq_s {
    void *mtx;
    void *proj;
    u8 *out;
    OmdH *mdl;
    OmdH *mdl2;
    u32 pad14;
    void *col;
    void *color2;
    void *light;
    s32 dbg;
} KeBmpReq;

typedef struct {
    u64 tag[22];
    s32 pos[3][4];
    float col[3][4];
    s32 tw[4];
    s32 uv[3][4];
    float fn[4];
    s32 nrm[3][4];
    u64 tail[2];
} KeBmpWork;

/* pppKeMdlBmpDraw: bump-mapped model drawer.  Tier 1.5 (docs/ASM_POLICY.md): the VU0 work is written as named
 * straight-line blocks, one per operation; the clip tests between them are C.  VU0 register state shared by the blocks:
 *   $vf16-$vf19 projection matrix      $vf22 = (4096, 4096, 0.5, -1)     $vf23 colour scale
 *   $vf26 = -light direction           $vf4.xy = 1 / work->col[1].xy     $vf28 face vector
 *   $vf5-$vf15 the GS packet constants built in the work area            $vf25 screen z of the three vertices */


static inline void keBmpSetup(const void *wk, const KeBmpReq *req)
{
    const Vu0Vec *w = wk;
    Vu0Vec *vf = vu0_regs.vf;
    int i;

    vf[22] = vu0m_vec(4096.0f, 4096.0f, 0.5f, -1.0f);
    for (i = 0; i < 3; i++) {
        Vu0Vec row = vu0m_load((const Vu0Vec *)req->mtx + i);

        vf[1 + i] = vu0m_scalev(row, vu0m_div(1.0f, vu0m_len3v(row)), 3);
    }
    vu0m_load4(&vf[16], req->proj);
    vf[26] = vu0m_scalev(vu0m_load(req->light), -1.0f, 4);
    vf[4] = vu0m_load(&w[15]);
    vf[4].f[0] = vu0m_div(1.0f, vf[4].f[0]);
    vf[4].f[1] = vu0m_div(1.0f, vf[4].f[1]);
    vf[5] = vu0m_load(&w[0]);
    vu0m_load4(&vf[7], &w[2]);
    vf[11] = vu0m_load(&w[6]);
    vf[13] = vu0m_load(&w[8]);
    vf[14] = vu0m_load(&w[9]);
    vf[15] = vu0m_load(&w[10]);
    vf[23] = vu0m_load(req->col);
    vf[24] = vu0m_load(req->color2);
}

/* The two packet constants that depend on the texture: $vf6 and $vf12 */
static inline void keBmpLoadTextureTags(const void *wk)
{
    vu0_regs.vf[6] = vu0m_load((const u8 *)wk + 0x10);
    vu0_regs.vf[12] = vu0m_load((const u8 *)wk + 0x70);
}


/* The same four stages in C. The offsets of the asm arguments are in the tables below, one row per vertex. */
typedef struct KeBmpVertexOut {
    u16 light[3];    /* scaled colour twice, lit colour */
    u16 screen[3];   /* screen position */
    u16 uv[2];       /* texture coordinates / w */
    u16 bump;        /* shifted by the bump direction */
    u16 marker[4];   /* normal marker: end point, constant twice, start point */
} KeBmpVertexOut;

static const KeBmpVertexOut keBmpVertexOut[3] = {
    { { 0x130, 0x1F0, 0x70 }, { 0x80, 0x140, 0x200 }, { 0x60, 0x120 }, 0x1E0, { 0x2B0, 0x280, 0x2A0, 0x290 } },
    { { 0x160, 0x220, 0xA0 }, { 0xB0, 0x170, 0x230 }, { 0x90, 0x150 }, 0x210, { 0x2F0, 0x2C0, 0x2E0, 0x2D0 } },
    { { 0x190, 0x250, 0xD0 }, { 0xE0, 0x1A0, 0x260 }, { 0xC0, 0x180 }, 0x240, { 0x330, 0x300, 0x320, 0x310 } }
};

/* $vf30 = projected ($vf30.w is kept), returns the same in 28.4 fixed point */
static inline Vu0Vec keBmpProject(Vu0Vec p)
{
    Vu0Vec *vf = vu0_regs.vf;
    float w = vf[30].f[3];

    vf[29] = vu0m_xform(&vf[16], p.f[0], p.f[1], p.f[2], 1.0f);
    vu0_regs.q = vu0m_div(1.0f, vf[29].f[3]);
    vf[30] = vu0m_scalev(vf[29], vu0_regs.q, 3);
    vf[30].f[3] = w;
    return vu0m_ftoiv(vf[30], 4, 4);
}

/* a direction in 4.12 fixed point, scaled for the marker lines */
static inline Vu0Vec keBmpMarkerOffset(Vu0Vec v)
{
    return vu0m_scalev(v, 4096.0f * 0.5f * 0.5f, 3);
}

/* first half of vertex i; returns the clip flags (0xC0 = off screen) */
static inline s32 keBmpLight(u8 *o, const KeBmpWork *wk, int i)
{
    const KeBmpVertexOut *out = &keBmpVertexOut[i];
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec color = vu0m_mulv(vu0m_load(wk->col[i]), vf[23], 4);
    Vu0Vec fixed = vu0m_ftoiv(color, 0, 4);
    float light;

    vu0m_store(o + out->light[0], fixed);
    vu0m_store(o + out->light[1], fixed);
    vf[27] = vu0m_itofv(vu0m_load(wk->nrm[i]), 12, 4);
    light = vu0m_dot3v(vf[27], vf[26]) * 0.5f + 0.5f;
    vu0m_store(o + out->light[2], vu0m_ftoiv(vu0m_scalev(color, light, 4), 0, 4));
    vf[30] = fixed;
    keBmpProject(vu0m_scalev(vu0m_itofv(vu0m_load(wk->pos[i]), 0, 4), 0.5f, 4));
    return vu0m_off_screen(vf[30].f[0], vf[30].f[1], vf[29].f[3], &vf[22]) ? 0xC0 : 0;
}

/* second half of vertex i; returns the last screen position */
static inline Vu0Vec keBmpEmit(u8 *o, const KeBmpWork *wk, int i)
{
    const KeBmpVertexOut *out = &keBmpVertexOut[i];
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec v = vu0m_ftoiv(vf[30], 4, 4), axis[4], bump, pos;
    float q = vu0_regs.q;

    vf[25].f[i] = vf[30].f[2];
    vu0m_store(o + out->screen[0], v);
    vu0m_store(o + out->screen[1], v);
    vu0m_store(o + out->screen[2], v);

    v = vu0m_scalev(vu0m_itofv(vu0m_load(wk->uv[i]), 12, 4), q, 2);
    v.f[2] = q;
    vu0m_store(o + out->uv[0], v);
    vu0m_store(o + out->uv[1], v);

    /* light direction in the frame (normal x face, face, normal) */
    axis[0] = vu0m_crossv(vf[27], vf[28]);
    axis[1] = vf[28];
    axis[2] = vf[27];
    axis[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);
    bump = vu0m_xform(axis, vf[26].f[0], vf[26].f[1], vf[26].f[2], 0.0f);
    v.f[0] += bump.f[0] * vf[4].f[0] * q * 2.0f;
    v.f[1] += bump.f[1] * vf[4].f[1] * q * 2.0f;
    vu0m_store(o + out->bump, v);

    pos = vu0m_itofv(vu0m_load(wk->pos[i]), 0, 4);
    vf[30] = v;
    v = vu0m_addv(pos, keBmpMarkerOffset(vu0m_itofv(vu0m_load(wk->nrm[i]), 12, 4)), 3);
    vu0m_store(o + out->marker[0], keBmpProject(v));
    vf[30] = vu0m_ftoiv(vu0m_vec(128.0f, 0.0f, 0.0f, 128.0f), 0, 4);
    vu0m_store(o + out->marker[1], vf[30]);
    vu0m_store(o + out->marker[2], vf[30]);
    v = keBmpProject(pos);
    vu0m_store(o + out->marker[3], v);
    return v;
}

static inline s32 keBmpTriBegin(u8 *o, const KeBmpWork *wk, const void *tail)
{
    static const u16 tag[12][2] = { { 5, 0x0 }, { 12, 0x10 }, { 7, 0x20 }, { 8, 0x30 }, { 9, 0x40 }, { 10, 0x50 }, { 13, 0xF0 },
                                    { 6, 0x100 }, { 11, 0x110 }, { 14, 0x1B0 }, { 15, 0x1C0 }, { 6, 0x1D0 } };
    int i;

    for (i = 0; i < 12; i++) {
        vu0m_store(o + tag[i][1], vu0_regs.vf[tag[i][0]]);
    }
    vu0m_copy(o + 0x270, tail);
    vu0_regs.vf[28] = vu0m_load(wk->fn);
    return keBmpLight(o, wk, 0);
}

static inline void keBmpTriFinish(u8 *o, KeBmpWork *wk)
{
    Vu0Vec *vf = vu0_regs.vf, v;
    float z;

    vu0m_store(o + 0x350, keBmpEmit(o, wk, 2));
    vf[30] = vu0m_ftoiv(vu0m_vec(0.0f, 128.0f, 0.0f, 128.0f), 0, 4);
    vu0m_store(o + 0x340, vf[30]);
    vu0m_store(o + 0x360, vf[30]);
    v = vu0m_itofv(vu0m_load(wk->pos[2]), 0, 4);
    v = keBmpProject(vu0m_addv(v, keBmpMarkerOffset(vu0m_load(wk->fn)), 3));
    vu0m_store(o + 0x370, v);
    z = vf[25].f[1] < vf[25].f[0] ? vf[25].f[1] : vf[25].f[0];
    wk->tw[1] = vu0m_ftoi(z * 16.0f);
    z = vf[25].f[2] < z ? vf[25].f[2] : z;
    wk->tw[2] = vu0m_ftoi(z * 16.0f); /* the asm also overwrites tw[0] and tw[3] with left-over values */
}
#define KE_BMP_TRI_BEGIN(clip, o, wk, tl) ((clip) = keBmpTriBegin(o, wk, tl))
#define KE_BMP_TRI_NEXT(clip, o, wk, emit, light, vertex) \
    (keBmpEmit(o, wk, (vertex) - 1), (clip) = keBmpLight(o, wk, vertex))
#define KE_BMP_TRI_FINISH(scratch, o, wk) keBmpTriFinish(o, wk)

#endif /* FFX_PPP_BMP_VU0_H */
