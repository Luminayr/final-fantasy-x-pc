#ifndef FFX_KE_VU0_H
#define FFX_KE_VU0_H

/* VU0 helpers of keTrail.c: the ribbon of KeThBP_MkGifPk, the haze sprite and the KeVu0* vector functions, with the
 * structures that they read and write. */

#include "vu0.h"
#include "ffx/haze.h"
#include "ffx/particle_vector.h"

/* ---- ribbon (KeThBP_MkGifPk) ---- */

/* Field names are inferred from KeThBP_Update and the ribbon code below. */
typedef struct KeThPath {
    float pos[3];
    float untilOutside;         /* 0x0C: 0 = the point is passed inside reachRadius, else outside of it */
    float pullRadius;           /* 0x10: the point pulls harder from here on */
    float pullWeight;           /* 0x14: added to KeThCfg.baseWeight at reachRadius */
    float reachRadius;          /* 0x18 */
    EE_PTR(struct KeThPath) next; /* 0x1C */
} KeThPath;

typedef struct KeThCfg {
    u8 colors[8];               /* centre line, inner edges */
    u8 pad08[4];
    float width;                /* 0x0C */
    u8 colorSteps[8];           /* 0x10: signed change of the colours per point */
    u8 pad18[4];
    float widthStep;            /* 0x1C */
    float stepLength;           /* 0x20 */
    float lerp;                 /* 0x24 */
    float wobbleAngle;          /* 0x28 */
    float baseWeight;           /* 0x2C */
    float inner;                /* 0x30: distance of the inner edge from the centre line, 1 = the outer edge */
    float speed;                /* 0x34 */
    float narrow;               /* 0x38: how much KeThVtx.thinning takes from the width */
    float jitter;               /* 0x3C: change of the thinning */
    u8 depthMax;                /* 0x40 */
    u8 branchMask;              /* 0x41: a branch starts if these random bits are 0; 255 = never */
    u8 limit;                   /* 0x42 */
    u8 pad43;
} KeThCfg;

struct KeThVtx {
    float pos[3];
    float w;                    /* 0x0C */
    u8 pad10[8];
    EE_PTR(KeThBP) chain;       /* 0x18 */
    float thinning;             /* 0x1C: 0..1 */
    Vec4 dir;                   /* 0x20 */
};

typedef struct KeThLink {
    EE_PTR(KeThBP) next;
    EE_PTR(EePtr) pprev;
} KeThLink;

/* KeThBP.flags */
enum {
    KE_TH_STOPPED = 2,          /* the head does not move; nothing sets it here */
    KE_TH_FULL = 4,             /* the trail has its full length and the tail follows the head */
    KE_TH_DETACHED = 8,         /* the vertex of the parent is gone */
    KE_TH_FINISHED = 0x10,      /* give the entry back to the pool */
    KE_TH_RETRACT = 0x20,       /* the tail moves on */
    KE_TH_END_SEEN = 0x40,      /* KE_TH_END was already set in the last frame */
    KE_TH_RETRACT_AT_END = 0x80,
    KE_TH_ROOT = 0x100,
    KE_TH_FOLLOW = 0x200,       /* the first vertex stays at the source */
    KE_TH_NORMALIZE = 0x400,
    KE_TH_END = 0x800,          /* past the last point of the path */
    KE_TH_REVERSED = 0x1000,    /* drawn from the other end */
    KE_TH_PULLED = 0x2000       /* inside KeThPath.pullRadius */
};

/* Each pool entry has a 0x40-byte header followed by maxSegs vertices (0x30
 * bytes each) and a 0x10-byte DMA tail. The first list links all active
 * nodes. A second link attaches a child to a vertex of its parent. */
