/* Effect 09559 (Delta Attack): the pool of 32 curves: empty all places, count their frames, find a free
 * one among the last 29; the first three are not given out. */
#include "scene.h"

extern SceneCurve g_curve_pool_dynamic[29];

void scene_curve_pool_init(void) {
    int i;
    for (i = 31; i >= 0; i--) {
        g_curve_pool[i].shape = 0;
    }
}

void scene_curve_pool_tick(void) {
    int i;
    for (i = 0; i < 32; i++) {
        g_curve_pool[i].frame++;
    }
}

SceneCurve *scene_curve_pool_alloc(void) {
    SceneCurve *curve = g_curve_pool_dynamic;
    do {
        if (curve->shape == 0) {
            return curve;
        }
        curve++;
    } while (curve < &g_curve_pool_dynamic[29]);
    return 0;
}
