#include "common.h"

#include "wakizashi.h"
#include "externs.h"
#include "p8_api.h"

extern int g_effect_id;

extern void MsEffectTerminate(int);

void wakizashi_particle_task(P8Task *task)
{
    WakizashiScene *scene = g_scene;

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && scene->scriptDone == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
