#ifndef FFX_MAP_GEOMETRY_H
#define FFX_MAP_GEOMETRY_H

#include "geometry_math.h"

typedef struct MapMatrices {
    F4 view[4], screen[4], texture[4];
} MapMatrices;

void mapMatrices(MapMatrices *out, const F4 *screen, const F4 *camera, const F4 *local, const F4 *model, const F4 *texture);

typedef struct MapMesh {
    u32 triangles, animation;
    const F4 *colour, *texture, *position;
} MapMesh;

typedef struct MapPass {
    F4 centre, scale, fog, animation, tint, bias;
    u32 cull;
    int environment, adjustColour;
    F4 bounds;
    const F4 *projection;
} MapPass;

typedef struct MapVertex {
    F4 stq;
    I4 colour, xyzf;
} MapVertex;

void mapProject(const MapMatrices *matrices, const MapPass *pass, const MapMesh *mesh, MapVertex *out);

enum { MAP_POLYGON = 8 }; /* A triangle clipped by five planes */
int mapClip(const MapMatrices *matrices, const MapPass *pass, const MapMesh *mesh, u32 first,
            const MapVertex *triangle, MapVertex *out, int *culled);

#endif
