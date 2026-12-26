#include "common.h"
#include "externs.h"
#include "scene.h"
#include "ovl_resident.h"

void energy_rain_uw_particle_task(P8Task *task)
{
    EnergyRainWork *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->finished == 1) {
        effect_target_set_org_mtx(-1, 0);
        MsEffectTerminate(g_effect_id);
    }
}
