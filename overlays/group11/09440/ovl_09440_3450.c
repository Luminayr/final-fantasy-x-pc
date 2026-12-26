/* Effect 09440 (Banishing Blade): starts the paths of the scene, three of them or four, depending on g_limit_mode.
 * With four paths a fade of the screen belongs to it. */
#include "common.h"
#include "paths.h"

extern int g_limit_mode;

void banishing_blade_three_paths_start(void);
void banishing_blade_four_paths_start(void);

void banishing_blade_paths_dispatch(void)
{
    EffectWork *work = g_scene_work;

    if (g_limit_mode == 0) {
        banishing_blade_three_paths_start();
        return;
    }
    banishing_blade_four_paths_start();
    effect_screen_fade_gray_start(&work->tracks[2], 0.6f, 1.0f, 30, 110);
    work->tracks[2].start[0] = 0.7f;
}
