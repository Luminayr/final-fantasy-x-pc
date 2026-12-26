/* Particles of the fire ball in the reels scenes. The including file defines REELS_FIRE_SHAPE, the shape of the
 * second particle, and declares AnimatedParticleSlot, ShapeAnimation and what else is used here. */
#include "ffx/oef2.h"

void reels_elem_spawn_fire_particles(float *origin) {
    AnimatedParticleSlot *particle;
    ShapeAnimation *shape;

    particle = animated_particle_pool_alloc();
    if (particle == 0) {
        return;
    }

    shape = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, 0);
    shape_player_init(&particle->animation, shape);
    particle->pos[0] = origin[0] + op_random(2.0f);
    particle->pos[1] = origin[1];
    particle->pos[2] = origin[2] + op_random(2.0f);
    particle->pos[3] = 1.0f;
    particle->velocity[0] = op_random(0.1f);
    particle->velocity[1] = -op_random_p(0.5f);
    particle->velocity[2] = op_random(0.1f);
    particle->angle = op_random(3.1415927f);
    particle->acceleration[0] = 0.0f;
    particle->acceleration[1] = 0.01f;
    particle->acceleration[2] = 0.0f;
    particle->accelerationScale = 1.0f;
    particle->baseScale = (op_random(0.2f) + 1.0f) * 0.025f;
    particle->endColor.rgba[3] = 0;
    particle->life = 32;
    particle->colorDuration = 32;

    if ((g_SgFrameCount & 3) == 0) {
        particle = animated_particle_pool_alloc();
        if (particle == 0) {
            return;
        }
        shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_FIRE_SHAPE);
        shape_player_init(&particle->animation, shape);
        particle->pos[0] = origin[0] + op_random(2.0f);
        particle->pos[1] = origin[1];
        particle->pos[2] = origin[2] + op_random(2.0f);
        particle->pos[3] = 1.0f;
        particle->velocity[0] = op_random(0.25f);
        particle->velocity[1] = -op_random_p(0.25f);
        particle->velocity[2] = op_random(0.25f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = 0.0f;
        particle->acceleration[1] = 0.01f;
        particle->acceleration[2] = 0.0f;
        particle->accelerationScale = 1.0f;
        particle->baseScale = (op_random(0.2f) + 1.0f) * 0.1f;
        particle->life = -1;
        particle->colorDuration = 0;
    }
}
