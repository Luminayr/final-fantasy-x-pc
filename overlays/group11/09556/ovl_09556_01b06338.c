/* Effect 09556 (Razzia): sets up a matrix that spans the way from one point to another, or only its level part. */
#include "razzia.h"
#include "p6_attach.h"
#include "externs.h"
#include "ovl_resident.h"

extern EgoFloat4 g_ego_unit_scale_vec;
extern EgoIVec g_root_rot;
extern EgoClass g_ego_mov_mat_class; /* EgoMovMat */

void EgoMovMat_init(RazziaSpanInit *args)
{
    RazziaSpan *span = args->span;
    EgoVec *start;
    EgoVec *width;
    int horizontal;

    EgoLinkChild(&span->base.node, args->parent);
    start = args->start;
    span->end = args->end;
    width = args->width;
    span->base.order = 0;
    span->base.mA0[1].x = 0.0f;
    horizontal = args->horizontal;
    span->base.mA0[1].z = 0.0f;
    span->base.mA0[1].w = 0.0f;
    span->base.rot.z = 0;
    span->base.rot.y = 0;
    span->base.rot.x = 0;
    span->base.n0 = start;
    span->base.n1 = &g_root_rot;
    span->base.n2 = width;
    span->base.parent = &g_root_mat;
    span->horizontal = horizontal;
    span->blend = 1.0f;
    span->base.mA0[1].y = 1.0f;
    sceVu0UnitMatrix(span->base.m60);
    sceVu0CopyMatrix(span->base.mE0, span->base.m60);
    sceVu0CopyMatrix(span->base.m20, span->base.m60);
    sceVu0CopyVector(&span->base.scale, &g_ego_unit_scale_vec);
    args->span->base.node.klass = &g_ego_mov_mat_class;
}
