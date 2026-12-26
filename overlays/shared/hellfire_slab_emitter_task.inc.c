/* Shared: the slab of ground is held, then thrown, then its 18 pieces fly apart. */
#include "model_particle_scene.h"

extern ParticleScene9607 *g_scene_work;

void hellfire_slab_emitter_hold_step(void);
void hellfire_slab_emitter_throw_step(void);
void hellfire_debris_particle_step(void);
void hellfire_draw_slab_particles(void);

void hellfire_slab_emitter_task(P8Task *task)
{
    switch (g_scene_work->emitter.phase) {
    case HELLFIRE_SLAB_HELD:
        hellfire_slab_emitter_hold_step();
        break;
    case HELLFIRE_SLAB_THROWN:
        hellfire_slab_emitter_throw_step();
        break;
    case HELLFIRE_SLAB_BROKEN:
        hellfire_debris_particle_step();
        break;
    }
    hellfire_draw_slab_particles();
}
