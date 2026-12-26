/* Effect 09609 (the reels of Wakka): sets up the pool of animated sprites and the task that runs it. */
#include "p8_types.h"
#include "animated_particle_slot.h"

extern AnimatedParticleSlot *g_animated_particle_pool;
extern int g_animated_particle_next_index;
extern int g_animated_particle_pool_size;
extern int g_active_particle_count;

extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);
extern void animated_particle_pool_update(P8Task *);

void *animated_particle_pool_init(AnimatedParticleSlot *buf, int count)
{
    int i;
    P8Task *task;

    g_animated_particle_pool = buf;
    for (i = 0; i < count; i++, buf++) {
        buf->active = 0;
    }
    g_animated_particle_next_index = 0;
    g_animated_particle_pool_size = count;
    g_active_particle_count = 0;
    task = effect_task_alloc(animated_particle_pool_update);
    effect_task_enqueue(task);
    return task;
}
