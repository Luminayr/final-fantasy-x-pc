#include "common.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern u8 *g_scene;

void zanmato_fade_in(void)
{
    u8 *scene = g_scene;

    Sg_SetFocus(0, 0x8000);
    Sg_SetFocus(1, 0x10000);
    effect_screen_fade_gray_start(scene + 0x17B0, 1.0f, 0.7f, 0x1E, 0);
}