struct KeThBP {
    EE_PTR(KeThBP) next;               /* 0x00 */
    EE_PTR(EePtr) pprev;             /* 0x04 */
    KeThLink link;              /* 0x08: chain on the parent vertex */
    EE_PTR(KeThBP) self;               /* 0x10 */
    EE_PTR(KeThPath) path;             /* 0x14 */
    float t;                    /* 0x18 */
    u16 pos;                    /* 0x1C */
    u8 depth;                   /* 0x1E */
    u8 pad1F;
    u16 qwc;                    /* 0x20 */
    u8 pad22;
    u8 dmaTagId;
    u32 pad24;
    u32 vifCmd;                 /* 0x28 */
    u32 pad2C;
    float age;                  /* 0x30: points that the tail has moved on */
    u16 headIdx;                /* 0x34 */
    u8 tailIdx;                 /* 0x36 */
    u8 maxSegs;                 /* 0x37 */
    u16 activeTail;             /* 0x38 */
    u16 pad3A;
    u16 activeHead;             /* 0x3C */
    u16 flags;                  /* 0x3E: KE_TH_* */
    KeThVtx v[1];               /* 0x40 */
} __attribute__((aligned(16)));

/* One GS packet qword as two doublewords (data, register) or four words */
typedef union KeQw {
    u64 d[2];
    u32 w[4];
} KeQw;

/* Strip state shared by KeThBP_MkGifPk and its stages (0x40 bytes of scratch from op_spr_alloc) */
typedef struct KeStrip {
    KeQw *pkt;      /* 0x00: packet write pointer */
    u8 *cur;        /* 0x04: current segment (0x30 bytes each) */
    u8 pad8[0xC];
    s32 stride;     /* 0x14: 0x30, or -0x30 for a trail drawn backwards */
    u8 *start;      /* 0x18: packet pointer at entry */
    s32 left;       /* 0x1C: segments left in the current run */
    KeQw *tagAt;    /* 0x20 */
    s32 pad24;
    s32 count0;     /* 0x28: first run (up to the end of the ring) */
    s32 count1;     /* 0x2C: second run (from the other end of the ring) */
    u8 *src0;       /* 0x30 */
    u8 *src1;       /* 0x34 */
    s32 clip;       /* 0x38: clip flags of the last three points */
} KeStrip;

VU0_CHECK_OFFSET(KeThCfg, colorSteps, 0x10);
VU0_CHECK_OFFSET(KeThCfg, widthStep, 0x1C);
VU0_CHECK_OFFSET(KeThCfg, inner, 0x30);
VU0_CHECK_OFFSET(KeThCfg, narrow, 0x38);
VU0_CHECK_OFFSET(KeThVtx, thinning, 0x1C);
VU0_CHECK_OFFSET(KeThBP, age, 0x30);
VU0_CHECK_OFFSET(KeStrip, cur, 4);
VU0_CHECK_OFFSET(KeStrip, stride, 0x14);
VU0_CHECK_OFFSET(KeStrip, left, 0x1C);
VU0_CHECK_OFFSET(KeStrip, clip, 0x38);

/* A ribbon is five vertices wide: the outer edge with alpha 0, an inner edge, the centre line, and the same two on the other
 * side. The stages below share the VU0 registers (a KeRibbon in the C version):
 *   KE_STRIP_SETUP(cam, cfg, size, tint, tags)  cam = 4x4 screen matrix, cfg = KeThCfg with the colours and their change per
 *                                           point, size = factors for x and y of the width, tint = four colour factors
 *   KE_STRIP_AGE_COLORS(bp)                 start colours and width as they are bp->age points further on
 *   KE_STRIP_LOAD_FIRST(p), _SECOND(p)      the first two points of the ribbon
 *   KE_STRIP_START(s, tags)                 the pointed start: 6 vertices, 0xD0 bytes at s->pkt. Projects the first two points and the
 *                                           one at s->cur, and moves both pointers on
 *   KE_STRIP_BODY(s, tags)                  one segment of 10 vertices, 0x150 bytes, for each of the s->left points at s->cur
 *   KE_STRIP_END(s, tags)                   the pointed end: 6 vertices. The caller moves s->pkt
 * tags[1] is the GIF tag of a segment, tags[2] that of both ends. A vertex is a colour and a position (GS packed mode); ADC, the bit
 * that stops drawing, is set while one of the last points is off the screen (s->clip holds four flag bits per point). */
