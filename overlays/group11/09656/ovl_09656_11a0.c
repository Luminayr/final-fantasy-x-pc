/* Effect 09656 (Hellfire, underwater): the task that runs the two scripts every frame, then the motion of the caster
 * and the camera. When the scene script has ended it frees the camera and ends itself. */
#include "p8_motion.h"
#include "effect_script.h"
#include "model_particle_scene.h"
#include "vu0.h"
#include "scene_scripts.h"
#include "p8_api.h"

extern ParticleScene9607 *g_scene_work;
extern P8Motion g_caster_motion_seq;

extern void effect_camera_free_thunk(P8Task *);

void dark_hellfire_script_task(P8Task *task) {
    ParticleScene9607 *scene = g_scene_work;
    s32 done;

    done = run_scene_scripts();
    if (done == 0) {
        PlaceCasterAtSource(scene);
        effect_motion_seq_update(&g_caster_motion_seq);
        effect_camera_update_all();
    } else {
        scene->finished = 1;
        effect_camera_free_thunk(task);
        effect_task_free(task);
    }
}
