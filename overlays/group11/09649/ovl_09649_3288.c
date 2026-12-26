/* Effect 09649 (Hellfire): the slab in its three phases: the caster holds it, it flies, it is in 18 pieces. */
#include "model_particle_scene.h"

extern ParticleScene9649 *g_scene_work;
extern void hellfire_draw_slab_particles(void);
extern void hellfire_slab_emitter_hold_step(void);
extern void hellfire_slab_phase1_update(void);
extern void hellfire_debris_particle_step(void);

void hellfire_slab_emitter_task(P8Task *task)
{
    switch (g_scene_work->emitter.phase) {
    case HELLFIRE_SLAB_HELD:
        hellfire_slab_emitter_hold_step();
        break;
    case HELLFIRE_SLAB_THROWN:
        hellfire_slab_phase1_update();
        break;
    case HELLFIRE_SLAB_BROKEN:
        hellfire_debris_particle_step();
        break;
    }
    hellfire_draw_slab_particles();
}
