#include "p8_motion.h"
#include "effect_script.h"
#include "particle_part_scene.h"
#include "externs.h"
#include "vu0.h"
#include "scene_scripts.h"
#include "p8_api.h"

extern PartScene9612 *g_scene_work;
extern P8Motion g_caster_motion_seq;

extern void effect_camera_free_thunk(P8Task *);

void dark_ifrit_summon_script_task(P8Task *task) {
    PartScene9612 *scene = g_scene_work;
    s32 finished;

    finished = run_scene_scripts();
    if (finished == 0) {
        MMI_COPY_VEC_A3(scene->matrix[3], scene->position);
        effect_motion_seq_update(&g_caster_motion_seq);
        effect_camera_update_all();
    } else {
        scene->finished = 1;
        effect_camera_free_thunk(task);
        effect_task_free(task);
    }
}
