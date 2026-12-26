#include "common.h"
#include "ovl_resident.h"
#include "scene.h"

extern int g_effect_id;
extern int g_caster_motion_seq_done;

void energy_rain_uw_init_state(void)
{
    EnergyRainWork *work = g_scene_work;

    effect_target_get_pos(-1, &work->origin, 0);
    work->yaw = effect_target_get_yaw(-1);
    work->success = MsGetDamageLimit(g_effect_id, effect_target_get_chr_id(0));
    work->afterimage = -1;
    work->finished = 0;
    g_caster_motion_seq_done = 1;
}