/* The VU0 registers that the stages of a ribbon share */
typedef struct KeRibbon {
    Vu0Vec cam[4];          /* $vf1-$vf4 */
    Vu0Vec center, edge;    /* $vf5, $vf6: colours 0..255 of the centre line and of the inner edges */
    Vu0Vec center_step, edge_step; /* $vf8, $vf9: their change per point */
    Vu0Vec tint;            /* $vf17: colour factors 0..1 */
    float size[2];          /* $vf7.xy */
    float inner;            /* $vf7.w: distance of the inner edge from the centre line, 1 = the outer edge */
    float narrow;           /* $vf10.z: how much KeThVtx.thinning takes from the width */
    float width;            /* $vf21.x */
    float width_step;       /* $vf16.w */
    Vu0Vec p[2];            /* $vf11, $vf12: the last two points; projected from KE_STRIP_START on */
    Vu0Vec dir;             /* $vf14: direction between them on the screen */
    Vu0Vec offset;          /* $vf15: from the centre line to the outer edge at p[0] */
    float inv_w;            /* $vf21.y: 1 / w of p[1] */
} KeRibbon;

static KeRibbon ke_ribbon;

/* Sticky VU0 status bits of a screen test: 0x40 if one of x, y, w - 1, 4096 - x and 4096 - y is 0, 0x80 if one is negative */
static inline int vu0m_screen_flags(Vu0Vec p)
{
    float d[5];
    int i, flags = 0;

    d[0] = p.f[0];
    d[1] = p.f[1];
    d[2] = p.f[3] - 1.0f;
    d[3] = 4096.0f - p.f[0];
    d[4] = 4096.0f - p.f[1];
    for (i = 0; i < 5; i++) {
        flags |= d[i] < 0.0f ? 0x80 : d[i] == 0.0f ? 0x40 : 0;
    }
    return flags;
}

/* GS XYZF2 in packed mode: x and y with 4 fraction bits, z and w as integers */
static inline Vu0Vec vu0m_pack_xyzf(Vu0Vec p)
{
    Vu0Vec out = vu0m_ftoiv(p, 0, 4), xy = vu0m_ftoiv(p, 4, 2);

    out.i[0] = xy.i[0];
    out.i[1] = xy.i[1];
    return out;
}

/* v.xy / length; the other lanes are 0 */
static inline Vu0Vec vu0m_unit_xy(Vu0Vec v)
{
    float inv = vu0m_div(1.0f, vu0m_len_xy(v));

    return vu0m_vec(v.f[0] * inv, v.f[1] * inv, 0.0f, 0.0f);
}

/* the projected point (x / w, y / w, z / w, w), *inv_w = 1 / w */
static inline Vu0Vec vu0m_ribbon_project(Vu0Vec v, float *inv_w)
{
    v = vu0m_xform(ke_ribbon.cam, v.f[0], v.f[1], v.f[2], v.f[3]);
    *inv_w = vu0m_div(1.0f, v.f[3]);
    return vu0m_scalev(v, *inv_w, 3);
}

/* the vertex color * tint at p + offset * k. *clip gets the screen flags of the vertex; any flag in it sets ADC. */
static inline Vu0Vec *vu0m_ribbon_vertex(Vu0Vec *out, Vu0Vec color, int visible, Vu0Vec p, Vu0Vec offset, float k, s32 *clip)
{
    p = vu0m_addv(p, vu0m_scalev(offset, k, 2), 2);
    *clip |= vu0m_screen_flags(p);
    out[0] = vu0m_ftoiv(vu0m_mulv(color, ke_ribbon.tint, 4), 0, 4);
    if (!visible) {
        out[0].i[3] = 0;
    }
    out[1] = vu0m_pack_xyzf(p);
    if (*clip) {
        out[1].i[3] = -0x8000; /* ADC */
    }
    return out + 2;
}

