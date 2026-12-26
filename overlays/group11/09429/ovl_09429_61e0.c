/* Effect 09429 (Rainbow, Photon Wings): takes the next free particle from the pool, which is searched as a ring from
 * the place behind the last one, and gives it the usual values. Returns 0 if all are in use. */
#include "attached_particle.h"
extern AttachedParticle *g_attached_particle_pool;
extern s32 g_attached_particle_next_index;
extern s32 g_attached_particle_pool_size;

AttachedParticle *attached_particle_pool_alloc(void)
{
    s32 i;
    s32 index = g_attached_particle_next_index;

    for (i = 0; i < g_attached_particle_pool_size; i++) {
        AttachedParticle *particle = &g_attached_particle_pool[index];
        index++;
        if (index >= g_attached_particle_pool_size) {
            index = 0;
        }
        if (particle->active == 0) {
            particle->startColor.packed = 0x80808080;
            particle->endColor.packed = 0x80808080;
            particle->delay = 0;
            particle->colorFrame = 0;
            particle->growFrames = 0;
            particle->scaleFactor = 1.0f;
            particle->flags = 0;
            particle->angularVelocity = 0.0f;
            particle->active = 1;
            g_attached_particle_next_index = index;
            return particle;
        }
    }
    return 0;
}
