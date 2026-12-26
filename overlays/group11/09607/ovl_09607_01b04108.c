/* Effect 09607 (Hellfire): the hits. Three particles start on each target, a few frames apart, at random places
 * around it and of random size; the third applies the damage. Then the caster goes back to its place and motion in
 * the battle, and the others on its side are shown again. */
#include "model_particle_scene.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "p8_motion.h"
#include "hellfire_particles.h"
extern ParticleScene9607 *g_scene_work;
extern struct P8PppMgr g_particle_mgr[];
extern P8Motion g_caster_motion_seq;
extern ParticleObjectConfig g_targets;

void dark_hellfire_targets_hit_start(void)
{
    float position[4];
    ParticleModel *model = g_scene_work->targetModels;
    int target;

    for (target = 0; target < g_targets.count; target++) {
        float heading;
        int delay;
        int j;

        effect_target_get_pos(target, position, 5);
        heading = effect_target_get_yaw(target);
        delay = MsRnd() % 5;
        for (j = 0; j < 3; j++) {
            float scale = (op_random(0.2f) + 1.0f) * 0.2f;

            particle_mgr_start(g_particle_mgr, model, HELLFIRE_PARTICLE_TARGET_HIT, scale, delay, 0, 0);
            copy_vec(model->position, position);
            model->scale[0] = op_random(20.0f);
            model->scale[1] = op_random(20.0f);
            model->scale[2] = op_random(10.0f);
            model->heading = heading;
            if (j == 2) {
                model->onEvent = (ParticleModelUpdate)particle_apply_damage;
                model->arg.value = effect_target_get_chr_id(target);
            }
            delay += MsRnd() % 10 + 5;
            model++;
        }
    }
    effect_target_set_org_mtx(-1, 0);
    effect_motion_seq_end(&g_caster_motion_seq, 0);
    effect_set_other_allies_visible(1);
}
