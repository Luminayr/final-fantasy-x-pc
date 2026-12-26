/* Effect 09656 (Hellfire, second version): the hits. Three particles start on each target, a few frames apart, at
 * random places around it and of random size; the third applies the damage. Then the caster goes back to its place
 * and motion in the battle, and the others on its side are shown again. */
#include "model_particle_scene.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "p8_motion.h"
extern ParticleScene9607 *g_scene_work;
extern ParticleObjectConfig g_targets;
extern P8PppMgr g_particle_mgr;
extern P8Motion g_caster_motion_seq;

void dark_hellfire_targets_hit_start(void) {
    float position[4];
    ParticleModel *model = g_scene_work->targetModels;
    s32 i;

    for (i = 0; i < g_targets.count; i++) {
        float heading;
        s32 delay;
        s32 j;

        effect_target_get_pos(i, position, 5);
        heading = effect_target_get_yaw(i);
        delay = MsRnd() % 5;

        for (j = 0; j < 3; j++) {
            float scale = (op_random(0.2f) + 1.0f) * 0.2f;
            particle_mgr_start(&g_particle_mgr, model, 9, scale, delay, 0, 0);
            copy_vec(model->position, position);
            model->scale[0] = op_random(20.0f);
            model->scale[1] = op_random(20.0f);
            model->scale[2] = op_random(10.0f);
            model->heading = heading;
            if (j == 2) {
                model->onEvent = (ParticleModelUpdate)particle_apply_damage;
                model->arg.value = effect_target_get_chr_id(i);
            }
            delay += (MsRnd() % 10) + 5;
            model++;
        }
    }

    effect_target_set_org_mtx(-1, 0);
    effect_motion_seq_end(&g_caster_motion_seq, 0);
    effect_set_other_allies_visible(1);
}
