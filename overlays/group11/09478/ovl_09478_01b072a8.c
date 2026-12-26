/* Effect 09478 (Zanmato): lays the blade on its side, 15 units higher, and starts the task that draws it. The blade
 * itself does not turn: after 15 frames the reflection on it does, for 48. */
#include "paired_scene.h"
#include "vu0.h"
#include "p8_api.h"

extern Scene9478 *g_scene;
extern void zanmato_blade_draw_task(P8Task *);

void zanmato_blade_draw_start(void)
{
    Scene9478 *work = g_scene;
    P8Task *task;

    work->scene.offsetY = 0;
    work->scene.offsetZ = 0;
    work->scene.angle = 0.15707963705062866f;
    work->scene.reflectionDelay = 15;
    work->scene.reflectionFrames = 48;

    MMI_COPY_VEC_A3(work->scene.poses[1].rotation.f, work->scene.poses[0].rotation.f);

    work->scene.poses[1].rotation.v.z = -1.5707963705062866f;
    work->scene.poses[1].position.v.y -= 15.0f;
    effect_target_make_scale_rot_mtx(0, work->scene.transforms[1].r, work->scene.poses[1].rotation.f);

    work->scene.bladeTask = effect_task_alloc(zanmato_blade_draw_task);
    effect_task_enqueue(work->scene.bladeTask);
}
