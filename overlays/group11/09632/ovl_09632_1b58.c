/* Effect 09632 (Summon, Yojimbo): the start values. Yojimbo stands at his place with a matrix of his own and is still
 * hidden. */
#include "common.h"
#include "scene.h"
#include "vu0.h"
#include "p8_api.h"

extern int g_gate_motion_seq_done;
extern int g_caster_motion_seq_done;

void dark_yojimbo_summon_init_state(void)
{
    float pos[4];
    float rot[4];
    YojimboScene *scene = g_scene_work;

    effect_target_get_pos(-1, pos, 0);
    MMI_COPY_VEC_A3(scene->origin, pos);

    rot[0] = 0.0f;
    rot[1] = effect_target_get_yaw(-1);
    rot[2] = 0.0f;
    rot[3] = 0.0f;
    MMI_COPY_VEC_A3(scene->casterRotation, rot);
    MMI_COPY_VEC_A3(scene->casterPosition, pos);

    effect_target_set_org_mtx(-1, scene->casterMatrix);
    effect_target_make_scale_rot_mtx(-1, scene->casterMatrix, rot);
    MMI_COPY_VEC_A3(scene->casterMatrix[3], scene->casterPosition);

    effect_target_set_visible_appear(-1, 1);
    effect_target_set_visible(-1, 0);

    scene->finished = 0;
    scene->yaw = rot[1];
    scene->unkE04 = 0.0f;
    scene->petalsTask = 0;
    g_caster_motion_seq_done = 1;
    g_gate_motion_seq_done = 1;
}
