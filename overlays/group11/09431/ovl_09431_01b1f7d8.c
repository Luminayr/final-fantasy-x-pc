/* Draw_09431_01b1f7d8 a trail as a three-vertex cross-section per sample (9431:0x01B1F7D8).
 * Same control-flow skeleton as the 9194/9647 gap trail (overlays/draw_gap_trail.inc.c):
 * a spin reloading counts[0] while it is <= 0, a first-sample copy of the body (placed before the
 * main loop here) joining the loop tail, out1/out2 recomputed at the loop head and on loop exit, and
 * a span switch re-entering the body below the head. The face indices are computed before
 * each pair of quads and reused when the cursor switches to the second span. */
#include "vu0.h"
#include "ffx/yi_image.h"
#include "../../trail_ring.h"
#include "vu0_overlay.h"

typedef struct {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec;
typedef Vec Matrix[4];
typedef struct {
    u8 pad00[0x3E0];
    TrailRing *trail;
    u32 pad3E4;
    float opacity;
    u8 pad3EC[8];
    u32 center, edge;
} TrailEffect_09431;
typedef struct {
    s8 flag, ptype;
    s16 pc;
    u8 tno, timposx, res[2];
    unsigned long long tex0;
} Prim;
typedef struct {
    u32 colors[4];
    u16 index[4];
    u32 secondColors[4];
    u16 secondIndex[4];
} QuadPair;
typedef struct {
    u32 flags;
    void *context;
    u8 material;
    u8 reserved9[3];
    u32 zeroC;
    unsigned long long offset;
    u32 color, zero1C;
    Matrix *projection[4], *light;
    void *packet;
    Vec *vertices;
    void *normals;
    u32 zero40;
    Matrix *override;
    u8 reserved48[0x28]; /* the request block ends 0x70 bytes in: spills follow it at 0x1C0/0x1D0 */
} Draw_09431_01b1f7d8;
extern u8 D_01B2E100[];
extern void *D_01B00048;
extern Matrix D_01B00980, D_01B00AB0, D_01B00A30;
extern void EgoRing_get_spans(TrailQuery *);
struct OpMdDrawReq;
extern void *op1_md_draw(void *a, struct OpMdDrawReq *req);
/* DEBT(TYPE): Pinned caller-saved registers ($2..$7) carry both addresses and
 * integers across scheduled barriers; splitting them into unpinned block locals
 * shifts register selection (e.g. a2->a1 at 0x7a8 for flags, or 200+ insn diffs
 * in the prologue/loop) without adding extra pins. */
typedef union {
    void *p;
    u8 *b;
    uptr up;
    s32 s;
} RegF7D8;

/* Half-width direction perpendicular to the XZ tangent from prev to next. */
static inline void section(Vec *delta, Vec *side, const Vec *next, const Vec *prev)
{
    u32 tmp;
    OVL_TRAIL_SIDE(side, delta, prev, next, tmp);
}

void trail_draw_three_vertex_ribbon(void *arg)
{
    RegF7D8 r2;
    RegF7D8 r3;
    RegF7D8 r4;
    RegF7D8 r5;
    RegF7D8 r6;
    RegF7D8 r7;
    float c100;
    u32 va;
    Vec prev, next, delta, side, center, edge, older;
    TrailQuery q;
    Matrix world, view, spare;
    int counts[2];
    Draw_09431_01b1f7d8 draw;
    TrailRing *trail;
    OmdH *h;
    Vec *cursor;
    Vec *verts;
    TrailEffect_09431 *e;
    Vec *firstPoint;
    Vec *out0;
    u32 edgeColor, centerColor;
    Prim *group;
    QuadPair *faces;
    int left;

    int vi;
    float drop;

    int prevCenter;
    int prevLeft;
    int leftIndex;

    int prevRight;

    int rightIndex;

    e = (TrailEffect_09431 *)arg;
    trail = e->trail;
    if (trail->count < 2)
        return;
    q.ring = trail;
    EgoRing_get_spans(&q);
    {
        void *m980 = D_01B00980;

        {
            void *a2 = m980;
            sceVu0MulMatrix(world, D_01B00AB0, a2);
        }
        {
            void *a1 = D_01B00A30;
            void *a2 = m980;
            sceVu0MulMatrix(view, a1, a2);
        }
    }
    {
        float f1_0;
        OmdH *h0 = (OmdH *)D_01B2E100;
        u32 cnt = trail->count;
        OmdH *h2;
        h = (OmdH *)D_01B2E100;
        r3.up = ~(uptr)0xFFFFu;
        r5.s = cnt << 1;
        r4.up = (uptr)((u8 *)h0->prim + 15);
        r3.up |= 0xfff0u;
        firstPoint = (Vec *)(r4.up & r3.up);
        r5.s += cnt;
        verts = firstPoint;
        {
            s32 off = ((s32)(s16)r5.s) << 4;
            ((OmdH *)D_01B2E100)->flag = 0;
            group = (Prim *)((u8 *)firstPoint + off);
            f1_0 = 1.0f;
        }
        {
            OmdH *h1_loc = (OmdH *)D_01B2E100;
            OmdH *ha;
            u32 pa;
            r4.b = (u8 *)group;
            va = (u32)((u8 *)firstPoint - (u8 *)h1_loc);
            ha = (OmdH *)D_01B2E100;
            pa = (u32)(r4.b - (u8 *)h1_loc);
            r2.s = 0x44;
            r4.s = 1;
            ha->blend.bytes.alpha = (u8)r2.s;
            h2 = (OmdH *)D_01B2E100;
            r7.s = 4;
            h2->pa = pa;
        }
        r3.p = group;
        h2->blend.bytes.alphafix = 0;
        h2->va = va;
        faces = (QuadPair *)((Prim *)r3.p + 1);
        h2->pc = (u16)r4.s;
        h2->vc = r5.s;
        h2->na = 0;
        h2->nc = 0;
        h2->vna = 0;
        ((Prim *)r3.p)->ptype = (s8)r7.s;
        ((Prim *)r3.p)->flag = 0;
        ((Prim *)r3.p)->pc = 0;
        {
            int c0;
            int c1;
            Prim *g2;
            r4.p = e;
            c0 = q.count[0];
            {
                r4.s = ((TrailEffect_09431 *)r4.p)->edge;
                c1 = q.count[1];
                c0 -= 1;
                g2 = group;
                edgeColor = (u32)r4.s;
            }
            edge.w = f1_0;
            counts[0] = c0;
            counts[1] = c1;
            g2->tex0 = 0;
        }
    }
    {
        r6.p = q.points[0];
        cursor = (Vec *)r6.p;
        VU0_COPY_VEC_VF31(&prev, (Vec *)r6.p);
    }
    {
        Vec *out1, *out2;
        int *sizes;
        Draw_09431_01b1f7d8 *drawPtr;
        QuadPair *faces1;
        Vec *nextPtr, *deltaPtr, *sidePtr, *centerPtr, *edgePtr;
        int span;
        Vec *olderPtr;
        {
            Draw_09431_01b1f7d8 *drp;
            Vec *f_next;
            Vec *f_edge;
            Vec *f_delta;
            int *sz0;
            r2.p = &delta;
            r7.p = &next;
            deltaPtr = (Vec *)r2.p;
            r4.p = counts;
            drp = &draw;
            nextPtr = (Vec *)r7.p;
            drawPtr = drp;
            r3.p = &edge;
            sizes = (int *)r4.p;
            sz0 = (int *)r4.p;
            r5.p = &side;
            r6.p = &center;
            r7.p = &older;
            {
                u_long128 z0;
                r4.b = (u8 *)cursor;
                edgePtr = (Vec *)r3.p;
                f_edge = (Vec *)r3.p;
                sidePtr = (Vec *)r5.p;
                z0 = 0;
                centerPtr = (Vec *)r6.p;
                r4.b += sizeof(Vec);
                olderPtr = (Vec *)r7.p;
                vi = 3;
                r5.b = (u8 *)verts;
                r6.b = (u8 *)verts;
                r7.b = (u8 *)group;
                r5.b += sizeof(Vec);
                *(u_long128 *)&delta = z0;
                r6.b += 2 * sizeof(Vec);
                cursor = (Vec *)r4.b;
                r7.b += 64;
                r3.p = verts;
                r4.s = 1;
                f_next = nextPtr;
                f_delta = deltaPtr;
                out0 = (Vec *)r3.p + 3;
                drop = 0.2f;
                out1 = (Vec *)r5.b;
                out2 = (Vec *)r6.b;
                faces1 = (QuadPair *)r7.b;
                span = r4.s;
            }
        for (;;) {
            if ((left = *sz0) > 0) {
                sceVu0CopyVector(f_next, cursor);
                { r5.p = sidePtr;  section(f_delta, (Vec *)r5.p, f_next, &prev); }
                center.x = prev.x;
                center.z = prev.z;
                center.w = prev.w;
                center.y = prev.y - drop;
                sceVu0CopyVector(firstPoint, centerPtr);
                edge.y = center.y;
                edge.x = center.x + (side.x + side.x) * prev.w;
                edge.z = center.z + (side.z + side.z) * prev.w;
                sceVu0CopyVector(out1, f_edge);
                edge.x = center.x - (side.x + side.x) * prev.w;
                edge.z = center.z - (side.z + side.z) * prev.w;
                sceVu0CopyVector(out2, f_edge);
                goto tail; /* DEBT(GOTO): rotated loop entry; structured loop likely original */
            }
            { r6.p = q.points[1];  cursor = (Vec *)r6.p; }
        }
    }
    do {
        do {
            {
                Vec *o2m;
                r7.p = out0 + 1;
                o2m = out0 + 2;
                out1 = (Vec *)r7.p;
                prevCenter = vi - 3;
                out2 = o2m;
            }
            prevLeft = vi - 2;
            leftIndex = vi + 1;
            prevRight = vi - 1;
            rightIndex = vi + 2;
main:
            sceVu0CopyVector(nextPtr, cursor);
            { r3.p = sidePtr; r4.p = deltaPtr; r5.p = nextPtr;  section((Vec *)r4.p, (Vec *)r3.p, (Vec *)r5.p, &prev); }
            {
                Vec *a0_o0;
                r5.p = e;
                a0_o0 = out0;
                c100 = 100.0f;
                out0 += 3;
                {
                    u32 alpha_m = ((u32)(s32)((((TrailEffect_09431 *)r5.p)->opacity * c100) * prev.w)) << 24;
                    va = e->center | alpha_m;
                    centerColor = va;
                }
                faces->index[2] = vi;
                faces->secondIndex[2] = vi;
                faces->secondIndex[3] = rightIndex;
                faces->index[1] = prevLeft;
                faces->index[3] = leftIndex;
                faces->index[0] = prevCenter;
                faces->secondIndex[0] = prevCenter;
                faces->secondIndex[1] = prevRight;
                faces->colors[1] = faces->colors[3] = faces->secondColors[1] = faces->secondColors[3] = edgeColor;
                faces->colors[0] = faces->colors[2] = faces->secondColors[0] = faces->secondColors[2] = centerColor;
                group->pc += 2;
                faces = faces1;
                faces1 = faces + 1;
                center.x = prev.x;
                center.z = prev.z;
                center.w = prev.w;
                center.y = prev.y - 0.2f;
                sceVu0CopyVector(a0_o0, centerPtr);
            }
            edge.y = center.y;
            edge.x = center.x + (side.x + side.x) * prev.w;
            edge.z = center.z + (side.z + side.z) * prev.w;
            sceVu0CopyVector(out1, edgePtr);
            edge.x = center.x - (side.x + side.x) * prev.w;
            edge.z = center.z - (side.z + side.z) * prev.w;
            sceVu0CopyVector(out2, edgePtr);
            vi += 3;
tail:
            left--;
            sceVu0CopyVector(olderPtr, &prev);
            {
                r4.b = (u8 *)cursor;
                r5.p = nextPtr;
                r4.b += sizeof(Vec);
                cursor = (Vec *)r4.b;
                sceVu0CopyVector(&prev, (Vec *)r5.p);
            }

        } while (left > 0);
        {
            r5.p = out0 + 1;
            r6.p = out0 + 2;
            out1 = (Vec *)r5.p;
            prevCenter = vi - 3;
            out2 = (Vec *)r6.p;
            prevLeft = vi - 2;
        }
        leftIndex = vi + 1;
        prevRight = vi - 1;
        rightIndex = vi + 2;

        goto check_span; /* DEBT(GOTO): rotated loop entry; structured loop likely original */
        do {
            {
                r7.s = span;
                r7.s++;
                span = r7.s;
            }
check_span:
            {
                r3.s = span;
                if (r3.s >= 2)
                    goto last; /* DEBT(GOTO): rotated loop exit; structured loop likely original */
                {
                    int off = r3.s << 2;
                    int *sz = sizes;
                    r4.p = q.points[1];
                    cursor = (Vec *)r4.p;
                    {
                        int *lp = (int *)((u8 *)sz + off);
                        left = *lp;
                    }
                }
                if (left > 0) {
                    span = r3.s + 1;
                    goto main; /* DEBT(GOTO): rotated loop back-edge; structured loop likely original */
                }
            }
        } while (1);
    } while (1);
last:
    sceVu0CopyVector(nextPtr, cursor);
    {
        r6.p = sidePtr;
        r7.p = deltaPtr;
        r3.p = nextPtr;
        section((Vec *)r7.p, (Vec *)r6.p, (Vec *)r3.p, &prev);
    }
    {
        u32 alpha;
        u32 cc;
        r2.p = e;
        r4.p = out0;
        c100 = 100.0f;
        alpha = ((u32)(s32)((((TrailEffect_09431 *)r2.p)->opacity * c100) * prev.w)) << 24;
        faces->secondIndex[3] = rightIndex;
        faces->index[1] = prevLeft;
        faces->index[3] = leftIndex;
        faces->index[0] = prevCenter;
        faces->index[2] = vi;
        faces->secondIndex[0] = prevCenter;
        faces->secondIndex[1] = prevRight;
        faces->secondIndex[2] = vi;
        cc = e->center | alpha;
        faces->colors[1] = faces->colors[3] = faces->secondColors[1] = faces->secondColors[3] = edgeColor;
        faces->colors[0] = faces->colors[2] = faces->secondColors[0] = faces->secondColors[2] = cc;
        group->pc += 2;
        center.x = prev.x;
        center.z = prev.z;
        center.w = prev.w;
        center.y = prev.y - 0.2f;
        sceVu0CopyVector((Vec *)r4.p, centerPtr);
    }
    faces = faces1;
    edge.y = center.y;
    edge.x = center.x + (side.x + side.x) * prev.w;
    edge.z = center.z + (side.z + side.z) * prev.w;
    sceVu0CopyVector(out1, edgePtr);
    edge.x = center.x - (side.x + side.x) * prev.w;
    edge.z = center.z - (side.z + side.z) * prev.w;
    sceVu0CopyVector(out2, edgePtr);

    {
        s8 m1 = -1;
        void *ctx;
        void *pkt;
        Draw_09431_01b1f7d8 *dp;
        r3.up = 0x80800000;
        ((Prim *)faces)->ptype = m1;
        r3.up |= 0x8080;
        r6.s = 0x404;
        r7.s = 0x44;
        {
            ctx = g_SgPacketPtr;
            draw.flags = (u32)r6.s;
            draw.material = (u8)r7.s;
            draw.color = (u32)r3.up;
            r4.p = h;
            r3.p = &world;
            pkt = D_01B00048;
            r6.p = verts;
            r7.p = &view;
            dp = drawPtr;
            draw.vertices = (Vec *)r6.p;
            draw.context = ctx;
            draw.light = (Matrix *)r7.p;
            draw.projection[3] = (Matrix *)r3.p;
            draw.packet = pkt;
            draw.zero1C = 0;
            draw.normals = 0;
            draw.zeroC = 0;
            draw.offset = 0;
            draw.zero40 = 0;
            draw.projection[0] = (Matrix *)r3.p;
            draw.override = 0;
            draw.projection[2] = (Matrix *)r3.p;
            draw.projection[1] = (Matrix *)r3.p;
            {
                r2.p = op1_md_draw(r4.p, (struct OpMdDrawReq *)dp);
                D_01B00048 = r2.p;
            }
        }
    }
    }
}

