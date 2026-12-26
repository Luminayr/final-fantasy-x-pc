#include "effect_script.h"
#include "scene.h"
#include "p8_particle_setup.h"
#include "p8_api.h"

extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScriptWord g_camera_script_code[];
extern P8PppMgr g_particle_mgr;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern EffectScript g_camera_script;
extern Scene9642 *g_scene_work;
extern u8 *g_shape_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

extern void shiva_summon_short_script_task(P8Task *task);
extern void shiva_summon_particle_task(P8Task *task);
extern void shiva_summon_short_init_state(void);
extern void shiva_summon_camera_init(void);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x120000,
    WORK_ANIMATED_PARTICLES = 0x160000,
    WORK_SCENE = 0x180000
};

int shiva_summon_short_scene_start(void)
{
    u8 *mem = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_ppp_packet_buf = mem + WORK_PPP_PACKETS;
    g_particle_heap_buf = 0;
    g_shape_packet_buf = mem + WORK_SHAPE_PACKETS;
    g_scene_work = (Scene9642 *)(mem + WORK_SCENE);
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, mem, WORK_HEAP_SIZE);
    shiva_summon_short_init_state();
    shiva_summon_camera_init();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);
    task = effect_task_alloc(shiva_summon_short_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    animated_particle_pool_init(mem + WORK_ANIMATED_PARTICLES, 0x400);
    task = effect_task_alloc(shiva_summon_particle_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
