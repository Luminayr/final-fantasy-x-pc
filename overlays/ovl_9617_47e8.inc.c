/* EgoMovMat::visit. Where the character has to be calculated at the end, the includer defines CALC_CHARACTER, the
 * function that does it. */
#include "ego_mov_mat.h"
#include "p6_visit.h"
#include "vu0_overlay.h"

extern void (*g_ego_rot_mtx_funcs[])(void *, void *);

extern void sceVu0Normalize(void *, void *);
extern void sceVu0InversMatrix(void *, void *);
#ifdef CALC_CHARACTER
extern void CALC_CHARACTER(void **);
#endif

/* Visits a node with an iterator of its own that carries the mark of `visit`. */
static inline void visit_node(EgoIter *it, EgoIter *visit, EgoNode *node)
{
    it->mark = visit->mark;
    it->cur = node;
    node->klass->methods[EGO_NODE_VISIT].visit(it);
}

/* dst = a * b; returns dst. */
static inline EgoFloat4 *mul_matrix(EgoFloat4 *dst, EgoFloat4 *a, EgoFloat4 *b)
{
    sceVu0MulMatrix(dst, a, b);
    return dst;
}

void EgoMovMat_visit(EgoIter *visit)
{
    EgoFloat4 mat0[4];
    EgoFloat4 mat1[4];
    EgoFloat4 scale;
    EgoIter scaleVisit;
    EgoIter rotationVisit;
    EgoIter parentVisit;
    void *tailArg;
    EgoMovMat *mat = (EgoMovMat *)visit->cur;
    EgoStdMat *parent = mat->base.parent;

    EgoVisitChildren(visit);
    if (!(visit->done & 1)) {
        return;
    }

    visit_node(&scaleVisit, visit, &mat->base.n2->node);
    visit_node(&rotationVisit, visit, &mat->base.n1->node);

    if (parent != 0) {
        visit_node(&parentVisit, visit, &parent->node);
    }

    g_ego_rot_mtx_funcs[mat->base.order](mat0, &mat->base.n1->v);
    sceVu0MulMatrix(mat->base.m60, mat->turn, mat0);
    sceVu0ScaleVector(&scale, &mat->base.n2->v, mat->base.n2->v.w * mat->scaleFactor);
    sceVu0ScaleVector(&mat->base.m20[0], &mat->base.m60[0], scale.x);
    sceVu0ScaleVector(&mat->base.m20[1], &mat->base.m60[1], scale.y);
    sceVu0ScaleVector(&mat->base.m20[2], &mat->base.m60[2], scale.z);
    sceVu0CopyVector(&mat->base.m20[3], &mat->position);
    sceVu0MulVector(&mat->base.scale, &parent->scale, &mat->base.n2->v);
    sceVu0MulMatrix(mat->base.mE0, parent->mE0, mat->base.m60);
    sceVu0MulMatrix(mat->base.mA0, parent->mA0, mat->base.m20);
    sceVu0ApplyMatrix(&mat->base.mA0[3], parent->mE0, &mat->base.m20[3]);

    OVL_VEC3_ADD(&mat->base.mA0[3], &mat->base.mA0[3], &parent->mA0[3]);

    if (EGO_MOV_MAT_MOVING(mat) != 0) {
        mat->scaleFactor = mat->newScaleFactor;
        parentVisit.cur = &mat->newParent->node;
        parentVisit.mark = visit->mark;
        parentVisit.cur->klass->methods[EGO_NODE_VISIT].visit(&parentVisit);

        sceVu0InversMatrix(mat0, mat->newParent->mA0);
        mul_matrix(mat1, parent->mE0, mat->turn);
        mul_matrix(mat1, mat1, mat0);
        sceVu0Normalize(&mat->turn[0], &mat1[0]);
        sceVu0Normalize(&mat->turn[1], &mat1[1]);
        sceVu0Normalize(&mat->turn[2], &mat1[2]);
        sceVu0ApplyMatrix(&mat->position, mat0, &mat->base.mA0[3]);
        sceVu0ScaleVector(&mat->position, &mat->position, mat->scaleFactor);
        mat->position.w = 1.0f;
        mat->base.parent = mat->newParent;
        EGO_MOV_MAT_MOVING(mat) = 0;
    }

#ifdef CALC_CHARACTER
    tailArg = mat->character;
    CALC_CHARACTER(&tailArg);
#endif
}