/* To the point next, 1 / w = inv_w: the offset of the outer edge at p[1], at right angles to the mean direction of both sides */
static inline Vu0Vec vu0m_ribbon_turn(Vu0Vec next, float inv_w, float width)
{
    KeRibbon *r = &ke_ribbon;
    Vu0Vec dir = vu0m_unit_xy(vu0m_subv(next, r->p[1], 2));
    Vu0Vec mean = vu0m_unit_xy(vu0m_addv(r->dir, dir, 2));

    width *= r->inv_w;
    r->dir = dir;
    r->inv_w = inv_w;
    return vu0m_vec(mean.f[1] * width * r->size[0], -mean.f[0] * width * r->size[1], 0.0f, 0.0f);
}

static inline void vu0m_ribbon_step(Vu0Vec *color, Vu0Vec step)
{
    *color = vu0m_clampv(vu0m_addv(*color, step, 4), 0.0f, 255.0f, 4);
}

static inline void vu0m_ribbon_setup(const void *cam, const KeThCfg *cfg, const float *size, const void *tint)
{
    KeRibbon *r = &ke_ribbon;
    int i;

    vu0m_load4(r->cam, cam);
    for (i = 0; i < 4; i++) {
        r->center.f[i] = cfg->colors[i];
        r->edge.f[i] = cfg->colors[4 + i];
        r->center_step.f[i] = (s8)cfg->colorSteps[i];
        r->edge_step.f[i] = (s8)cfg->colorSteps[4 + i];
    }
    r->tint = vu0m_clampv(vu0m_load(tint), 0.0f, 1.0f, 4);
    r->size[0] = size[0];
    r->size[1] = size[1];
    r->inner = cfg->inner;
    r->narrow = cfg->narrow;
    r->width = cfg->width;
    r->width_step = cfg->widthStep;
}

static inline void vu0m_ribbon_age(float points)
{
    KeRibbon *r = &ke_ribbon;

    vu0m_ribbon_step(&r->center, vu0m_scalev(r->center_step, points, 4));
    vu0m_ribbon_step(&r->edge, vu0m_scalev(r->edge_step, points, 4));
    r->width = vu0m_max(r->width + r->width_step * points, 0.0f);
}

static inline void vu0m_ribbon_start(KeStrip *s, const void *tag)
{
    KeRibbon *r = &ke_ribbon;
    const KeThVtx *cur = (const KeThVtx *)s->cur;
    Vu0Vec *out = (Vu0Vec *)s->pkt, next, off;
    float inv_w;
    s32 clip = 0;

    r->p[0] = vu0m_ribbon_project(r->p[0], &inv_w);
    r->p[1] = vu0m_ribbon_project(r->p[1], &r->inv_w);
    next = vu0m_ribbon_project(vu0m_load(cur->pos), &inv_w);
    r->dir = vu0m_unit_xy(vu0m_subv(r->p[1], r->p[0], 2));
    r->width = vu0m_max(r->width + r->width_step, 0.0f);
    off = vu0m_ribbon_turn(next, inv_w, r->width * (1.0f - cur->thinning * r->narrow));

    out[0] = vu0m_load(tag);
    out[1] = vu0m_ftoiv(vu0m_mulv(r->edge, r->tint, 4), 0, 4);
    out[1].i[3] = 0;
    out[2] = vu0m_pack_xyzf(r->p[0]); /* the tip; ADC is left alone, a strip draws nothing before its third vertex */
    clip = vu0m_screen_flags(r->p[0]) << 4 | vu0m_screen_flags(r->p[1]) | vu0m_screen_flags(next) >> 4;
    out += 3;
    vu0m_ribbon_step(&r->edge, r->edge_step);
    vu0m_ribbon_step(&r->center, r->center_step);
    out = vu0m_ribbon_vertex(out, r->edge, 0, r->p[1], off, 1.0f, &clip);
    out = vu0m_ribbon_vertex(out, r->edge, 1, r->p[1], off, r->inner, &clip);
    out = vu0m_ribbon_vertex(out, r->center, 1, r->p[1], off, 0.0f, &clip);
    out = vu0m_ribbon_vertex(out, r->edge, 1, r->p[1], off, -r->inner, &clip);
    out = vu0m_ribbon_vertex(out, r->edge, 0, r->p[1], off, -1.0f, &clip);
    r->offset = off;
    r->p[0] = r->p[1];
    r->p[1] = next;
    s->clip = clip;
    s->cur += s->stride;
    s->pkt = (KeQw *)out;
}

