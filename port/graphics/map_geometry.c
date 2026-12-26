/* Map geometry. The order of the four products matters even for the translation column. */
#include "map_geometry.h"

static F4 direction(const F4 *m, F4 p)
{
    p = vuFinite(p);
    F4 v = vuFinite(m[0]) * p[0];

    v += vuFinite(m[1]) * p[1];
    return v + vuFinite(m[2]) * p[2];
}

static F4 transform(const F4 *m, F4 p)
{
    return direction(m, p) + vuFinite(m[3]) * finite1(p[3]);
}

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
    first = vuFinite(first);
    F4 delta = vuFinite(second) - first;

    return first + vuFinite(vuFinite(delta) * finite1(weight));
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

        st = blend(st, convertToInt(convertToFloat(st, 4) + vuFinite(offset), 4), X | Y);
    }
    return convertToFloat(st, 12);
}

static I4 vertexColour(const MapPass *pass, const MapMesh *mesh, u32 i)
{
    F4 colour = mesh->colour[i];

    if (mesh->animation == 4) {
        F4 next = mesh->position[mesh->triangles * 3 + i];

        colour = convertToInt(interpolate(convertToFloat(colour, 0), convertToFloat(next, 0), pass->animation[3]), 0);
    }
    if (pass->adjustColour) {
        F4 adjusted = vuFinite(convertToFloat(colour, 0) * vuFinite(pass->tint)) + vuFinite(pass->bias);

        for (int j = 0; j < 4; j++) {
            adjusted[j] = fminf(255, fmaxf(0, adjusted[j]));
        }
        colour = convertToInt(adjusted, 0);
    }
    return (I4)colour;
}

void mapProject(const MapMatrices *matrices, const MapPass *pass, const MapMesh *mesh, MapVertex *out)
{
    u64 mode = setMode();

    for (u32 first = 0; first < mesh->triangles * 3; first += 3) {
        F4 screen[3];
        int outside = 0;

        for (int j = 0; j < 3; j++) {
            u32 i = first + j;
            F4 p = mesh->position[i];

            if (mesh->animation == 1) {
                F4 next = mesh->position[mesh->triangles * 3 + i];

                p = blend(p, interpolate(p, next, pass->animation[3]), X | Y | Z);
            }
            F4 projected = transform(matrices->screen, p);
            float q = vu1Quotient(1, projected[3]);
            float fog = projected[3] * pass->fog[0] + 255;
            F4 v = projected * q;

            v[3] = fmaxf(pass->fog[1], fminf(255, fog));
            screen[j] = v;
            F4 clip = (v - pass->centre) * pass->scale;

            outside |= fabsf(clip[0]) > 1 || fabsf(clip[1]) > 1 || fabsf(clip[2]) > 1;
            out[i].stq = textureCoordinates(matrices, pass, mesh, i) * q;
            out[i].colour = vertexColour(pass, mesh, i);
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
