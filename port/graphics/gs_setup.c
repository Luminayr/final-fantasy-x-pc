/* From vertices to a GsPrim: edges and planes in fixed point. Both renderers draw from the result. */
#include "gs.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static double scaled(double v)
{
    return floor(v * 65536.0 + 0.5);
}

/* Reduced modulo 2^32: gradients of thin triangles do not fit, but the sums at the pixels of the primitive do. */
static s32 fixed(double v)
{
    v = scaled(v);
    return v > -9.0e18 && v < 9.0e18 ? (s32)(u32)(u64)(s64)v : 0;
}

static void wide(double v, u32 *lo, u32 *hi)
{
    v = scaled(v);
    if (v > -9.0e18 && v < 9.0e18) {
        *lo = (u32)(u64)(s64)v;
        *hi = (u32)((u64)(s64)v >> 32);
    }
}

typedef struct Plane {
    double at, dx, dy;      /* at the first pixel, per pixel */
} Plane;

/* The origin of all planes and what one unit of an attribute's difference between vertices means */
typedef struct Planes {
    double ax1, ax2, ay1, ay2;      /* d/dx = d1 * ax1 + d2 * ax2 */
    double ox, oy;                  /* first pixel minus vertex 0 */
} Planes;

static Plane plane(const Planes *p, double a0, double a1, double a2)
{
    Plane r;

    a1 -= a0;
    a2 -= a0;
    r.dx = a1 * p->ax1 + a2 * p->ax2;
    r.dy = a1 * p->ay1 + a2 * p->ay2;
    r.at = a0 + r.dx * p->ox + r.dy * p->oy;
    return r;
}

/* A colour or depth is cut off, not rounded; the small addition keeps an exact value from falling below itself. */
#define SLACK (1.0 / 16)

static void colorPlane(const Planes *p, int a0, int a1, int a2, s32 *at, s32 *dx, s32 *dy)
{
    Plane c = plane(p, a0, a1, a2);

    *at = fixed(c.at + SLACK);
    *dx = fixed(c.dx);
    *dy = fixed(c.dy);
}

/* cross product, positive on the inner side of the edge from p to q, at the first pixel; step per pixel. The vertices are
 * multiplied by scale, which is taken out of the result again. */
static void edge(const GsVertex *p, const GsVertex *q, int scale, int x0, int y0, int inclusive, s32 *at, s32 *dx, s32 *dy)
{
    s64 ex = (q->x - p->x) / scale, ey = (q->y - p->y) / scale;
    s64 e = ex * (y0 * 16 - p->y) - ey * (x0 * 16 - p->x) - !inclusive;

    *at = (s32)(e >> 4);
    *dx = (s32)-ey;
    *dy = (s32)ex;
}

static int ceil16(int x)
{
    return (x + 15) >> 4;
}

static u32 depthLimit(u32 psm)
{
    return psm == PSMZ32 ? 0xFFFFFFFFu : psm == PSMZ24 ? 0xFFFFFFu : 0xFFFFu;
}

/* One texel per pixel, along both axes */
static int isUnit(double ux, double vx, double uy, double vy, int scale)
{
    const double near = 0.02;

    return fabs(ux * scale - 16) < near && fabs(vy * scale - 16) < near && fabs(vx * scale) < near && fabs(uy * scale) < near;
}

/* The last sample of a sprite that may look at the texture. A finer grid has samples beyond the middle of the last texel,
 * where the neighbour in the texture would shine through. step: 1/16 texels per sample */
static int lastSample(int first, int end, double step, int scale)
{
    double texel = 16 / (fabs(step) + 1e-9);
    int last = end - (texel < scale ? (int)(texel + 0.01) : scale);

    return last > first ? last : first;
}

/* A triangle with its texture straight along both axes: half of a rectangle, as windows have them. It gets the limits of a sprite.
 * A picture in pieces that has limits of its own (REGION_CLAMP) stays smooth across the joints. */
