#include "common.h"

#include "ovl_resident.h"
#include "timed_effect.h"
extern float g_screen_color_scale;
extern TtRing g_tt_scene;

int reaper_render_enable_init(void)
{
    yiRenderEnable(4);
    g_screen_color_scale = 1.0f;
    return 1;
}

int doom_screen_darken_update(void)
{
    float colorScale[4];
    int colorOffset[4];
    float scale;

    if (g_tt_scene.frame >= 176) {
        g_screen_color_scale += 0.035000002f;
        g_screen_color_scale = (g_screen_color_scale < 0.30000001192092896f) ? 0.30000001192092896f : ((g_screen_color_scale > 1.0f) ? 1.0f : g_screen_color_scale);
        if (g_screen_color_scale == 1.0f) {
            return 0;
        }
    } else {
        g_screen_color_scale -= 0.046666666865348816f;
        g_screen_color_scale = (g_screen_color_scale < 0.30000001192092896f) ? 0.30000001192092896f : ((g_screen_color_scale > 1.0f) ? 1.0f : g_screen_color_scale);
    }
    scale = g_screen_color_scale;
    colorScale[0] = scale;
    colorScale[1] = scale;
    colorScale[2] = scale;
    colorScale[3] = scale;
    colorOffset[0] = 0x80;
    colorOffset[1] = 0x80;
    colorOffset[2] = 0x80;
    colorOffset[3] = 0x80;
    yiSetColorScale(colorScale);
    yiSetColorOffset(colorOffset);
    return 1;
}
