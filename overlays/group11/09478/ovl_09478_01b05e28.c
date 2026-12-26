#include "paired_scene.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern u8 *g_ppp_packet_buf;
extern Scene9478 *g_scene;
extern struct P8PppMgr g_particle_mgr;
extern int g_effect_id;

void zanmato_particle_task(P8Task *task)
{
    Scene9478 *scene = g_scene;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && scene->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
