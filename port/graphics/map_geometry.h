#ifndef FFX_MAP_GEOMETRY_H
#define FFX_MAP_GEOMETRY_H

#include "vu1.h"

typedef struct MapMatrices {
    F4 view[4], screen[4], texture[4];
} MapMatrices;

void mapMatrices(MapMatrices *out, const F4 *screen, const F4 *camera, const F4 *local, const F4 *model, const F4 *texture);

#endif
