/* Effect 09421 (Pollen, Goodnight): the cloud over one target. After a delay one spore appears each frame, up to 20
 * units to the side; it sinks and fades out within its 80 frames. */
#include "animated_particle_slot.h"

#include "vu0.h"
#include "pollen.h"

#include "ovl_resident.h"

void pollen_emit_cloud_task(P8Task *task)
{
    PollenTarget *target = task->arg.work;
    float *position;
    s32 i;
    u8 *color;
    AnimatedParticleSlot *particle;

    if (target->cloudDelay > 0) {
        target->cloudDelay--;
        return;
    }
    target->cloudFrames--;
    if (target->cloudFrames <= 0) {
        effect_task_free(task);
        return;
    }
    position = target->cloudPosition;
    for (i = 0; i < 1 && (particle = animated_particle_pool_alloc()) != 0; i++) {
        ShapeAnimation *animation = *particle_mgr_get_shape_anim(&g_particle_mgr, 0);

        shape_player_init(&particle->animation, animation);
        MMI_COPY_VEC_A3(particle->pos, position);
        particle->pos[0] += op_random(20.0f);
        particle->pos[1] += op_random(5.0f);
        particle->pos[2] += op_random(20.0f);
        particle->velocity[0] = op_random(0.1f);
        particle->velocity[1] = op_random_p(0.5f) + 0.5f;
        particle->velocity[2] = op_random(0.1f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = 0.0f;
        particle->acceleration[1] = -0.0005f;
        particle->acceleration[2] = 0.0f;
        particle->accelerationScale = 1.0f;
        particle->baseScale = (op_random(0.2f) + 1.0f) * 0.7f;
        particle->life = 0x50;
        particle->colorDuration = 0x50;
        color = particle->startColor.rgba;
        *color++ = 0xB0;
        *color++ = 0xB0;
        *color++ = (rand() % 16) + 0x38;
        *color = 0x60;
        particle->endColor.rgba[0] = particle->startColor.rgba[0];
        particle->endColor.rgba[1] = particle->startColor.rgba[1];
        particle->endColor.rgba[2] = particle->startColor.rgba[2];
        particle->endColor.rgba[3] = 0;
        particle->delay = 0;
    }
}
