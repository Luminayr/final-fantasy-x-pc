/* The same in 80 overlays (units.json lists them), here for 09427 (ice cracks on Lake Macalania): one step of a
 * screen depth that runs through a table of keys. At its end it takes the last key and the ramp stops. */
#include "effect_camera.h"
#include "p8_api.h"

void effect_camera_depth_step_table(EffectRamp *ramp, float *out)
{
    float *keys = ramp->table;
    if (--ramp->left != 0) {
        ramp->a += ramp->b;
        *out = float_table_sample_smooth(ramp->a, keys, ramp->len, 1);
    } else {
        ramp->type = 0;
        keys += ramp->len - 1;
        *out = *keys;
    }
}
