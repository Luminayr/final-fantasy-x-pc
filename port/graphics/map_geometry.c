/* Map geometry. The order of the four products matters even for the translation column. */
#include "map_geometry.h"
#include "geometry.h"
#include "ffx_features.h"

static void multiply(F4 *out, const F4 *left, const F4 *right)
{
    for (int i = 0; i < 4; i++) {
        out[i] = transform(left, right[i]);
    }
}

void mapMatrices(MapMatrices *out, const F4 *screen, const F4 *camera, const F4 *local, const F4 *model, const F4 *texture)
{
    F4 world[4];
    u64 mode = setMode();

    multiply(world, model, local);
    multiply(out->view, camera, world);
    multiply(out->screen, screen, out->view);
    if (texture) {
        multiply(world, camera, model);
        multiply(out->texture, texture, world);
    }
    restoreMode(mode);
}

static F4 interpolate(F4 first, F4 second, float weight)
{
    first = finite4(first);
    F4 delta = finite4(second) - first;

    return first + finite4(finite4(delta) * finite1(weight));
}

static F4 textureCoordinates(const MapMatrices *matrices, const MapPass *pass, const MapMesh *mesh, u32 i)
{
    F4 st = mesh->texture[i];

    if (pass->environment) {
        F4 n = direction(matrices->texture, st);

        st = convertToInt((F4){ (n[0] + 1) * 0.5f, (n[2] + 1) * 0.5f, 1, 0 }, 12);
    }
    if (mesh->animation == 3) {
        F4 next = mesh->position[mesh->triangles * 3 + i];
        F4 uv = interpolate(convertToFloat(st, 12), convertToFloat(next, 12), pass->animation[3]);

        st = blend(st, convertToInt(uv, 12), X | Y);
    } else if (mesh->animation == 5) {
        F4 offset = { pass->animation[3], pass->animation[2], 0, 0 };

        st = blend(st, convertToInt(convertToFloat(st, 4) + finite4(offset), 4), X | Y);
    }
    return convertToFloat(st, 12);
}

static F4 rawColour(const MapPass *pass, const MapMesh *mesh, u32 i)
{
    F4 colour = mesh->colour[i];

    if (mesh->animation == 4) {
        F4 next = mesh->position[mesh->triangles * 3 + i];

        colour = convertToInt(interpolate(convertToFloat(colour, 0), convertToFloat(next, 0), pass->animation[3]), 0);
    }
    return colour;
}

static I4 adjustColour(const MapPass *pass, F4 colour)
{
    if (pass->adjustColour) {
        colour = finite4(colour * finite4(pass->tint)) + finite4(pass->bias);
        for (int j = 0; j < 4; j++) {
            colour[j] = fminf(255, fmaxf(0, colour[j]));
        }
    }
    return (I4)convertToInt(colour, 0);
}

static F4 position(const MapPass *pass, const MapMesh *mesh, u32 i)
{
    F4 p = mesh->position[i];

    if (mesh->animation == 1) {
        F4 next = mesh->position[mesh->triangles * 3 + i];

        p = blend(p, interpolate(p, next, pass->animation[3]), X | Y | Z);
    }
    return p;
}

void mapProject(const MapMatrices *matrices, const MapPass *pass, const MapMesh *mesh, MapVertex *out)
{
    u64 mode = setMode();

    for (u32 first = 0; first < mesh->triangles * 3; first += 3) {
        F4 screen[3];
        int outside = 0;

        for (int j = 0; j < 3; j++) {
            u32 i = first + j;
            F4 p = position(pass, mesh, i);
            F4 projected = transform(matrices->screen, p);
            float q = geometryQuotient(1, projected[3]);
            float fog = projected[3] * pass->fog[0] + 255;
            F4 v = (ffxFeatures.fixFpuClamp ? safeFinite4(projected) : projected) * q;
            if (ffxFeatures.fixFpuClamp) {
                v = safeFinite4(v);
            }

            v[3] = fmaxf(pass->fog[1], fminf(255, fog));
            screen[j] = v;
            F4 clip = (v - pass->centre) * pass->scale;

            outside |= fabsf(clip[0]) > 1 || fabsf(clip[1]) > 1 || fabsf(clip[2]) > 1;
            out[i].stq = textureCoordinates(matrices, pass, mesh, i) * q;
            F4 colour = rawColour(pass, mesh, i);
            out[i].colour = pass->adjustColour ? adjustColour(pass, convertToFloat(colour, 0)) : (I4)colour;
            out[i].xyzf = (I4)convertToInt(v, 4);
        }
        F4 a = screen[1] - screen[0], b = screen[2] - screen[1];
        float winding = b[0] * a[1] - a[0] * b[1];

        /* The clipping pass uses the area stored with the third vertex. The last
         * triangle takes a separate path which squares the area before the root. */
        out[first + 2].stq[3] = first + 3 == mesh->triangles * 3
                                    ? (float)sqrt(fabs((double)finite1(winding * winding)))
                                    : fabsf(winding);
        if (!signbit(winding)) {
            out[first + 2].xyzf[3] |= pass->cull;
        }
        if (outside) {
            out[first + 2].xyzf[3] |= 0xC000;
        }
    }
    restoreMode(mode);
}

