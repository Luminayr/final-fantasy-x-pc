#include "scene.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern Scene9642 *g_scene_work;

void shiva_summon_short_fade_blur_in(void)
{
    Scene9642 *scene = g_scene_work;
    BlurTrack *blur;

    effect_screen_fade_gray_start(&scene->fades[0], 1.0f, 0.5f, 1, 0);
    blur = &scene->blur;
    blur->onFinish = 0;
    blur->start = 0x64;
    blur->end = 0;
    blur->delay = 0;
    effect_screen_blur_start(blur, 0x96);
    Sg_SetFocus(0, 0x10000);
    Sg_SetFocus(1, 0x8000);
}
