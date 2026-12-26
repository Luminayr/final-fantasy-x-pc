/* Shared: starts a fade of the light of the battle map. With `mode` it approaches its end by a share of the rest in each
 * frame, without it goes there in equal steps. */
#include "p6_overlay.h"
#include "model_light_fade.h"
#include "vu0_overlay.h"

void EgoBgVal_start_fade(LightFadeSetup *arg)
{
    ModelLight *light = arg->object;

    light->rate = arg->rate;
    light->progress = 0.0f;
    if (arg->mode != 0) {
        light->flags |= 1;
    } else {
        light->flags &= ~1;
        OVL_SUB_XYZW_2(light->colorDelta, light->color, light->currentColor, light->ambientDelta, light->factors,
                       light->currentAmbient);
    }
}
