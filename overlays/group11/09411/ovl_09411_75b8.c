/* Effect 09411 (event scene with Klikk): the pool of simple particles. The init marks all as free and starts the task
 * that updates them; the alloc looks for a free one from the place behind the last one given out, and returns 0 if
 * all are in use. */
#include "p8_types.h"
#include "simple_particle.h"

extern SimpleParticle *g_simple_particle_pool;
extern int g_simple_particle_next_index;
extern int g_simple_particle_pool_size;
extern int g_part_unk;

extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);
extern void simple_particle_pool_update(P8Task *);

void *simple_particle_pool_init(SimpleParticle *buf, int count)
{
#include "shared/pool_part_09286_body.inc.c"
}

SimpleParticle *simple_particle_pool_alloc(void)
{
    int i;
    int index = g_simple_particle_next_index;

    for (i = 0; i < g_simple_particle_pool_size; i++) {
        SimpleParticle *particle = &g_simple_particle_pool[index];
        index++;
        if (index >= g_simple_particle_pool_size) {
            index = 0;
        }
        if (!particle->active) {
            particle->active = 1;
            particle->shape.startColor.packed = 0x80808080;
            particle->shape.colorFrame = 0;
            particle->shape.endColor.packed = 0x80808080;
            g_simple_particle_next_index = index;
            particle->flags = 0;
            return particle;
        }
    }
    return 0;
}
