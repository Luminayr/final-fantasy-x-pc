#include "triangle_scene.h"
#include "p8_api.h"

extern s32 g_caster_prop_motion_seq_done;
extern s32 g_caster_motion_seq_done;

void kozuka_init_state(void) {
    TriangleScene *scene = g_scene;

    effect_target_get_pos(-1, scene->origin, 0);
    scene->yaw = effect_target_get_yaw(-1);
    scene->ready = 0;
    scene->triangleTask = 0;
    scene->modelTask = 0;
    g_caster_motion_seq_done = 1;
    g_caster_prop_motion_seq_done = 1;
}
