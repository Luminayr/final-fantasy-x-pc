#include "model_particle_scene.h"
#include "p8_api.h"

extern int g_effect_id;
extern P8PppMgr g_particle_mgr;
extern ParticleScene9649 *g_scene_work;
extern void *g_ppp_packet_ptr;
extern void MsEffectTerminate(int);
void hellfire_particle_task(P8Task *task)
{
    ParticleScene9649 *scene = g_scene_work;
    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_ptr) == 1 && scene->acknowledged == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
