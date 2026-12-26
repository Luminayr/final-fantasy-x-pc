#include "particle_part_scene.h"
#include "externs.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern u8 *g_ppp_packet_buf;
extern struct P8PppMgr g_particle_mgr_cfg1;
extern struct P8PppMgr g_particle_mgr_cfg2;
extern PartScene9612 *g_scene_work;

void ifrit_summon_particles_task(P8Task *task)
{
    PartScene9612 *scene = g_scene_work;
    int done0, done1, done2;

    done0 = particle_mgr_update(&g_particle_mgr_cfg0, g_ppp_packet_buf);
    done1 = particle_mgr_update(&g_particle_mgr_cfg1, 0);
    done2 = particle_mgr_update(&g_particle_mgr_cfg2, 0);
    if (done0 == 1 && done1 == 1 && done2 == 1 && scene->finished == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
