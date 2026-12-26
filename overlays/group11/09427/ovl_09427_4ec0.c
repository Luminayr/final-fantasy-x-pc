/* The same in 80 overlays (units.json lists them), here for 09427 (ice cracks on Lake Macalania): makes one camera of
 * the effect the active one and returns the number of the one before. */
#include "effect_camera.h"

extern int g_active_camera_index;
extern EffectCamera g_effect_cameras[];

int effect_camera_set_active(int index)
{
    int prev = g_active_camera_index;
    g_active_camera_index = index;
    g_effect_cameras[prev].active = 0;
    g_effect_cameras[index].active = 1;
    return prev;
}

int effect_camera_get_active(void)
{
    return g_active_camera_index;
}
