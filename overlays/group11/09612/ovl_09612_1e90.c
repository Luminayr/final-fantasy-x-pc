#include "particle_part_scene.h"
#include "vector_ops.h"
#include "p8_api.h"

extern PartScene9612 *g_scene_work;
extern s32 g_caster_motion_seq_done;

void dark_ifrit_summon_work_init(void) {
    float casterPos[4];
    float rotation[4];
    float offset[4];
    PartScene9612 *scene = g_scene_work;

    effect_target_get_pos(-1, casterPos, 0);
    copy_vec(scene->origin, casterPos);
    rotation[0] = 0.0f;
    rotation[1] = effect_target_get_yaw(-1);
    rotation[2] = 0.0f;
    copy_vec(scene->angles, rotation);
    copy_vec(scene->position, casterPos);
    effect_target_set_org_mtx(-1, scene->matrix);
    effect_target_make_scale_rot_mtx(-1, scene->matrix, rotation);
    copy_vec(scene->matrix[3], scene->position);
    effect_target_set_visible_appear(-1, 1);
    effect_target_set_visible(-1, 0);

    scene->yaw = rotation[1];
    copy_vec(scene->eruption, casterPos);
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = -5.0f;
    vec3_add_rotated_offset(rotation, scene->eruption, offset);
    scene->finished = 0;
    g_caster_motion_seq_done = 1;
}
