#include "common.h"

#include "yojimbo_scene.h"
#include "externs.h"
#include "ovl_resident.h"

void yojimbo_summon_particle_task(P8Task *task)
{
    YojimboWork *work = g_scene;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
