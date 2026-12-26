#include "motion.h"
#include "p8_api.h"

void slice_dice_set_targets_visible(int visible)
{
    int i;

    for (i = 0; i < g_targets.count; i++) {
        effect_target_set_visible(i, visible);
    }
}
