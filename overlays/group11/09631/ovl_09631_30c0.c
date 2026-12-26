/* Effect 09631 (Summon, Bahamut): one frame of the second descent. He sinks by 8 units, more slowly than before, and
 * turns, with particles 6 and 7. Every 40 frames a new light starts at a random side of him, passes him from below to
 * above and is brightest in the middle. The other functions bring the background color back and the picture from
 * black in 20 frames, and stop the drawing of the model. */
#include "scene.h"

#include "p8_math.h"
#include "ovl_resident.h"
#include "p8_api.h"
extern void bahamut_summon_back_color_lerp_start(int *, s32);
extern void effect_set_map_draw_group2(s32);

void bahamut_summon_lit_descent_step(void) {
    DarkBahamutWork *scene = g_scene_work;
    float mtx[4][4];
    float offset[4];
    float phase;
    float light_level;
    FadeActor *burst;

    wrap_angle(&scene->angles[1], 0.031415928f);

    effect_target_make_scale_rot_mtx(-1, scene->model, scene->angles);

    burst = &scene->actors[6];
    burst->position[1] += 8.333333f;
    burst++;
    burst->position[1] += 8.333333f;
    scene->position[1] += 8.333333f;

    if (--scene->set.state == 0) {
        sceVu0UnitMatrix(mtx);
        sceVu0RotMatrixY(mtx, mtx, op_random(PI));
        offset[0] = 0.0f;
        offset[1] = 0.0f;
        offset[2] = op_random_p(10.0f) + 30.0f;
        offset[3] = 1.0f;
        sceVu0ApplyMatrix(offset, mtx, offset);
        scene->set.state = 40;
        scene->lightPositions[0][0] = scene->position[0] + offset[0];
        scene->lightPositions[0][1] = scene->position[1] + 50.0f;
        scene->lightPositions[0][2] = scene->position[2] + offset[2];
        scene->lightPositions[0][3] = 20.0f;
    }

    phase = (float)scene->set.state / 40.0f;
    scene->lightPositions[0][1] = (scene->position[1] - 100.0f) * (1.0f - phase) + (scene->position[1] + 100.0f) * phase;
    light_level = bezier_eval_quad(0.0f, 1.0f, 0.0f, phase);
    scene->lightColors[0][2] = light_level;
    scene->lightColors[0][1] = light_level;
    scene->lightColors[0][0] = light_level;

    Sg_SetFocus(0, rand() % 0x8000);
    Sg_SetFocus(1, rand() % 0x8000);
}

void bahamut_summon_restore_bg_and_fade(void) {
    int color[4];
    DarkBahamutWork *scene = g_scene_work;

    effect_get_saved_back_color(color);
    bahamut_summon_back_color_lerp_start(color, 20);
    effect_screen_fade_gray_start(&scene->fade, 0.0f, 1.0f, 20, 0);
    effect_set_map_draw_group2(0);
}

void bahamut_summon_stop_aux_task(void) {
    DarkBahamutWork *scene = g_scene_work;

    if (scene->set.drawTask != 0) {
        effect_task_free(scene->set.drawTask);
        scene->set.drawTask = 0;
    }
}
