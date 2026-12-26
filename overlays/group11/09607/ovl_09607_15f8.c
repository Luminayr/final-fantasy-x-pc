/* Effect 09607 (Hellfire): the start values: the caster is turned to the targets, and the point 60 units in front of
 * him and the ground under the targets are kept. Then the limits and the pieces of the ground that will be torn out
 * are computed. */
#include "model_particle_scene.h"
#include "vu0.h"
#include "p8_api.h"

extern s32 g_caster_motion_seq_done;
extern ParticleScene9607 *g_scene_work;

extern s32 effect_targets_get_focus_pos(void *);
extern void hellfire_build_arena_bounds(void);
extern void hellfire_slab_centroids_init(void);

void dark_hellfire_init_arena_layout(void) {
    float casterPos[4];
    float rotation[4];
    float offset[4];
    ParticleScene9607 *scene = g_scene_work;

    effect_target_get_pos(-1, casterPos, 0);
    MMI_COPY_VEC_A3(scene->start, casterPos);
    scene->ground[1] = effect_target_get_ground_y(effect_targets_get_focus_pos(scene->ground));
    vec3_dir_to_pitch_yaw(rotation, casterPos, scene->ground);
    rotation[0] = 0.0f;
    MMI_COPY_VEC_A3(scene->facing, rotation);
    MMI_COPY_VEC_A3(scene->source, casterPos);
    effect_target_set_org_mtx(-1, scene->transform);
    effect_target_make_scale_rot_mtx(-1, scene->transform, rotation);

    scene->heading = rotation[1];
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = -60.0f;
    offset[3] = 1.0f;
    MMI_COPY_VEC_A3(scene->offsetPoint, scene->start);
    vec3_add_rotated_offset(rotation, scene->offsetPoint, offset);

    scene->updateTask = 0;
    scene->finished = 0;
    g_caster_motion_seq_done = 1;
    hellfire_build_arena_bounds();
    hellfire_slab_centroids_init();
}
