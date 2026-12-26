/* Effect 09526 (Jecht Beam): turns the matrix of the beam from its start towards its end, all at once or, with
 * `blend` below 1, bit by bit. */
#include "jecht_beam.h"
#include "p6_short_visit.h"
#include "ovl_resident.h"

extern void sceVu0InterVector(void *, void *, void *, float);

static inline void visit_node(EgoNode *node, u8 mark)
{
    EgoShortVisit args;
    args.mark = mark;
    args.cur = node;
    EgoVisitShortNode(node, &args);
}

void EgoMovMat_visit(EgoShortVisit *visit)
{
    EgoFloat4 v;
    BeamSpan *span = (BeamSpan *)visit->cur;

    EgoVisitShortChildren(visit);
    if (visit->done & 1) {
        visit_node(&span->base.n0->node, visit->mark);
        visit_node(&span->end->node, visit->mark);
        visit_node(&span->base.n2->node, visit->mark);

        sceVu0SubVector(&v, &span->end->v, &span->base.n0->v);
        sceVu0Normalize(&v, &v);
        sceVu0ScaleVector(&v, &v, -1.0f);
        sceVu0InterVector(&v, &v, &span->base.m20[2], span->blend);
        sceVu0Normalize(&span->base.m20[2], &v);

        v.x = 0.0f;
        v.y = 1.0f;
        v.z = 0.0f;
        v.w = 1.0f;
        sceVu0OuterProduct(&span->base.m20[0], &v, &span->base.m20[2]);
        sceVu0OuterProduct(&span->base.m20[1], &span->base.m20[2], &span->base.m20[0]);

        sceVu0CopyVector(&span->base.scale, &span->base.n2->v);
        sceVu0ScaleVector(&v, &span->base.scale, span->base.scale.w);
        sceVu0ScaleVector(&span->base.m20[0], &span->base.m20[0], v.x);
        sceVu0ScaleVector(&span->base.m20[1], &span->base.m20[1], v.y);
        sceVu0ScaleVector(&span->base.m20[2], &span->base.m20[2], v.z);
        sceVu0CopyMatrix(span->base.mA0, span->base.m20);
        sceVu0CopyVector(&span->base.mA0[3], &span->base.n0->v);
    }
}
