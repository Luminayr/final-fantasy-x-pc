/* 09474, Yojimbo is summoned: the start values. Yuna and Yojimbo both stand at the place of Yuna with matrices of
 * their own; Yojimbo is still hidden. */
#include "common.h"
#include "ovl_resident.h"
#include "yojimbo_scene.h"
#include "vector_ops.h"

extern s32 g_yuna_motion_seq_done;
extern s32 g_caster_motion_seq_done;
extern s32 g_daigoro_motion_seq_done;
extern s32 g_gate_motion_seq_done;

void yojimbo_summon_init_state(void) {
    float pos[4];
    float rot[4];
    YojimboWork *work;

    work = g_scene;
    effect_target_get_pos(0, pos, 0);
    copy_vec(&work->origin, pos);
    rot[0] = 0.0f;
    rot[1] = effect_target_get_yaw(0);
    rot[2] = 0.0f;
    rot[3] = 0.0f;
    copy_vec(&work->yunaRotation, rot);
    copy_vec(&work->yunaPosition, pos);
    effect_target_set_org_mtx(0, &work->yunaMatrix);
    effect_target_make_scale_rot_mtx(0, &work->yunaMatrix, rot);
    copy_vec(&work->yunaMatrix.r[3], &work->yunaPosition);

    copy_vec(&work->casterRotation, rot);
    copy_vec(work->casterPosition, pos);
    effect_target_set_org_mtx(-1, &work->casterMatrix);
    effect_target_make_scale_rot_mtx(-1, &work->casterMatrix, rot);
    copy_vec(&work->casterMatrix.r[3], work->casterPosition);

    effect_target_set_visible_appear(-1, 1);
    effect_target_set_visible(-1, 0);
    op_et_notice3_origin_off();

    work->finished = 0;
    work->yaw = rot[1];
    work->yunaMdcTask = 0;
    g_yuna_motion_seq_done = 1;
    g_caster_motion_seq_done = 1;
    g_daigoro_motion_seq_done = 1;
    g_gate_motion_seq_done = 1;
    work->petalsTask = 0;
}
