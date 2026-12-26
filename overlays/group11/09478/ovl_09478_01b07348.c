#include "vu0.h"
#include "paired_scene.h"
#include "p8_api.h"

extern Scene9478 *g_scene;

void zanmato_blade_draw_stop(void)
{
    Scene9478 *work = g_scene;

    MMI_COPY_VEC_A3(&work->scene.poses[1].rotation.q, &work->scene.poses[0].rotation.q);
    MMI_COPY_VEC_A3(&work->scene.poses[1].position.q, &work->scene.poses[0].position.q);
    effect_target_make_scale_rot_mtx(0, work->scene.transforms[1].r, &work->scene.poses[1].rotation);
    if (work->scene.bladeTask != 0) {
        effect_task_free(work->scene.bladeTask);
        work->scene.bladeTask = 0;
    }
}
