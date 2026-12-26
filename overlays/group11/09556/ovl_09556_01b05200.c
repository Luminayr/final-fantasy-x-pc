#include "razzia.h"
#include "ovl_resident.h"
#include "externs.h"

extern void razzia_slash_arc_task(EgoTaskCall *);

static __inline__ void ego_mov_mat_init(RazziaSpan *span, EgoNode *parent, EgoVec *start, EgoVec *width, EgoVec *end,
                                           int horizontal)
{
    RazziaSpanInit init;
    init.span = span;
    init.parent = parent;
    init.start = start;
    init.width = width;
    init.end = end;
    init.horizontal = horizontal;
    EgoMovMat_init(&init);
}

/* Slash from the side of Sandy (`side` 0 or 1) to the point `end` on the target. */
void razzia_slash_arc_start(RazziaSlashArc *arc, EgoStdMat *from, EgoVec *end, int side, int targetFlying)
{
    EgoFloat4 offset;

    ego_task_init(&arc->task, razzia_slash_arc_task, arc);
    ego_task_push_back(&g_task_tag, &arc->task);

    ego_vec_init(&arc->groundStart, &g_scene_root);
    offset.x = (1 - side * 2) * 1500.0f;
    offset.y = 0.0f;
    offset.z = -1500.0f;
    offset.w = 1.0f;
    sceVu0ApplyMatrix(&arc->groundStart.v, from->mA0, &offset);
    /* The original changes `start` here, which is not set before the copy below. */
    arc->start.v.y -= 0.2f;

    ego_vec_init(&arc->start, &g_scene_root);
    sceVu0CopyVector(&arc->start.v, &arc->groundStart.v);
    arc->start.v.y -= targetFlying * 10.0f;

    ego_vec_init(&arc->width, &g_scene_root);
    arc->width.v.x = (1.0f - side * 2.0f) * 0.82f;
    arc->width.v.y = 0.4f;
    arc->width.v.z = -0.5f;
    arc->width.v.w = 1.0f;

    ego_mov_mat_init(&arc->span, &g_scene_root, &arc->start, &arc->width, end, 0);
    ego_mov_mat_init(&arc->groundSpan, &g_scene_root, &arc->groundStart, &arc->width, end, 1);

    arc->state = RAZZIA_EFFECT_START;
    arc->targetFlying = targetFlying;
    arc->delay = (1 - side) * 10;
    arc->timer = (1 - side) * 11 + 10;
    arc->height = end->v.y - from->mA0[3].y;
}
