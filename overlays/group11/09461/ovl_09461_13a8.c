/* Effect 09461 (Stone Breath): the pool for the particles of the breath: clouds, smoke and drops. The first function
 * sets it up and starts the task that draws them. The second takes the next free one, searching the pool as a ring, and
 * returns 0 if all are in use. */
#include "impact_particle.h"
#include "externs.h"
#include "p8_api.h"
extern ScaledBreathParticle *g_scaled_breath_particle_pool;
extern s32 g_scaled_breath_particle_next_index;
extern void stone_breath_particles_draw_task(P8Task *);

P8Task *scaled_breath_particle_pool_init(ScaledBreathParticle *particle, s32 count)
{
    s32 i;
    P8Task *task;

    g_scaled_breath_particle_pool = particle;
    for (i = 0; i < count; i++) {
        particle->active = 0;
        particle++;
    }
    g_scaled_breath_particle_next_index = 0;
    g_scaled_breath_particle_pool_size = count;
    g_scaled_breath_particle_active_count = 0;
    task = effect_task_alloc(&stone_breath_particles_draw_task);
    effect_task_enqueue(task);
    return task;
}

ScaledBreathParticle *scaled_breath_particle_pool_alloc(void)
{
    s32 i;
    s32 index;
    ScaledBreathParticle *particle;

    index = g_scaled_breath_particle_next_index;
    for (i = 0; i < g_scaled_breath_particle_pool_size; i++) {
        particle = &g_scaled_breath_particle_pool[index];
        index++;
        if (index >= g_scaled_breath_particle_pool_size) {
            index = 0;
        }
        if (particle->active == 0) {
            particle->motion.startColor.packed = 0x80808080;
            particle->motion.endColor.packed = 0x80808080;
            particle->endScale = 1.0f;
            particle->active = 1;
            particle->stopOnLastFrame = 0;
            particle->colorFrame = 0;
            particle->scaleDuration = 0;
            g_scaled_breath_particle_next_index = index;
            return particle;
        }
    }
    return 0;
}