/* Unlike the start, the original does not add width_step here: the width factor stays the same for all segments. */
static inline void vu0m_ribbon_body(KeStrip *s, const void *tag)
{
    KeRibbon *r = &ke_ribbon;
    Vu0Vec *out = (Vu0Vec *)s->pkt;
    s32 clip = s->clip;

    for (; s->left > 0; s->left--, s->cur += s->stride) {
        const KeThVtx *cur = (const KeThVtx *)s->cur;
        Vu0Vec edge = r->edge, center = r->center, off, next;
        float inv_w, k;
        int i;

        next = vu0m_ribbon_project(vu0m_load(cur->pos), &inv_w);
        clip = (clip & 0xCCC) << 4 | vu0m_screen_flags(next) >> 4;
        off = vu0m_ribbon_turn(next, inv_w, r->width * (1.0f - cur->thinning * r->narrow));
        vu0m_ribbon_step(&r->edge, r->edge_step);
        vu0m_ribbon_step(&r->center, r->center_step);
        *out++ = vu0m_load(tag);
        for (i = 0; i < 5; i++) {
            int inside = i > 0 && i < 4;

            k = (i == 0 ? 1.0f : i == 4 ? -1.0f : i == 2 ? 0.0f : i == 1 ? r->inner : -r->inner);
            out = vu0m_ribbon_vertex(out, i == 2 ? center : edge, inside, r->p[0], r->offset, k, &clip);
            out = vu0m_ribbon_vertex(out, i == 2 ? r->center : r->edge, inside, r->p[1], off, k, &clip);
        }
        r->offset = off;
        r->p[0] = r->p[1];
        r->p[1] = next;
    }
    s->clip = clip;
    s->pkt = (KeQw *)out;
}

static inline void vu0m_ribbon_end(KeStrip *s, const void *tag)
{
    KeRibbon *r = &ke_ribbon;
    Vu0Vec *out = (Vu0Vec *)s->pkt;
    s32 clip = s->clip, own = 0;

    *out++ = vu0m_load(tag);
    out = vu0m_ribbon_vertex(out, r->edge, 0, r->p[1], r->offset, 0.0f, &own); /* the tip looks at its own flags only */
    clip |= own;
    vu0m_ribbon_step(&r->edge, r->edge_step);
    vu0m_ribbon_step(&r->center, r->center_step);
    out = vu0m_ribbon_vertex(out, r->edge, 0, r->p[0], r->offset, 1.0f, &clip);
    out = vu0m_ribbon_vertex(out, r->edge, 1, r->p[0], r->offset, r->inner, &clip);
    out = vu0m_ribbon_vertex(out, r->center, 1, r->p[0], r->offset, 0.0f, &clip);
    out = vu0m_ribbon_vertex(out, r->edge, 1, r->p[0], r->offset, -r->inner, &clip);
    vu0m_ribbon_vertex(out, r->edge, 0, r->p[0], r->offset, -1.0f, &clip);
}

#define KE_STRIP_SETUP(cam, cfg, size, tint, tags) vu0m_ribbon_setup(cam, (const KeThCfg *)(cfg), (const float *)(size), tint)
#define KE_STRIP_AGE_COLORS(bp) vu0m_ribbon_age((bp)->age)
#define KE_STRIP_LOAD_FIRST(point) (ke_ribbon.p[0] = vu0m_load(point))
#define KE_STRIP_LOAD_SECOND(point) (ke_ribbon.p[1] = vu0m_load(point))
#define KE_STRIP_START(s, tags) vu0m_ribbon_start(s, &(tags)[2])
#define KE_STRIP_BODY(s, tags) vu0m_ribbon_body(s, &(tags)[1])
#define KE_STRIP_END(s, tags) vu0m_ribbon_end(s, &(tags)[2])

