#include "ffx/types.h"
#include "effect_script.h"
#include "ffx/oef2.h"
#include "p8_types.h"
#include "p8_api.h"
#include "scene.h"

extern u8 g_work_mem[];
extern Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern EffectScript g_scene_script;
extern EffectScriptWord g_scene_script_code[];
extern EffectScript g_camera_script;
extern EffectScriptWord g_camera_script_code[];
extern void dark_yojimbo_summon_script_task(P8Task *);
extern void yojimbo_summon_particle_task(P8Task *);
extern P8PppMgr g_particle_mgr;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern u8 *g_shape_packet_buf;
extern s32 g_warp_grid_hook_id;

extern void dark_yojimbo_summon_init_state(void);
extern void yojimbo_summon_camera_init(void);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_ANIMATED_PARTICLES = 0x1B0000,
    WORK_PARTICLE_OBJECTS = 0x1D0000,
    WORK_SCENE = 0x1D1400
};

int dark_yojimbo_summon_scene_start(void) {
    u8 *base = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = base + WORK_PPP_PACKETS;
    g_shape_packet_buf = base + WORK_SHAPE_PACKETS;
    g_scene_work = (YojimboScene *)(base + WORK_SCENE);
    mgr->cfg = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_PARTICLES, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, base, WORK_HEAP_SIZE);
    dark_yojimbo_summon_init_state();
    yojimbo_summon_camera_init();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);
    g_warp_grid_hook_id = -1;
    particle_obj_pool_init(base + WORK_PARTICLE_OBJECTS, 16);
    task = effect_task_alloc(dark_yojimbo_summon_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    animated_particle_pool_init(base + WORK_ANIMATED_PARTICLES, 1024);
    task = effect_task_alloc(yojimbo_summon_particle_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
