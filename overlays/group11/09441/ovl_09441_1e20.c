#include "scene.h"
#include "p8_api.h"

void tornado_vortex_advance_step(void) {
    float pos[4];
    SceneWork_09441 *scene = g_scene;
    float t;
    s32 i;

    if (scene->moveFrames > 0) {
        scene->moveFrames--;
    }
    t = (float)scene->moveFrames / 120.0f;
    for (i = 0; i < 3; i++) {
        float diff = scene->center[i] - scene->moveStart[i];
        pos[i] = scene->moveStart[i] + curve_blend_5pt(diff, diff * 0.99f, diff * 0.9f, diff * 0.5f, 0.0f, t);
    }

    scene->objects[0].trans.v.x = pos[0];
    scene->objects[0].trans.v.z = pos[2];
}