/* ---- bodies of the KeVu0* functions ---- */

/* The leaves below keep the original's `sqc2; jr $ra; nop` ending.  The original source wrote each body as a single
 * multi-instruction asm block, which gcc never moves into a delay slot; with one statement per instruction gcc would
 * fill the jr delay slot with the last store, so every leaf ends in an explicit MIPS_NOP() that takes the slot. */
/*   KE_MAX_XY(v)                    v.x = max(v.x, v.y)
 *   KE_COPY_XY(dst, src)            BUG: stores the left-over $vf31 instead of dst.xy = src.xy, as the C version does. Nobody calls it
 *   KE_COPY_XYZ(dst, src)           dst.xyz = src.xyz
 *   KE_SCALE_XYZ(dst, src, k), _XY  dst.xyz = src.xyz * k, dst.w = src.w
 *   KE_ADD_XY(dst, a, b), _XYZ      dst.xy = a.xy + b.xy, KE_SUB_ the difference
 *   KE_PACK_LOAD(p)                 takes the screen point p and packs it for the GS (XYZF2) in $vf2
 *   KE_PACK_LOAD_SUM(p, offset)     the same for p.xy + offset.xy in $vf31
 *   KE_CLIP_XY(in, out, flag)       flag = nonzero if the point $vf<in> is not inside 0..4096 in x and y or has w <= 1
 *   KE_PACK_SET_ADC(out, flag)      sets ADC, the bit that stops drawing, in $vf<out>. flag is overwritten
 *   KE_PACK_STORE(out, dst)         dst = $vf<out>
 *   KE_NORMALIZE_XY(dst, src)       dst.xy = src.xy / length; dst.zw is left over
 *   KE_PERSPECTIVE(flag, dst, m, v) dst = m * v with x, y, z divided by w; flag as in KE_CLIP_XY
 *   KE_PACK_PERSPECTIVE(dst, src)   dst = src with x, y, z divided by w, packed for the GS
 *   KE_SQRT_Y(r, v)                 r = square root of v.y
 *   KE_LENGTH_XYZ_TO(out, v)        out.x = |v.xyz|, the rest of out is left over
 *   KE_LENGTH_XY(r, v)              r = |v.xy| */
static inline int vu0m_ke_perspective(void *dst, const void *m, const void *v)
{
    Vu0Vec row[4], p = vu0m_load(v);

    vu0m_load4(row, m);
    p = vu0m_xform(row, p.f[0], p.f[1], p.f[2], p.f[3]);
    p = vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3);
    vu0m_store(dst, p);
    return vu0m_screen_flags(p);
}

static inline void vu0m_ke_pack_perspective(void *dst, const void *src)
{
    Vu0Vec p = vu0m_load(src);

    vu0m_store(dst, vu0m_pack_xyzf(vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3)));
}

