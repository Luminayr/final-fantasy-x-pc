#include "scene.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern int g_effect_id;
extern P8PppMgr g_particle_mgr;
extern u8 *g_ppp_packet_buf;
extern Scene9642 *g_scene_work;

void shiva_summon_particle_task(P8Task *task)
{
    Scene9642 *work = g_scene_work;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && work->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
