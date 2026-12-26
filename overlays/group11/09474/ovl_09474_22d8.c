#include "common.h"
#include "ovl_resident.h"
#include "p8_api.h"

void yojimbo_summon_get_staff_tip_pos(float *out_pos)
{
    Ch_OptposGet(effect_target_get_weapon_handle(0, 0), 0xE, out_pos);
}
