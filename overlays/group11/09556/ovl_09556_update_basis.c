/* Effect 09556 (Razzia): turns the matrix from its start towards its end and makes it as long as the way between
 * them. */
#include "razzia.h"
#include "p6_visit.h"
#include "ovl_resident.h"
#include "vu0.h"
#include "vu0_overlay.h"

extern void sceVu0InterVector(void *, void *, void *, float);

static inline void visit_node(EgoNode *node, u8 mark)
{
    EgoIter args;
    args.mark = mark;
    args.cur = node;
    EgoVisitNode(&args);
}

static inline float horizontal_length(EgoFloat4 *v)
{
    float len;
    OVL_LENGTH_XZ(len, v);
    return len;
}

void EgoMovMat_visit(EgoIter *visit)
{
    RazziaSpan *span = (RazziaSpan *)visit->cur;

    EgoVisitChildren(visit);
    if (visit->done & 1) {
        EgoFloat4 v;
        float length;

        visit_node(&span->base.n0->node, visit->mark);
        visit_node(&span->end->node, visit->mark);
        visit_node(&span->base.n2->node, visit->mark);

        sceVu0SubVector(&v, &span->end->v, &span->base.n0->v);
        length = VU0_KE_LENGTH_XYZ(&v);
        sceVu0Normalize(&v, &v);
        if (span->horizontal) {
            length *= horizontal_length(&v);
            v.y = 0.0f;
            sceVu0Normalize(&v, &v);
        }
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
        sceVu0ScaleVector(&span->base.m20[2], &span->base.m20[2], v.z * length * 0.05f);
        sceVu0CopyMatrix(span->base.mA0, span->base.m20);
        sceVu0CopyVector(&span->base.mA0[3], &span->base.n0->v);
    }
}
