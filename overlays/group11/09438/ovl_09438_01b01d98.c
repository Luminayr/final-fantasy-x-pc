#include "scene.h"
#include "vu0.h"
#include "vu0_overlay.h"
#include "p8_math.h"

extern void effect_target_make_scale_mtx(s32, float *);
extern void effect_target_make_scale_rot_mtx(s32, float *, float *);
extern void effect_target_set_transparent(s32, float, s32);
extern void effect_target_set_visible_appear(s32, s32);

void shooting_star_eject_flight_task(P8Task *task)
{
    SceneWork_09438 *work = g_scene_work;
    float *vel;
    float *pos;
    float *matrix;

    {
        float *angle = &work->rot[0];
        float turned = wrapped_angle(*angle + 0.0314159282f);
        *angle = turned;
    }

    {
        float *angle = &work->rot[1];
        float turned = wrapped_angle(*angle + 0.0628318563f);
        *angle = turned;
    }

    vel = work->vel;
    VU0_ADD_XYZ_SRC_FIRST(vel, vel, work->acc);

    pos = work->pos;
    VU0_ADD_XYZ_INPLACE(pos, vel);

    matrix = work->matrix;
    effect_target_make_scale_mtx(0, matrix);
    effect_target_make_scale_rot_mtx(0, matrix, work->rot);

    MMI_COPY_VEC_A3(&work->matrix[12], pos);

    work->flightFrames--;
    if (work->flightFrames == 10) {
        effect_target_set_transparent(0, 0.0f, 10);
    }
    if (work->flightFrames <= 0) {
        effect_target_set_visible_appear(0, 0);
        effect_task_free(task);
    }
}
