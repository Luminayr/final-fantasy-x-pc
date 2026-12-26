#include "trail_scene.h"
#include "externs.h"

extern s32 g_animated_particle_next_index;

void *animated_particle_pool_init(void *buf, s32 count) {
    AnimatedParticleSlot *slots = buf;
    s32 i;
    P8Task *task;

    g_animated_particle_pool = slots;
    for (i = 0; i < count; i++) {
        slots->active = 0;
        slots++;
    }
    g_animated_particle_next_index = 0;
    g_animated_particle_pool_size = count;
    g_active_particle_count = 0;
    task = effect_task_alloc(animated_particle_pool_update_gated);
    effect_task_enqueue(task);
    return task;
}
