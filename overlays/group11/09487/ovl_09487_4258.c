/* Effect 09487 (Death Fury): the brightness of the battle map. It goes down to 0.3 in 15 frames; when all hits are
 * done it comes back in 20, and the function returns 0 at the end. */
#include "common.h"
#include "p7_overlay.h"

extern float g_screen_brightness;
extern int g_hits_done;


int death_fury_screen_darken_step(void)
{
    float color_scale[4];
    int color_offset[4];
    float brightness;

    if (g_hits_done != 0) {
        g_screen_brightness += 0.035000002f;
        g_screen_brightness = (g_screen_brightness < 0.30000001192092896f) ? 0.30000001192092896f : ((g_screen_brightness > 1.0f) ? 1.0f : g_screen_brightness);
        if (g_screen_brightness == 1.0f) {
            return 0;
        }
    } else {
        g_screen_brightness -= 0.046666666865348816f;
        g_screen_brightness = (g_screen_brightness < 0.30000001192092896f) ? 0.30000001192092896f : ((g_screen_brightness > 1.0f) ? 1.0f : g_screen_brightness);
    }
    brightness = g_screen_brightness;
    color_offset[0] = 0x80;
    color_offset[1] = 0x80;
    color_offset[2] = 0x80;
    color_offset[3] = 0x80;
    color_scale[0] = brightness;
    color_scale[1] = brightness;
    color_scale[2] = brightness;
    color_scale[3] = brightness;
    yiSetColorScale(color_scale);
    yiSetColorOffset(color_offset);
    return 1;
}
