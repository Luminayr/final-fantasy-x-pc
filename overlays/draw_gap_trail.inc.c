/* Draw a gap-aware trail as a three-vertex cross-section per sample (9194:0x01B08A78, 9647:0x01B08368). */
#include "vu0.h"
#include "ffx/yi_image.h"
#include "trail_effect.h"
#include "vu0_overlay.h"

typedef struct {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec;
typedef Vec Matrix[4];
/* Each connected pair of samples emits two adjacent quads sharing the center edge. */
typedef struct {
    u32 colors[4];
    u16 index[4];
    u32 secondColors[4];
    u16 secondIndex[4];
} QuadPair;
extern u8 GAP_TRAIL_HEADER[];
extern void *D_01B00048;
extern Matrix D_01B00980, D_01B00A00, D_01B009C0;
extern void QUERY_TRAIL(TrailQuery *);
extern void *op1_md_draw(OmdH *, TrailDraw *);

/* Half-width direction perpendicular to the XZ tangent from prev to next. */
static inline void section(Vec *delta, Vec *side, const Vec *next, const Vec *prev)
{
    u32 tmp;
    OVL_TRAIL_SIDE(side, delta, prev, next, tmp);
}

void DRAW_GAP_TRAIL(TrailEffect *e, int unused)
{
    Vec tip, prev, next, delta, side, center, edge, older;
    TrailQuery q;
    Matrix world, view, override;
    int counts[2];
    TrailDraw draw;
    TrailRing *trail;
    OmdH *h;
    Vec *verts;
    TrailPrim *group;
    QuadPair *faces;
    int vi;
    Vec *cursor;
    Vec *out0;

    int left;
    u32 centerColor;

    u32 edgeColor;
    /* Pinning out1 to fp also put the previous sample in fp, corrupting the strip. */
    Vec *out1;
    Vec *firstPoint;
    Vec *worldPtr, *viewPtr, *prevPtr;
    int c0;
    Vec *nextPtr;
    trail = &e->trail->ring;
    if (trail->count < 2)
        return;
    q.ring = trail;
    QUERY_TRAIL(&q);
    sceVu0CopyVector(&tip, e->tip->world[3]);
    worldPtr = world;
    sceVu0MulMatrix(worldPtr, D_01B00A00, trailWorldMatrix(e));
    viewPtr = view;
    sceVu0MulMatrix(viewPtr, D_01B00980, trailWorldMatrix(e));
    {
        Vec *pp = &prev;
        prevPtr = pp;
    }
    {
        float f100;
        float f1_0;
        h = (OmdH *)GAP_TRAIL_HEADER;
        {
            OmdH *h0 = (OmdH *)GAP_TRAIL_HEADER;
            u32 cnt = trail->count;
            uptr mask;
            uptr fp_raw;
            int vc;
            OmdH *h1;
            TrailPrim *g_v0;
            u32 pa;
            u32 va;
            u8 alpha_v;
            u16 pc1;
            TrailPrim *g0;
            s8 pt;
            volatile OmdH *h2; /* DEBT(FAKE): volatile pointer only steers OmdH field store order */
            TrailPrim *g1;
            mask = ~(uptr)15u;
            fp_raw = (uptr)&h0->prim + 15;
            vc = cnt << 1;
            firstPoint = (Vec *)(fp_raw & mask);
            vc += cnt;
            verts = firstPoint;
            {
                s32 off = ((s32)(s16)vc) << 4;
                h1 = (OmdH *)GAP_TRAIL_HEADER;
                g_v0 = (TrailPrim *)((u8 *)firstPoint + off);
            }
            group = g_v0;
            pa = (u8 *)g_v0 - (u8 *)h1;
            alpha_v = 0x44;
            va = (u8 *)firstPoint - (u8 *)h1;
            h1->blend.bytes.alpha = alpha_v;
            pc1 = 1;
            g0 = group;
            pt = 4;
            *((s32 *)&((OmdH *)GAP_TRAIL_HEADER)->flag) = 0;
            faces = (QuadPair *)(g0 + 1);
            f100 = 100.0f;
            h2 = (OmdH *)GAP_TRAIL_HEADER;
            f1_0 = 1.0f;
            h2->blend.bytes.alphafix = 0;
            h2->va = va;
            h2->na = 0;
            h2->vna = 0;
            h2->vc = vc;
            h2->pc = pc1;
            h2->nc = 0;
            h2->pa = pa;
            g1 = group;
            g1->ptype = pt;
            g1->flag = 0;
            {
                TrailEffect *e0;
                float op;
                TrailEffect *e2;
                int c1;
                u32 rgb;
                u32 alpha;
                TrailPrim *g2;
                e0 = e;
                g1->pc = 0;
                op = e0->gapOpacity;
                e2 = e;
                op = op * f100;
                c1 = q.count[1];
                rgb = e2->center;
                edgeColor = e0->edge;
                alpha = (u32)(s32)op;
                counts[1] = c1;
                g2 = group;
                c0 = q.count[0];
                edge.w = f1_0;
                alpha <<= 24;
                g2->tex0 = 0;
                c0 -= 1;
                centerColor = rgb | alpha;
                counts[0] = c0;
            }
        }
    }
    cursor = (Vec *)q.points[0];
    {

        Vec *p1 = prevPtr;
        VU0_COPY_VEC_VF31(p1, cursor);
    }
    {
        int *sizes;
        Vec *out2;
        TrailDraw *drawPtr;
        Vec *deltaPtr, *sidePtr, *centerPtr;
        int span;
        Vec *edgePtr, *olderPtr;
        {
            Vec *cp = &center;
            int *sz = counts;
            Vec *sp_;
            centerPtr = cp;
            sp_ = &side;
            {
                Vec *vp = verts;
                Vec *dp;
                Vec *ep;
                dp = &delta;
                ep = &edge;
                sizes = sz;
                sidePtr = sp_;
                left = c0;
                deltaPtr = dp;
                {
                    Vec *op = &older;
                    TrailDraw *drp;
                    u_long128 z0;
                    Vec *o2;
                    int spn;
                    edgePtr = ep;
                    drp = &draw;
                    z0 = 0;
                    o2 = vp + 2;
                    spn = 1;
                    olderPtr = op;
                    drawPtr = drp;
                    nextPtr = &next;
                    *((u_long128 *)&delta) = z0;
                    cursor++;
                      out2 = o2;
                         out1 = vp + 1;
                    span = spn;
                    out0 = vp + 3;
                    vi = 3;
                }
            }
        }
spin:
        if (left <= 0) {
            cursor = (Vec *)q.points[1];
            goto spin; /* DEBT(GOTO): polling loop; structured while likely original */
        }
        goto first; /* DEBT(GOTO): rotated loop entry; structured loop likely original */
        do {
            do {
                {
                    Vec *o2m = out0 + 2;
                    out1 = out0 + 1;
                    out2 = o2m;
                }
main:
                sceVu0CopyVector(nextPtr, cursor);
                {
                    Vec *sp_ = sidePtr;
                    Vec *dp_ = deltaPtr;
                    Vec *pp_ = prevPtr;
                    section(dp_, sp_, nextPtr, pp_);
                }
                if (older.w <= 0.98f && prev.w <= 0.98f) {
                    u16 i_m2 = vi - 2;
                    u16 i_p1 = vi + 1;
                    u16 i_m1 = vi - 1;
                    u16 i_p2 = vi + 2;
                    u16 i_m3;
                    TrailPrim *gp;
                    u16 pc;
                    *((volatile u16 *)&faces->index[1]) = i_m2;
                    i_m3 = vi - 3;
                    *((volatile u16 *)&faces->index[3]) = i_p1;
                    *((volatile u16 *)&faces->secondIndex[1]) = i_m1;
                    *((volatile u16 *)&faces->secondIndex[3]) = i_p2;
                    *((volatile u16 *)&faces->index[2]) = vi;
                    *((volatile u16 *)&faces->secondIndex[2]) = vi;
                    *((volatile u32 *)&faces->secondColors[2]) = centerColor;
                    *((volatile u16 *)&faces->secondIndex[0]) = i_m3;
                    *((volatile u16 *)&faces->index[0]) = i_m3;
                    gp = group;
                    faces->secondColors[0] = centerColor;
                    pc = gp->pc;
                    *((volatile u32 *)&faces->colors[2]) = centerColor;
                    pc += 2;
                    *((volatile u32 *)&faces->colors[0]) = centerColor;
                    faces->secondColors[3] = edgeColor;
                    faces->secondColors[1] = edgeColor;
                    faces->colors[3] = edgeColor;
                    faces->colors[1] = edgeColor;
                    gp->pc = pc;
                    faces++;
                }
                goto bottom; /* DEBT(GOTO): rotated loop branch; structured if/else likely original */
first:
                sceVu0CopyVector(nextPtr, cursor);
                {
                    Vec *sp_ = sidePtr;
                    Vec *dp_ = deltaPtr;
                    Vec *pp_ = prevPtr;
                    section(dp_, sp_, nextPtr, pp_);
                }
                center.x = prev.x;
                center.z = prev.z;
                center.w = prev.w;
                center.y = prev.y - 0.1f;
                sceVu0CopyVector(firstPoint, centerPtr);
                edge.y = center.y;
                edge.x = center.x + side.x * 4.0f * (1.0f - prev.w);
                edge.z = center.z + side.z * 4.0f * (1.0f - prev.w);
                sceVu0CopyVector(out1, edgePtr);
                edge.x = center.x - side.x * 4.0f * (1.0f - prev.w);
                edge.z = center.z - side.z * 4.0f * (1.0f - prev.w);
                sceVu0CopyVector(out2, edgePtr);
                goto tail; /* DEBT(GOTO): rotated loop branch; structured if/else likely original */
bottom:
                {
                    float py = prev.y;
                    Vec *a0_o = out0;
                    float c01 = 0.1f;
                    float px = prev.x;
                    float pz;
                    Vec *a1_c;
                    out0 += 3;
                    py -= c01;
                    pz = prev.z;
                    a1_c = centerPtr;
                    vi += 3;
                    center.x = px;
                    center.z = pz;
                    center.w = prev.w;
                    center.y = py;
                    sceVu0CopyVector(a0_o, a1_c);
                }
                edge.y = center.y;
                edge.x = center.x + side.x * 4.0f * (1.0f - prev.w);
                edge.z = center.z + side.z * 4.0f * (1.0f - prev.w);
                sceVu0CopyVector(out1, edgePtr);
                edge.x = center.x - side.x * 4.0f * (1.0f - prev.w);
                edge.z = center.z - side.z * 4.0f * (1.0f - prev.w);
                sceVu0CopyVector(out2, edgePtr);
tail:
                sceVu0CopyVector(olderPtr, prevPtr);
                cursor++;
                sceVu0CopyVector(prevPtr, nextPtr);

            } while (--left > 0);
            {

                Vec *o2e = out0 + 2;
                out1 = out0 + 1;
                out2 = o2e;
            }
            goto check_span; /* DEBT(GOTO): rotated loop entry; structured loop likely original */
            do {
                {
                    int sp_i = span;
                    sp_i++;
                    span = sp_i;
                }
check_span:
                {

                    int s = span;
                    if (s >= 2)
                        goto last; /* DEBT(GOTO): rotated loop exit; structured loop likely original */
                    cursor = (Vec *)q.points[1];
                    left = *(int *)((u8 *)sizes + (s << 2));
                    if (left > 0) {
                        span = s + 1;
                        goto main; /* DEBT(GOTO): rotated loop back-edge; structured loop likely original */
                    }
                }
            } while (1);
        } while (1);
last:
        sceVu0CopyVector(nextPtr, cursor);
        section(deltaPtr, sidePtr, nextPtr, prevPtr);
        if (older.w <= 0.98f && prev.w <= 0.98f) {
            u16 i_m3 = vi - 3;
            u16 i_m2 = vi - 2;
            u16 i_p2 = vi + 2;
            u16 i_p1 = vi + 1;
            u16 i_m1 = vi - 1;
            TrailPrim *gp;
            u16 pc;
            *((volatile u16 *)&faces->index[1]) = i_m2;
            *((volatile u16 *)&faces->index[3]) = i_p1;
            *((volatile u16 *)&faces->secondIndex[0]) = i_m3;
            faces->secondIndex[1] = i_m1;
            faces->secondIndex[3] = i_p2;
            faces->index[0] = i_m3;
            faces->secondIndex[2] = vi;
            faces->index[2] = vi;
            *((volatile u32 *)&faces->colors[0]) = centerColor;
            gp = group;
            faces->colors[1] = edgeColor;
            pc = gp->pc;
            *((volatile u32 *)&faces->secondColors[2]) = centerColor;
            pc += 2;
            *((volatile u32 *)&faces->secondColors[0]) = centerColor;
            *((volatile u32 *)&faces->colors[2]) = centerColor;
            faces->secondColors[1] = edgeColor;
            faces->colors[3] = edgeColor;
            faces->secondColors[3] = edgeColor;
            gp->pc = pc;
            faces++;
        }
        center.x = prev.x;
        center.z = prev.z;
        center.w = prev.w;
        center.y = prev.y - 0.1f;
        sceVu0CopyVector(out0, centerPtr);
        edge.y = center.y;
        edge.x = center.x + side.x * 4.0f * (1.0f - prev.w);
        edge.z = center.z + side.z * 4.0f * (1.0f - prev.w);
        sceVu0CopyVector(out1, edgePtr);
        edge.x = center.x - side.x * 4.0f * (1.0f - prev.w);
        edge.z = center.z - side.z * 4.0f * (1.0f - prev.w);
        sceVu0CopyVector(out2, edgePtr);

        ((TrailPrim *)faces)->ptype = -1;
        {
            u32 fl = 0x404;
            u8 mat = 0x44;
            void *ctx;
            u32 col;
            u32 proj;
            ctx = g_SgPacketPtr;
            col = 0x80808080;
            proj = e->projected;
            draw.flags = fl;
            draw.material = mat;
            {
                Vec *vp = verts;
                void *wp = (Matrix *)worldPtr;
                draw.vertices = vp;
                draw.context = ctx;
                draw.color = col;
                draw.zero1C = 0;
                draw.normals = 0;
                draw.zeroC = 0;
                draw.offset = 0;
                draw.zero40 = 0;
                draw.projection[0] = wp;
            }
            if (proj) {
            sceVu0CopyMatrix(override, viewPtr);
            override[3].z -= 10.0f;
            sceVu0MulMatrix(override, D_01B009C0, override);
            draw.override = &override;
            } else {
                draw.override = 0;
            }
        }
        {

            void *wp;
            void *pkt;
            void *vp;
            OmdH *hp;
            TrailDraw *dp;
            wp = (Matrix *)worldPtr;
            pkt = D_01B00048;
            hp = h;
            vp = (Matrix *)viewPtr;
            dp = drawPtr;
            draw.projection[1] = wp;
            draw.projection[2] = wp;
            draw.light = vp;
            draw.projection[3] = wp;
            draw.packet = pkt;
            {
                void *ret = op1_md_draw(hp, dp);
                u32 e3, e4, e5, e6;
                D_01B00048 = ret;
            }
        }
    }
}