#define KE_MAX_XY(v) ((v)->f[0] = vu0m_max((v)->f[0], (v)->f[1]))
#define KE_COPY_XY(dst, src) vu0m_store2(dst, vu0m_load(src))
#define KE_COPY_XYZ(dst, src) vu0m_store3(dst, vu0m_load(src))
#define KE_SCALE_XYZ(dst, src, k) vu0m_scale(dst, src, k, 3)
#define KE_SCALE_XY(dst, src, k) vu0m_scale(dst, src, k, 2)
#define KE_ADD_XY(dst, a, b) vu0m_store2(dst, vu0m_addv(vu0m_load(a), vu0m_load(b), 2))
#define KE_ADD_XYZ(dst, a, b) vu0m_store3(dst, vu0m_addv(vu0m_load(a), vu0m_load(b), 3))
#define KE_SUB_XY(dst, a, b) vu0m_store2(dst, vu0m_subv(vu0m_load(a), vu0m_load(b), 2))
#define KE_SUB_XYZ(dst, a, b) vu0m_store3(dst, vu0m_subv(vu0m_load(a), vu0m_load(b), 3))
#define KE_PACK_LOAD(p) (vu0_regs.vf[1] = vu0m_load(p), vu0_regs.vf[2] = vu0m_pack_xyzf(vu0_regs.vf[1]))
#define KE_PACK_LOAD_SUM(p, offset) \
    (vu0_regs.vf[1] = vu0m_addv(vu0m_load(p), vu0m_load(offset), 2), vu0_regs.vf[31] = vu0m_pack_xyzf(vu0_regs.vf[1]))
#define KE_CLIP_XY(in, out, flag) ((flag) = vu0m_screen_flags(vu0_regs.vf[in]))
#define KE_PACK_SET_ADC(out, flag) (vu0_regs.vf[out].i[3] = -0x8000)
#define KE_PACK_STORE(out, dst) vu0m_store(dst, vu0_regs.vf[out])
#define KE_NORMALIZE_XY(dst, src) vu0m_store(dst, vu0m_unit_xy(vu0m_load(src)))
#define KE_PERSPECTIVE(flag, dst, m, v) ((flag) = vu0m_ke_perspective(dst, m, v))
#define KE_PACK_PERSPECTIVE(dst, src) vu0m_ke_pack_perspective(dst, src)
#define KE_SQRT_Y(r, v) ((r) = vu0m_sqrt((v)->f[1]))
#define KE_LENGTH_XYZ_TO(out, v) ((out)->f[0] = vu0m_len3(v))
#define KE_LENGTH_XY(r, v) ((r) = vu0m_len_xy(vu0m_load(v)))

/* ---- haze sprite (KeHaze_InitDrawRegs, KeHaze_MkGifPk) ---- */

typedef struct KeTestPacket {
    u32 data[2];
    u64 reg;
} KeTestPacket;

typedef struct HazeSetup {
    u64 setupTag[2];
    GsAdPacket tex0;
    GsAdPacket test;
    GsAdPacket alpha;
    GsAdPacket clamp;
    u64 spriteTag[2];
    u64 restoreTag[2];
    KeTestPacket restoreTest;
    s32 origin[4];
} HazeSetup;

VU0_CHECK_OFFSET(KeHazeArg, color, 0x10);
VU0_CHECK_OFFSET(KeHazeArg, offset, 0x30);
VU0_CHECK_OFFSET(KeHazeArg, width, 0x58);
VU0_CHECK_OFFSET(HazeSetup, restoreTag, 0x60);
VU0_CHECK_OFFSET(HazeSetup, origin, 0x80);

/* The sprite is a fan of 8 triangles that shows the picture behind it, moved and scaled. KE_HAZE_SETUP holds what KE_HAZE_DRAW needs
 * in VU0 registers (a KeHazeRegs in the C version). The draw changes them, so each sprite needs both:
 *   KE_HAZE_SETUP(buf, proj, m, arg)     buf = HazeSetup with the GS packet around the fan, proj = projection matrix, m = screen matrix
 *   KE_HAZE_DRAW(clip, arg, out, pos)    0x260 bytes at out and the projected centre in pos; clip = 0, or 0x80 and nothing is written
 *                                        if the sprite is not wholly on the screen
 * arg->offset: x, y move and z scales the picture, bit 0 of the fourth lane keeps the alpha of the rim (otherwise 0). */
typedef struct KeHazeRegs {
    HazeSetup setup;        /* $vf25, $vf27, $vf29, $vf21, $vf14, $vf20, $vf9, $vf3 */
    Vu0Vec m[4];            /* $vf4-$vf7 */
    float origin[2];        /* $vf11: pixel of the picture that is texel 0 */
    float move[2];          /* $vf1 */
    float zoom[2];          /* $vf18 */
    float radius[2];        /* $vf17.x, $vf15.y */
} KeHazeRegs;

