/* Effect 09526 (Jecht Beam): sets up a matrix that stands at one point and is turned towards another. */
#include "jecht_beam.h"
#include "p6_attach.h"
#include "ovl_resident.h"

extern EgoFloat4 g_ego_unit_scale_vec;
extern EgoIVec g_root_rot;
extern EgoStdMat g_root_mat;
extern EgoClass g_ego_mov_mat_class; /* EgoMovMat */

void EgoMovMat_init(BeamSpanInit *args)
{
    BeamSpan *span = args->span;
    EgoVec *start;
    EgoVec *scale;

    EgoLinkChild(&span->base.node, args->parent);
    start = args->start;
    span->end = args->end;
    scale = args->scale;
    span->base.n0 = start;
    span->base.n1 = &g_root_rot;
    span->base.n2 = scale;
    span->base.parent = &g_root_mat;
    span->base.order = 0;
    span->blend = 1.0f;
    span->base.mA0[1].x = 0.0f;
    span->base.mA0[1].z = 0.0f;
    span->base.mA0[1].w = 0.0f;
    span->base.mA0[1].y = 1.0f;
    span->base.rot.z = 0;
    span->base.rot.y = 0;
    span->base.rot.x = 0;
    sceVu0UnitMatrix(span->base.m60);
    sceVu0CopyMatrix(span->base.mE0, span->base.m60);
    sceVu0CopyMatrix(span->base.m20, span->base.m60);
    sceVu0CopyVector(&span->base.scale, &g_ego_unit_scale_vec);
    args->span->base.node.klass = &g_ego_mov_mat_class;
}
