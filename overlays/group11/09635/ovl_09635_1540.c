/* Effect 09635 (Hellbiter): the screen gets bright again after the strikes. */
#include "scene.h"

void hellbiter_fade_restore_cb(void)
{
    P8Fade *fade = &g_scene_work->fade;

    effect_screen_fade_gray_start(fade, 0.5f, 1.0f, 30, 0);
    fade->start[1] = 0.65f;
}
