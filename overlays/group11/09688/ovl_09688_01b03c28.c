/* Overlay 09688: Wakka's Reels under water, the ice and water particles of the ball of Element Reels: of ice one in
 * each frame and another in every 8th, of water one in every 4th. */
#include "scene.h"
#include "animated_particle_slot.h"

#include "ovl_resident.h"
extern u32 g_SgFrameCount;

void reels_elem_spawn_ice_particles(float *center)
{
    ShapeAnimation *shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_ICE_MIST);
    AnimatedParticleSlot *particle = animated_particle_pool_alloc();

    if (particle != 0) {
        shape_player_init(&particle->animation, shape);
        particle->pos[0] = center[0] + op_random(2.0f);
        particle->pos[1] = center[1];
        particle->pos[2] = center[2] + op_random(2.0f);
        particle->pos[3] = 1.0f;
        particle->velocity[0] = op_random(0.1f);
        particle->velocity[1] = -(op_random_p(0.1f) + 0.2f);
        particle->velocity[2] = op_random(0.1f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = 0.0f;
        particle->acceleration[2] = 0.0f;
        particle->accelerationScale = 1.0f;
        particle->acceleration[1] = 0.01f;
        particle->baseScale = (op_random(0.2f) + 1.0f) * 0.2f;
        particle->life = -1;
        particle->colorDuration = 0;
        particle->endColor.rgba[0] = 140;
        particle->endColor.rgba[1] = 150;
        particle->endColor.rgba[2] = 180;
        particle->endColor.rgba[3] = 24;

        if ((g_SgFrameCount & 7) == 0) {
            particle = animated_particle_pool_alloc();
            if (particle != 0) {
                shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_ICE_SHARD);
                shape_player_init(&particle->animation, shape);
                particle->pos[0] = center[0] + op_random(2.0f);
                particle->pos[1] = center[1];
                particle->pos[2] = center[2] + op_random(2.0f);
                particle->pos[3] = 1.0f;
                particle->velocity[0] = op_random(0.25f);
                particle->velocity[1] = -op_random_p(0.5f);
                particle->velocity[2] = op_random(0.25f);
                particle->angle = op_random(3.1415927f);
                particle->acceleration[0] = 0.0f;
                particle->acceleration[2] = 0.0f;
                particle->accelerationScale = 1.0f;
                particle->acceleration[1] = 0.025f;
                particle->baseScale = (op_random(0.2f) + 1.0f) * 0.02f;
                particle->life = -1;
                particle->colorDuration = 0;
            }
        }
    }
}

void reels_elem_spawn_water_particles(float *center)
{
    AnimatedParticleSlot *particle;
    ShapeAnimation *shape;

    if ((g_SgFrameCount & 3) == 0) {
        particle = animated_particle_pool_alloc();
        if (particle != 0) {
            shape = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_BUBBLE);
            shape_player_init(&particle->animation, shape);
            particle->pos[0] = center[0] + op_random(2.0f);
            particle->pos[1] = center[1];
            particle->pos[2] = center[2] + op_random(2.0f);
            particle->pos[3] = 1.0f;
            particle->velocity[0] = op_random(0.1f);
            particle->velocity[1] = op_random_p(0.05f) + 0.1f;
            particle->velocity[2] = op_random(0.1f);
            particle->angle = op_random(3.1415927f);
            particle->acceleration[0] = 0.0f;
            particle->acceleration[2] = 0.0f;
            particle->accelerationScale = 1.0f;
            particle->acceleration[1] = -0.01f;
            particle->baseScale = (op_random(0.2f) + 1.0f) * 0.02f;
            particle->startColor.rgba[3] = 0xA0;
            particle->endColor.rgba[3] = 0;
            particle->life = 0x20;
            particle->colorDuration = 0x20;
        }
    }
}
