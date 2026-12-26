/* Effect 09411: particles around one actor of an event scene; no command uses this effect. This init takes the actor
 * that the event script has bound and starts a scene script: two particle groups on attach point 2 of the actor, then
 * small particles from four other attach points at two moments of its motion, one group at the origin of the scene
 * and one on the ground under the actor. It ends when the particles are done. */
#include "ffx/types.h"
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern int g_effect_id;
extern P8Targets g_targets;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern u8 *g_shape_packet_buf;
extern P8PppMgr g_particle_mgr;
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern EffectScript g_scene_script;
extern EffectScriptWord g_scene_script_code[];

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_SIMPLE_PARTICLES = 0x160000
};

int klikk_appear_scene_init(void)
{
    u8 *memory = g_work_mem;
    P8Task *task;

    g_particle_heap_buf = memory;
    g_ppp_packet_buf = memory + WORK_PPP_PACKETS;
    g_shape_packet_buf = memory + WORK_SHAPE_PACKETS;
    g_targets.chr = 0x14;
    g_targets.count = 0;
    effect_targets_init_field(g_effect_id);
    {
        P8PppMgr *mgr = &g_particle_mgr;
        mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
        particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
    }
    effect_script_start(&g_scene_script, g_scene_script_code);
    task = effect_task_alloc(shape_draw_work_reset_packet);
    task->group = 1;
    effect_task_enqueue(task);
    simple_particle_pool_init(memory + WORK_SIMPLE_PARTICLES, 0x100);
    task = effect_task_alloc(effect_script_particles_poll);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
