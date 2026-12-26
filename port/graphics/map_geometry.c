/* Map geometry. The order of the four products matters even for the translation column. */
#include "map_geometry.h"

static F4 transform(const F4 *m, F4 p)
{
    p = vuFinite(p);
    F4 v = vuFinite(m[0]) * p[0];

    v += vuFinite(m[1]) * p[1];
    v += vuFinite(m[2]) * p[2];
    return v + vuFinite(m[3]) * p[3];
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
