#include "common.h"
#include "p8_api.h"

void zanmato_get_blade_tip_pos(float *out_pos)
{
    effect_target_get_opt_pos(0, 12, out_pos);
}
