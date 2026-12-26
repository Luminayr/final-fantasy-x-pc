/* Effect 09523: init of a small scene without a battle command. Its effect script starts the same particle four times
 * at a fixed place of the map: it is stopped after 15, 40 and 16 frames and started again, and the fourth one plays
 * to its end. The start and stop callbacks are in ovl_09523_0bd0.c. No characters are moved and no damage is applied. */
#include "ffx/types.h"
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScript g_scene_script;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;

int baaj_door_expl_scene_init(void)
{
    u8 *memory = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;

    g_ppp_packet_buf = memory + 0x40000;
    g_particle_heap_buf = memory;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_task_enqueue(effect_task_alloc(effect_script_particles_poll));
    return 0;
}
