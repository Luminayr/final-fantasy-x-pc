/* Memory, tasks and scripts of Yojimbo's Zanmato (09478, short form 09654). The includer defines ZanmatoScene
 * and ZANMATO_SCENE_START; BLADE_MDC where the scene draws the blade from a copy. */
#include "p8_particle_setup.h"
#include "effect_script.h"
#include "common.h"
#include "effect_target_table.h"
#include "paired_scene.h"
#include "p8_api.h"

extern EffectTargetTable g_targets;
extern u8 g_work_mem[];
extern u8 *g_ppp_packet_buf;
extern u8 *g_particle_heap_buf;
extern u8 *g_shape_packet_buf;
extern u8 *g_slice_vertex_buf;
extern u8 *g_slice_tri_buf;
extern ZanmatoScene *g_scene;
extern P8PppMgr g_particle_mgr;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_particle_prop_ops[];
/* g_scene_script in the other files: with that name the compiler takes other registers */
extern EffectScript g_scene_event_script;
extern EffectScriptWord g_scene_script_code[];
extern EffectScript g_camera_script;
extern EffectScriptWord g_camera_script_code[];
extern void zanmato_script_task(P8Task *);
extern void zanmato_particle_task(P8Task *);

extern void zanmato_init_state(void);
extern void zanmato_camera_init(void);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x130000,
    WORK_SLICE_VERTICES = 0x150000,
    WORK_SLICE_TRIANGLES = 0x190000,
    WORK_BLADE_MDC = 0x210000,
    WORK_ANIMATED_PARTICLES = 0x218000,
    WORK_PARTICLE_OBJECTS = 0x228000,
    WORK_SCENE = 0x22FD00
};

s32 ZANMATO_SCENE_START(void)
{
    s32 i;
    P8Task *task;
    u8 *base = g_work_mem;
    EffectTargetTable *targets = &g_targets;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = base + WORK_PPP_PACKETS;
    g_shape_packet_buf = base + WORK_SHAPE_PACKETS;
    g_slice_vertex_buf = base + WORK_SLICE_VERTICES;
    g_slice_tri_buf = base + WORK_SLICE_TRIANGLES;
#ifdef BLADE_MDC
    BLADE_MDC = base + WORK_BLADE_MDC;
#endif
    g_scene = (ZanmatoScene *)(base + WORK_SCENE);

    for (i = targets->count - 1; i >= 0; i--) {
        targets->ids[i + 1] = targets->ids[i];
    }
    targets->count++;

    {
        P8PppMgr *mgr = &g_particle_mgr;
        mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
        particle_mgr_init(mgr, g_particle_prop_ops, base, WORK_HEAP_SIZE);
    }
    zanmato_init_state();
    particle_obj_pool_init(base + WORK_PARTICLE_OBJECTS, 100);
    zanmato_camera_init();
    effect_script_start(&g_scene_event_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);

    task = effect_task_alloc(zanmato_script_task);
    task->group = 1;
    effect_task_enqueue(task);

    animated_particle_pool_init(base + WORK_ANIMATED_PARTICLES, 512);

    task = effect_task_alloc(zanmato_particle_task);
    task->group = 2;
    effect_task_enqueue(task);

    return 0;
}
