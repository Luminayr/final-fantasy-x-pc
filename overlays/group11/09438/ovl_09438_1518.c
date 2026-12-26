/* Effect 09438 (Shooting Star): the init sets up the particles and starts the scene script. The caster runs to the
 * first target and skids to a stop in dust, the script waits for the overdrive input, and the impact applies the
 * damage to all targets. If the input was good and the hit inflicted a status, the first target flies away spinning
 * and disappears. Then the caster returns. Also used by 09440 (Banishing Blade). */
#include "p8_particle_setup.h"
#include "effect_script.h"
#include "scene.h"
#include "externs.h"
#include "p8_api.h"

extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern void effect_scene_script_task(P8Task *);
extern void effect_scene_particle_task(P8Task *);
extern void *g_particle_heap_buf;
extern EffectScript g_scene_script;
extern u8 *g_framebuffer_save_buf;
extern u8 g_work_mem[];

extern void effect_scene_init_state(void);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_FRAMEBUFFER = 0x180000,
    WORK_ANIMATED_PARTICLES = 0x1E8000,
    WORK_SCENE = 0x1F8000
};

int effect_script_anim_scene_init(void)
{
    P8PppMgr *mgr;
    u8 *memory = g_work_mem;
    P8Task *task;

    g_particle_heap_buf = memory;
    g_ppp_packet_buf = memory + WORK_PPP_PACKETS;
    mgr = &g_particle_mgr;
    g_shape_packet_buf = memory + WORK_SHAPE_PACKETS;
    g_framebuffer_save_buf = memory + WORK_FRAMEBUFFER;
    g_scene_work = (SceneWork_09438 *)(memory + WORK_SCENE);
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
    effect_scene_init_state();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_set_map_color_mod(1);
    task = effect_task_alloc(effect_scene_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    animated_particle_pool_init(memory + WORK_ANIMATED_PARTICLES, 0x200);
    task = effect_task_alloc(effect_scene_particle_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
