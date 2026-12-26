#include "vector_ops.h"
#include "yojimbo_scene.h"

void yojimbo_summon_short_gate_show_raised(void)
{
    YojimboWork *work = g_scene;
    P8Mtx *matrix = &work->gateMatrix;

    effect_target_set_org_mtx(2, matrix);
    copy_vec(&work->gateRotation, &work->casterRotation);
    copy_vec(work->gatePosition, work->casterPosition);
    effect_target_make_scale_rot_mtx(2, matrix, &work->gateRotation);
    work->gatePosition[1] -= 5.0f;
    effect_target_set_hide_effect(2, 0);
}
