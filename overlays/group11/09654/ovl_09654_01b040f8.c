#include "paired_scene.h"

extern P8PppMgr g_particle_mgr;
extern void *g_ppp_packet_buf;
extern Scene9654 *g_scene;
extern int g_effect_id;

extern int particle_mgr_update(void *, void *);
extern void MsEffectTerminate(int);
void zanmato_particle_task(P8Task *task)
{
    Scene9654 *scene = g_scene;
    int done = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);

    if (done == 1 && scene->finished == done) {
        MsEffectTerminate(g_effect_id);
    }
}
