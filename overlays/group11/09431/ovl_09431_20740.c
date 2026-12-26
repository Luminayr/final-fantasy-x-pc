/* Overlay 09431: Total Annihilation, a matrix node at the place of one node. Bit by bit it turns its -z axis into the
 * direction of the vector of another. */
#include "total_annihilation.h"
#include "p6_short_visit.h"
#include "ovl_resident.h"

extern void sceVu0InterVector(void *, const void *, const void *, float);

static inline void visit_node(EgoNode *node, u8 mark)
{
    EgoShortVisit m;
    m.mark = mark;
    m.cur = node;
    EgoVisitShortNode(node, &m);
}

/* Turns the matrix towards the velocity. */
void EgoMovMat_visit(EgoShortVisit *visit)
{
    EgoFloat4 v;
    EgoMovMat *mat = (EgoMovMat *)visit->cur;

    EgoVisitShortChildren(visit);
    if (visit->done & 1) {
        visit_node(&mat->base.n0->node, visit->mark);
        visit_node(&mat->velocity->node, visit->mark);

        sceVu0Normalize(&v, &mat->velocity->v);
        sceVu0ScaleVector(&v, &v, -1.0f);
        sceVu0InterVector(&v, &v, &mat->base.m20[2], mat->blend);
        sceVu0Normalize(&mat->base.m20[2], &v);

        v.x = 0.0f;
        v.y = 1.0f;
        v.z = 0.0f;
        v.w = 1.0f;
        sceVu0OuterProduct(&mat->base.m20[0], &v, &mat->base.m20[2]);
        sceVu0OuterProduct(&mat->base.m20[1], &mat->base.m20[2], &mat->base.m20[0]);

        sceVu0CopyMatrix(mat->base.mA0, mat->base.m20);
        sceVu0CopyVector(&mat->base.mA0[3], &mat->base.n0->v);
    }
}