static void limitTriangle(GsPrim *out, const GsState *state, const int box[4], double ux, double vx, double uy, double vy, int scale)
{
    if (scale == 1 || (state->wms == 2 && state->wmt == 2) || fabs(vx * scale) >= 0.02 || fabs(uy * scale) >= 0.02) {
        return;
    }
    out->tx0 = box[0];
    out->ty0 = box[1];
    out->tx1 = lastSample(box[0], box[2], ux, scale);
    out->ty1 = lastSample(box[1], box[3], vy, scale);
}

int gsSetup(GsPrim *out, int kind, const GsVertex *in, int gouraud, const GsState *state, const GsWindow *window)
{
    static const int counts[4] = { 1, 2, 3, 2 };
    GsVertex v[3];
    Planes p = { 0 };
    Plane c;
    int scale = window->scale > 1 ? window->scale : 1;
    int count = counts[kind], i, minX, minY, maxX, maxY, x0, y0, x1, y1, last = count - 1, box[4];
    u32 limit = depthLimit(state->zpsm);
    double z[3], sw = 0, sh = 0, s[3] = { 0 }, t[3] = { 0 };

    for (i = 0; i < count; i++) {
        v[i] = in[i];
        v[i].x = (v[i].x - window->ofx) * scale;
        v[i].y = (v[i].y - window->ofy) * scale;
        z[i] = v[i].z > limit ? limit : v[i].z;
    }
    memset(out, 0, sizeof(*out));
    out->scale = scale;
    out->bias = scale == 1 ? 0 : (int)(log2(scale) * 16 + 0.5);
    out->tx0 = out->ty0 = -0x10000000;
    out->tx1 = out->ty1 = 0x10000000;
    if (window->snap) {      /* thin lines and the strokes of letters fall between two otherwise */
        int same = v[0].x == v[1].x;

        v[0].x = (v[0].x + 8) & ~15;
        v[1].x = (v[1].x + 8) & ~15;
        if (v[0].x == v[1].x && !same) {
            v[in[0].x < in[1].x].x += 16;
        }
    }

    if (kind == GS_POINT) {
        minX = maxX = v[0].x;
        minY = maxY = v[0].y;
        x0 = ((in[0].x - window->ofx + 8) >> 4) * scale;
        y0 = ((in[0].y - window->ofy + 8) >> 4) * scale;
        x1 = x0 + scale;
        y1 = y0 + scale;
    } else {
        minX = maxX = v[0].x;
        minY = maxY = v[0].y;
        for (i = 1; i < count; i++) {
            minX = v[i].x < minX ? v[i].x : minX;
            maxX = v[i].x > maxX ? v[i].x : maxX;
            minY = v[i].y < minY ? v[i].y : minY;
            maxY = v[i].y > maxY ? v[i].y : maxY;
        }
        x0 = ceil16(minX);
        y0 = ceil16(minY);
        x1 = ceil16(maxX);
        y1 = ceil16(maxY);
    }
    if (state->flags & GS_AA_TRIANGLE) {
        x0--, y0--, x1++, y1++;
    }
    if (kind == GS_LINE) {
        int width = (state->flags & GS_AA_LINE ? 16 : 8) * scale;
        int steep = maxY - minY > maxX - minX;

        if (steep) {
            x0 = (minX - width) >> 4;
            x1 = ((maxX + width) >> 4) + 1;
        } else {
            y0 = (minY - width) >> 4;
            y1 = ((maxY + width) >> 4) + 1;
        }
    }
    box[0] = x0, box[1] = y0, box[2] = x1, box[3] = y1;
    if (kind == GS_SPRITE) {
        out->tx0 = x0;
        out->ty0 = y0;
        out->tx1 = x1;
        out->ty1 = y1;
    }
    x0 = x0 < window->x0 * scale ? window->x0 * scale : x0;
    y0 = y0 < window->y0 * scale ? window->y0 * scale : y0;
    x1 = x1 > window->x1 * scale ? window->x1 * scale : x1;
    y1 = y1 > window->y1 * scale ? window->y1 * scale : y1;
    if (x0 >= x1 || y0 >= y1) {
        return 0;
    }
    out->x0 = x0;
    out->y0 = y0;
    out->x1 = x1;
    out->y1 = y1;
    p.ox = x0 - v[0].x / 16.0;
    p.oy = y0 - v[0].y / 16.0;

    if (kind == GS_TRIANGLE) {
        s64 area = (s64)(v[1].x - v[0].x) * (v[2].y - v[0].y) - (s64)(v[2].x - v[0].x) * (v[1].y - v[0].y);
        double f;
        int a = 1, b = 2;

        if (area == 0) {
            return 0;
        }
        f = 16.0 / (double)area;
        p.ax1 = (v[2].y - v[0].y) * f;
        p.ax2 = -(v[1].y - v[0].y) * f;
        p.ay1 = -(v[2].x - v[0].x) * f;
        p.ay2 = (v[1].x - v[0].x) * f;
        if (area < 0) {
            a = 2;
            b = 1;
        }
        /* pixels on a left or top edge belong to the triangle */
#define INCLUSIVE(p, q) (v[q].y < v[p].y || (v[q].y == v[p].y && v[q].x > v[p].x))
        edge(&v[0], &v[a], scale, x0, y0, INCLUSIVE(0, a), &out->e0, &out->e0x, &out->e0y);
        edge(&v[a], &v[b], scale, x0, y0, INCLUSIVE(a, b), &out->e1, &out->e1x, &out->e1y);
        edge(&v[b], &v[0], scale, x0, y0, INCLUSIVE(b, 0), &out->e2, &out->e2x, &out->e2y);
    } else if (kind == GS_LINE) {
        int dx = v[1].x - v[0].x, dy = v[1].y - v[0].y;

        /* For AA1 keep the centre line. The pixel shader measures distance to it on the short axis. */
        int halfWidth = state->flags & GS_AA_LINE ? 0 : 8 * scale;

        /* a strip one pixel high around the line, or one pixel wide if the line is steep */
        if (abs(dx) >= abs(dy)) {
            GsVertex a = v[dx < 0], b = v[dx >= 0];

            if (dx == 0) {
                return 0;
            }
            p.ax1 = 16.0 / dx;
            a.y -= halfWidth, b.y -= halfWidth;
            edge(&a, &b, scale, x0, y0, !halfWidth, &out->e0, &out->e0x, &out->e0y);
            a.y += 2 * halfWidth, b.y += 2 * halfWidth;
            edge(&b, &a, scale, x0, y0, 1, &out->e1, &out->e1x, &out->e1y);
        } else {
            GsVertex a = v[dy < 0], b = v[dy >= 0];

            p.ay1 = 16.0 / dy;
            a.x -= halfWidth, b.x -= halfWidth;
            edge(&b, &a, scale, x0, y0, !halfWidth, &out->e0, &out->e0x, &out->e0y);
            a.x += 2 * halfWidth, b.x += 2 * halfWidth;
            edge(&a, &b, scale, x0, y0, 1, &out->e1, &out->e1x, &out->e1y);
        }
        v[2] = v[0];
        z[2] = z[0];
    } else {
        v[2] = v[1 % count];
        z[2] = z[1 % count];
    }

    if (kind == GS_SPRITE || kind == GS_POINT) {      /* flat, with the values of the last vertex */
        z[0] = z[1] = z[2] = z[last];
    }
    c = plane(&p, z[0], z[1], z[2]);
    wide(c.at + SLACK, &out->zlo, &out->zhi);
    wide(c.dx, &out->zxlo, &out->zxhi);
    wide(c.dy, &out->zylo, &out->zyhi);

    {
        GsVertex k[3];

        for (i = 0; i < 3; i++) {
            k[i] = v[i];
            if (!gouraud || kind == GS_SPRITE || kind == GS_POINT) {
                memcpy(k[i].rgba, v[last].rgba, 4);
            }
            if (kind == GS_SPRITE || kind == GS_POINT) {
                k[i].fog = v[last].fog;
            }
        }
        colorPlane(&p, k[0].rgba[0], k[1].rgba[0], k[2].rgba[0], &out->r, &out->rx, &out->ry);
        colorPlane(&p, k[0].rgba[1], k[1].rgba[1], k[2].rgba[1], &out->g, &out->gx, &out->gy);
        colorPlane(&p, k[0].rgba[2], k[1].rgba[2], k[2].rgba[2], &out->b, &out->bx, &out->by);
        colorPlane(&p, k[0].rgba[3], k[1].rgba[3], k[2].rgba[3], &out->a, &out->ax, &out->ay);
        colorPlane(&p, k[0].fog, k[1].fog, k[2].fog, &out->fog, &out->fogx, &out->fogy);
    }

    if (!(state->flags & GS_TEXTURE)) {
        return 1;
    }
    if (!(state->flags & GS_FIXED_UV)) {
        sw = (double)(16 << state->tw);
        sh = (double)(16 << state->th);
    }
    if (kind == GS_SPRITE) {      /* u depends on x only, v on y only */
        Planes px = { 0 }, py = { 0 };
        double ux, vy;

        px.ox = p.ox;
        py.oy = p.oy;
        px.ax1 = v[1].x != v[0].x ? 16.0 / (v[1].x - v[0].x) : 0;
        py.ay1 = v[1].y != v[0].y ? 16.0 / (v[1].y - v[0].y) : 0;
        if (state->flags & GS_FIXED_UV) {
            c = plane(&px, v[0].u, v[1].u, 0);
            out->u = fixed(c.at + SLACK / 2);
            out->ux = fixed(c.dx);
            ux = c.dx;
            c = plane(&py, v[0].v, v[1].v, 0);
            out->v = fixed(c.at + SLACK / 2);
            out->vy = fixed(c.dy);
            vy = c.dy;
        } else {
            c = plane(&px, v[0].s * sw, v[1].s * sw, 0);
            out->s = (float)c.at;
            out->sx = (float)c.dx;
            ux = c.dx / v[1].q;
            c = plane(&py, v[0].t * sh, v[1].t * sh, 0);
            out->t = (float)c.at;
            out->ty = (float)c.dy;
            out->q = v[1].q;
            vy = c.dy / v[1].q;
        }
        out->tx1 = lastSample(out->tx0, out->tx1, ux, scale);
        out->ty1 = lastSample(out->ty0, out->ty1, vy, scale);
        out->exact = scale > 1 && isUnit(ux, 0, 0, vy, scale);
        return 1;
    }
    if (state->flags & GS_FIXED_UV) {
        Plane d;

        c = plane(&p, v[0].u, v[1].u, v[2].u);
        out->u = fixed(c.at + SLACK / 2);
        out->ux = fixed(c.dx);
        out->uy = fixed(c.dy);
        d = plane(&p, v[0].v, v[1].v, v[2].v);
        out->v = fixed(d.at + SLACK / 2);
        out->vx = fixed(d.dx);
        out->vy = fixed(d.dy);
        out->exact = scale > 1 && isUnit(c.dx, d.dx, c.dy, d.dy, scale);
        if (kind == GS_TRIANGLE) {
            limitTriangle(out, state, box, c.dx, d.dx, c.dy, d.dy, scale);
        }
        return 1;
    }
    for (i = 0; i < 3; i++) {
        s[i] = v[i].s * sw;
        t[i] = v[i].t * sh;
    }
    c = plane(&p, s[0], s[1], s[2]);
    out->s = (float)c.at;
    out->sx = (float)c.dx;
    out->sy = (float)c.dy;
    c = plane(&p, t[0], t[1], t[2]);
    out->t = (float)c.at;
    out->tx = (float)c.dx;
    out->ty = (float)c.dy;
    c = plane(&p, v[0].q, v[1].q, v[2].q);
    out->q = (float)c.at;
    out->qx = (float)c.dx;
    out->qy = (float)c.dy;
    if (scale > 1 && kind == GS_TRIANGLE && v[0].q == v[1].q && v[0].q == v[2].q && v[0].q != 0) {
        double q = v[0].q;

        out->exact = isUnit(out->sx / q, out->tx / q, out->sy / q, out->ty / q, scale);
        limitTriangle(out, state, box, out->sx / q, out->tx / q, out->sy / q, out->ty / q, scale);
    }
    return 1;
}