static KeHazeRegs ke_haze;

static inline void vu0m_haze_setup(const HazeSetup *setup, const Vec4 *proj, const void *m, const KeHazeArg *arg)
{
    float scale[2];
    int i;

    scale[0] = proj[0].x;
    scale[1] = proj[1].y;
    ke_haze.setup = *setup;
    vu0m_load4(ke_haze.m, m);
    ke_haze.radius[0] = arg->width;
    ke_haze.radius[1] = arg->height;
    for (i = 0; i < 2; i++) {
        ke_haze.origin[i] = setup->origin[i] * 0.0625f;
        ke_haze.move[i] = scale[i] * arg->offset[i];
        ke_haze.zoom[i] = scale[i] * arg->offset[2];
        ke_haze.radius[i] *= scale[i];
    }
}

static inline int vu0m_haze_draw(const KeHazeArg *arg, void *packet, void *pos)
{
    /* directions of the rim, with the first one again to close the fan */
    static const s8 rim[9][2] = { { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }, { 0, 1 } };
    KeHazeRegs *h = &ke_haze;
    Vu0Vec *out = packet, p, v, st, color = vu0m_load(arg->color);
    float q, dx, dy, k;
    int i, flags;

    p = vu0m_xform(h->m, arg->pos[0], arg->pos[1], arg->pos[2], arg->pos[3]);
    q = vu0m_div(1.0f, p.f[3]);
    p = vu0m_scalev(p, q, 3);
    for (i = 0; i < 2; i++) {
        h->radius[i] *= q;
        h->origin[i] += h->move[i] * q;
        if (p.f[i] - h->radius[i] < 0.0f || 4096.0f - 2.0f * h->radius[i] - (p.f[i] - h->radius[i]) < 0.0f) {
            return 0x80;
        }
    }
    if (p.f[3] - 1.0f < 0.0f) {
        return 0x80;
    }
    __builtin_memcpy(&flags, &arg->offset[3], 4);
    __builtin_memcpy(out, h->setup.setupTag, 0x60);
    __builtin_memcpy(out + 0x24, h->setup.restoreTag, 0x20);
    st = vu0m_vec(0.0f, 0.0f, 1.0f, 0.0f);
    st.f[0] = (p.f[0] - h->origin[0]) * (1.0f / 1024.0f);
    st.f[1] = (p.f[1] - h->origin[1]) * (1.0f / 1024.0f);
    color = vu0m_ftoiv(color, 0, 4);
    v = vu0m_ftoiv(p, 4, 3);
    v.i[3] = 0;
    out[6] = st;
    out[7] = color;
    out[8] = v;
    if (!(flags & 1)) {
        color.i[3] = 0;
    }
    for (i = 0, out += 9; i < 9; i++, out += 3) {
        k = rim[i][0] && rim[i][1] ? 0.70710676f : 1.0f; /* 45 degrees */
        dx = rim[i][0] * k;
        dy = rim[i][1] * k;
        v = p;
        v.f[0] += dx * h->radius[0];
        v.f[1] += dy * h->radius[1];
        st.f[0] = (v.f[0] - h->origin[0] + dx * h->zoom[0] * q) * (1.0f / 1024.0f);
        st.f[1] = (v.f[1] - h->origin[1] + dy * h->zoom[1] * q) * (1.0f / 1024.0f);
        v = vu0m_ftoiv(v, 4, 3);
        v.i[3] = 0;
        out[0] = st;
        out[1] = color;
        out[2] = v;
    }
    vu0m_store(pos, p);
    return 0;
}

#define KE_HAZE_SETUP(buf, proj, m, arg) vu0m_haze_setup(buf, (const Vec4 *)(proj), m, arg)
#define KE_HAZE_DRAW(clip, arg, out, pos) ((clip) = vu0m_haze_draw(arg, out, pos))

#endif
