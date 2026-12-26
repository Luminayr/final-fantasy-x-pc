#include "ego_bg_val_l.h"
#include "vu0_overlay.h"

/* With `mode` the scales approach their targets by the share `rate` of the rest in every frame. */
void EgoBgValL_start_fade(BgScaleFade *arg)
{
    EgoBgValL *light = arg->light;

    light->rate = arg->rate;
    light->progress = 0.0f;
    if (arg->mode != 0) {
        light->flags |= 1;
    } else {
        light->flags &= ~1;
        OVL_SUB_XYZW_2_NR(&light->scaleDelta, &light->targetScale, &light->scale, &light->fogScaleDelta,
                          &light->targetFogScale, &light->fogScale);
    }
}
