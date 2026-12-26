#include "common.h"
#include "yojimbo_scene.h"
#include "ovl_resident.h"

void yojimbo_summon_darken_focus_start(void)
{
    YojimboWork *work = g_scene;

    Sg_SetFocus(0, 0x10000);
    Sg_SetFocus(1, 0x20000);
    effect_screen_fade_gray_start(&work->fade, 1.0f, 0.5f, 30, 0);
}
