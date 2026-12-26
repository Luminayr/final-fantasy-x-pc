/* Effect 09413: one particle effect on the ground under an actor of an event scene, turned as the actor is; no
 * command uses this effect. This init takes the actor that the event script has bound and starts a scene script whose
 * only step is field_aura_start_cb, which starts the particles. The effect ends when they are finished. */
#include "p8_particle_setup.h"

#include "effect_script.h"
#include "common.h"
#include "p8_api.h"
#include "ffx/types.h"

extern int g_effect_id;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern s32 g_targets[2];
extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScript g_scene_script;
extern P8PppMgr g_particle_mgr;

s32 field_aura_scene_init(void)
{
    u8 *memory = g_work_mem;
    P8PppMgr *mgr;

    g_particle_heap_buf = memory;
    g_ppp_packet_buf = memory + 0x40000;
    g_targets[0] = 0x14;
    g_targets[1] = 0;
    effect_targets_init_field(g_effect_id);
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_task_enqueue(effect_task_alloc(effect_script_particles_poll));
    return 0;
}
