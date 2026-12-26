/* Effect 09631 (Summon, Bahamut): one frame of the first descent. He falls by 15 units, the spin slows down, and the
 * four trails become more visible. The task draws his model as it fades and counts the frames. */
#include "scene.h"
#include "p8_math.h"
#include "p8_api.h"

extern void bahamut_summon_draw_fading_model(void);

void bahamut_summon_descent_spin_step(void) {
    DarkBahamutWork *scene = g_scene_work;
    ModelTrail *trail;
    s32 i;

    scene->velocity[1] -= scene->target[1];
    wrap_angle(&scene->angles[1], scene->velocity[1]);

    effect_target_make_scale_rot_mtx(-1, scene->model, scene->angles);
    scene->position[1] += 15.0f;

    trail = scene->set.trails;
    for (i = 0; i < 4; i++, trail++) {
        if (trail->startColor.rgba[3] < 24) {
            trail->startColor.rgba[3]++;
        }
    }
}

void bahamut_summon_fading_model_task(P8Task *task) {
    DarkBahamutWork *scene = g_scene_work;

    if (scene->set.fadeFrames > 0) {
        scene->set.fadeFrames--;
    }
    bahamut_summon_draw_fading_model();
}
