/* Effect 09607 (Hellfire): task that runs the scene script and a second script for the camera every frame. The caster
 * leaps up, two beams fly on curves from its bones 17 and 55 to the ground at the targets, and a burst goes off
 * there. The caster then holds up a slab with the texture of the map floor and throws it; it breaks into 18 pieces.
 * At the end three particles hit each target, and the last one applies the damage. */
#include "p8_motion.h"
#include "effect_script.h"
#include "model_particle_scene.h"
#include "vu0.h"
#include "scene_scripts.h"
#include "p8_api.h"

extern ParticleScene9607 *g_scene_work;
extern P8Motion g_caster_motion_seq;
extern void effect_camera_free_thunk(P8Task *);

void dark_hellfire_script_task(P8Task *task)
{
    ParticleScene9607 *scene = g_scene_work;

    if (run_scene_scripts() == 0) {
        PlaceCasterAtSource(scene);
        effect_motion_seq_update(&g_caster_motion_seq);
        effect_camera_update_all();
    } else {
        scene->finished = 1;
        effect_camera_free_thunk(task);
        effect_task_free(task);
    }
}
