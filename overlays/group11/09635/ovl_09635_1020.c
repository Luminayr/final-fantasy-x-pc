/* Effect 09635 (Hellbiter): the screen gets darker for the strikes. */
#include "scene.h"

void hellbiter_fade_dim_cb(void)
{
    P8Fade *fade = &g_scene_work->fade;

    effect_screen_fade_gray_start(fade, 1.0f, 0.5f, 30, 0);
    fade->end[1] = 0.65f;
}
