#ifndef FFX_09475_TRIANGLE_SELECTION_H
#define FFX_09475_TRIANGLE_SELECTION_H
#include "textured_mesh_geometry.h"

typedef MeshVector Vec;
typedef Vec Matrix[4];

typedef struct {
    Matrix *matrix;
    Vec *vertices;
    const Triangle *triangle;
} Hit;

/* One of the three hit triangles that the scene keeps: the matrix of its mesh and pointers to its corners in the
 * space of the mesh. An attached actor finds its own by its index. */
typedef struct {
    Vec rotation, direction;
    Matrix *matrix;
    Vec *points[3];
} Selected;

extern MdcHdr *g_target_mdc;
s32 kozuka_project_target_bounds(MdcHdr *model, Matrix transform, Vec *projected, float *low, float *high);
s32 kozuka_filter_hit_triangles(Hit *out, float *reference, float *low, float *high, Vec *projected, float radius,
                  int trim_height, int filter_angles, int cull);
s32 kozuka_find_hit_triangles(Hit *out, Matrix transform, float *reference);
#endif
