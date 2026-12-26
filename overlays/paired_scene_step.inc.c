/* The script task of Yojimbo's Zanmato. */
#include "effect_script.h"
#include "vu0.h"
#include "scene_scripts.h"
#include "p8_api.h"
#include "p8_motion.h"

extern SceneWork *g_scene;
extern P8Motion g_motion_seq;
extern P8Motion g_blade_motion_seq;

extern void zanmato_scene_cleanup(void);

void zanmato_script_task(P8Task *task)
{
    SceneWork *st = g_scene;

    if (run_scene_scripts() == 0) {
        MMI_COPY_VEC_A3(&st->scene.transforms[0].r[3], &st->scene.poses[0].position);
        MMI_COPY_VEC_A3(&st->scene.transforms[1].r[3], &st->scene.poses[1].position);
        effect_motion_seq_update(&g_motion_seq);
        effect_motion_seq_update(&g_blade_motion_seq);
        effect_camera_update_all();
    } else {
        st->finished = 1;
        zanmato_scene_cleanup();
        effect_task_free(task);
    }
}
