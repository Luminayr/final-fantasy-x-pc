#include "common.h"
#include "scene.h"
#include "ovl_resident.h"

extern int g_effect_id;
extern u32 g_caster_motion_seq_done;

void energy_rain_particle_task(P8Task *task)
{
    EnergyRainWork *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1) {
        if (work->finished == 1) {
            MsEffectTerminate(g_effect_id);
        }
    }
}

void energy_rain_init_state(void)
{
    EnergyRainWork *work = g_scene_work;

    work->damageLimit = MsGetDamageLimit(g_effect_id, effect_target_get_chr_id(0));
    effect_caster_face_target(work->target, 10, 4);
    work->finished = 0;
    work->afterimage = -1;
    g_caster_motion_seq_done = 1;
}
