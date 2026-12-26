#include "ego_bg_val_l.h"

void EgoBgValL_start_fade_with_threshold(BgScaleFadeEnd *arg)
{
    EgoBgValL *light;

    EgoBgValL_start_fade(&arg->fade);
    light = arg->fade.light;
    light->endThreshold = arg->endThreshold;
    light->flags |= 4;
}
