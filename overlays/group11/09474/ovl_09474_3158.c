#include "common.h"
#include "yojimbo_scene.h"
#include "vector_ops.h"

void yojimbo_summon_gate_show(void) {
    YojimboWork *work = g_scene;
    P8Mtx *matrix = &work->gateMatrix;

    effect_target_set_org_mtx(2, matrix);
    copy_vec(&work->gateRotation, &work->casterRotation);
    copy_vec(work->gatePosition, work->casterPosition);
    effect_target_make_scale_rot_mtx(2, matrix, &work->gateRotation);
    effect_target_set_hide_effect(2, 0);
}
