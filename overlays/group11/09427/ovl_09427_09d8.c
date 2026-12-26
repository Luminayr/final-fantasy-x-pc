/* Effect 09427: starts a single particle effect at the world origin and ends when it is over. The scene script has
 * only two instructions, a call of ice_crack_start_cb and a stop. The camera, target and sound instructions in the
 * other files of this directory belong to the shared effect script interpreter. No battle command uses it. */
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

int ice_crack_scene_init(void)
{
    u8 *memory = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_ppp_packet_buf = memory + 0x40000;
    g_particle_heap_buf = memory;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    effect_script_start(&g_scene_script, g_scene_script_code);
    task = effect_task_alloc(effect_script_particles_poll);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