typedef struct ClipPoint {
    F4 stq, colour, position;
} ClipPoint;

/* The first plane is the near plane. The other four use the projected x or y coordinate. */
static int outside(F4 p, F4 bounds, int plane)
{
    if (!plane) {
        return p[2] <= fabsf(bounds[2]);
    }
    float d = p[(plane - 1) / 2] * bounds[3] * geometryQuotient(1, p[2]);

    /* Both signs use bounds.x for the test (PC 1272). Only the intersection
     * uses the signed edge, which need not have the same magnitude. */
    return plane & 1 ? d < -fabsf(bounds[0]) : d > fabsf(bounds[0]);
}

static ClipPoint intersection(ClipPoint a, ClipPoint b, F4 bounds, int plane, float edge)
{
    F4 delta = b.position - a.position;
    float t;

    if (!plane) {
        t = (bounds[2] - a.position[2]) * geometryQuotient(1, delta[2]);
    } else {
        int axis = (plane - 1) / 2;
        float start = a.position[2] * edge - a.position[axis] * bounds[3];
        float step = delta[2] * edge - delta[axis] * bounds[3];

        t = fminf(1, fabsf(start * geometryQuotient(1, step)));
    }
    a.position = blend(a.position, interpolate(a.position, b.position, t), X | Y | Z);
    a.stq = blend(a.stq, interpolate(a.stq, b.stq, t), X | Y | Z);
    a.colour = blend(a.colour, interpolate(a.colour, b.colour, t), X | Y | Z);
    return a;
}

/* A pass starts with the edge from the first point to the second. Even when all
 * points survive this rotates the polygon by one, affecting the triangle fan. */
static int clipPlane(const ClipPoint *in, int count, ClipPoint *out, F4 bounds, int plane)
{
    float edge = bounds[plane & 1];
    int last = outside(in[0].position, bounds, plane), n = 0;

    for (int i = 0; i < count; i++) {
        ClipPoint next = in[(i + 1) % count];
        int reject = outside(next.position, bounds, plane);

        if (last != reject) {
            if (n == MAP_POLYGON) {
                return -1;
            }
            out[n++] = intersection(in[i], next, bounds, plane, edge);
        }
        if (!reject) {
            if (n == MAP_POLYGON) {
                return -1;
            }
            out[n++] = next;
        }
        last = reject;
    }
    return n;
}

/* Only triangles rejected by the screen bounds need a second projection.
 * The size cutoff keeps the original sign-bit test at equality. */
int mapClip(const MapMatrices *matrices, const MapPass *pass, const MapMesh *mesh, u32 first,
            const MapVertex *triangle, MapVertex *out, int *culled)
{
    ClipPoint buffers[2][MAP_POLYGON];
    F4 previous = { 0 }, edge = { 0 };
    int count = 3;

    if (!(triangle[2].xyzf[3] & 0x4000) || triangle[2].stq[3] < 2000) {
        return 0;
    }
    u64 mode = setMode();

    for (int i = 0; i < 3; i++) {
        ClipPoint *c = &buffers[0][i];

        c->stq = textureCoordinates(matrices, pass, mesh, first + i);
        c->colour = convertToFloat(rawColour(pass, mesh, first + i), 0);
        c->position = transform(matrices->view, position(pass, mesh, first + i));
    }
    for (int plane = 0; plane < 5 && count > 0; plane++) {
        count = clipPlane(buffers[plane & 1], count, buffers[(plane + 1) & 1], pass->bounds, plane);
    }

    *culled = 0;
    for (int i = 0; i < count; i++) {
        const ClipPoint *c = &buffers[1][i];
        F4 p = transform(pass->projection, c->position);
        float q = geometryQuotient(1, p[3]);

        p = blend(p, (ffxFeatures.fixFpuClamp ? safeFinite4(p) : p) * q, X | Y | Z);
        if (ffxFeatures.fixFpuClamp) {
            p = safeFinite4(p);
        }
        out[i].xyzf = (I4)convertToInt(p, 4);
        out[i].stq = c->stq * q;
        out[i].colour = adjustColour(pass, c->colour);
        F4 next = p - previous;

        if (i >= 2 && pass->cull && next[0] * edge[1] - edge[0] * next[1] > 0) {
            *culled = 1;
        }
        edge = next;
        previous = p;
    }
    restoreMode(mode);
    return count;
}
