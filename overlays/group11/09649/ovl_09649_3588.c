/* Overlay 09649: Hellfire (short), the targets fall from above, one after the other, each with impact and shake. */
#include "model_particle_scene.h"
#include "ovl_resident.h"
#include "externs.h"
#include "vector_ops.h"
#include "vu0.h"
#include "p8_api.h"

extern ParticleScene9649 *g_scene_work;
extern P8Targets g_targets;
extern P8Motion g_caster_motion_seq;

extern void hellfire_target_impact_cb(ParticleModel *);

void hellfire_targets_fall_start(void) {
    float ground[4];
    ParticleScene9649 *scene = g_scene_work;
    s32 count = g_targets.count;
    ParticleModel *model = scene->items;
    ParticleShake *shake = scene->shakes;
    ParticleTarget *target = scene->targets;
    s32 delay = 32;
    s32 i;

    for (i = 0; i < count; i++) {
        s32 trigger;
        target->motion.done = 1;
        /* 200 units higher than it is now, above its own place */
        effect_target_get_pos(i, ground, 3);
        trigger = delay + 16;

        target->position[0] = ground[0];
        target->position[1] -= 200.0f;
        target->position[2] = ground[2];
        target->rotation[0] = 0.0f;
        target->rotation[1] = 0.0f;
        target->rotation[2] = 0.0f;
        target->scale[0] = 1.0f;
        target->scale[1] = 1.0f;
        target->scale[2] = 1.0f;
        effect_target_make_scale_rot_mtx(i, target->matrix, target->rotation);

        target->matrix[12] = target->position[0];
        target->matrix[13] = target->position[1];
        target->matrix[14] = target->position[2];
        /* straight down in 16 frames; the first after 32 frames, each next one 1 to 10 frames later */
        target->startRadius = 0.0f;
        target->endRadius = 0.0f;
        target->velocity[0] = 0.0f;
        target->velocity[1] = -((target->position[1] - ground[1]) * 0.0625f);
        target->velocity[2] = 0.0f;
        target->velocity[3] = 0.0f;
        target->acceleration[0] = 0.0f;
        target->acceleration[1] = 0.0f;
        target->acceleration[2] = 0.0f;
        target->acceleration[3] = 0.0f;
        target->delay = delay;
        target->mode = 0;
        target->finished = 0;
        target->remaining = 16;
        particle_mgr_start(g_particle_mgr, model, 5, 0.1f, trigger, 0, hellfire_target_impact_cb);

        copy_vec(model->position, ground);
        model->arg.value = i;
        model->position[1] -= 2.0f;
        target++;

        effect_screen_shake_start(shake, 10);
        model++;
        shake->curve[0][0] = 2.0f;
        shake->curve[0][1] = 1.0f;
        shake->curve[0][2] = 0;
        shake->curve[1][0] = 2.0f;
        shake->curve[1][1] = 1.0f;
        shake->curve[1][2] = 0;
        shake->delay = trigger;
        shake->flags |= 3;
        shake++;
        delay += (rand() % 10) + 1;
    }

    effect_target_set_org_mtx(-1, 0);
    effect_motion_seq_end(&g_caster_motion_seq, 0);
    effect_set_other_allies_visible(1);
}
