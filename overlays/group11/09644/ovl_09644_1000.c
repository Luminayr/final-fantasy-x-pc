/* Effect 09644: starts a summoning scene, a short form of 09474. Two effect scripts run every frame, one for the
 * characters and effects, one for camera and sound. With a white flash the caster appears together with a prop model
 * (0x3016), while the opponents are hidden and particles repeat. After 60 frames the caster is moved and plays its
 * next motion under a screen blur; at the end the picture fades to black. The scene deals no damage. */
#include "ffx/types.h"
#include "effect_script.h"
#include "effect_target_table.h"
#include "ffx/oef2.h"
#include "yojimbo_scene.h"
#include "ovl_resident.h"

extern u8 g_work_mem[];
extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScriptWord g_camera_script_code[];
extern EffectTargetTable g_targets;
extern u8 *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern EffectScript g_camera_script;
extern u8 *g_shape_packet_buf;
extern Oef2Hdr g_effect_oef2_data;

extern void yojimbo_summon_short_init_state(void);
extern void yojimbo_summon_camera_init(void);
extern void yojimbo_summon_short_script_task(P8Task *);
extern void yojimbo_summon_particle_task(P8Task *);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_ANIMATED_PARTICLES = 0x1B0000,
    WORK_PARTICLE_OBJECTS = 0x1D0000,
    WORK_SCENE = 0x1D1400
};

int yojimbo_summon_short_scene_start(void)
{
    u8 *base = g_work_mem;
    P8Task *task;
    P8PppMgr *mgr;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = base + WORK_PPP_PACKETS;
    g_shape_packet_buf = base + WORK_SHAPE_PACKETS;
    g_scene = (YojimboWork *)(base + WORK_SCENE);

    g_targets.ids[1] = 0x1E;
    {
        void *chr = MsGetChrHandle(0x1E);
        mgr = &g_particle_mgr;
        g_targets.count = 2;
        g_targets.handles[0x1E] = (sptr)chr;
    }
    mgr->cfg = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_PARTICLES, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, base, WORK_HEAP_SIZE);
    yojimbo_summon_short_init_state();
    yojimbo_summon_camera_init();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);
    particle_obj_pool_init(base + WORK_PARTICLE_OBJECTS, 0x10);

    task = effect_task_alloc(yojimbo_summon_short_script_task);
    task->group = 1;
    effect_task_enqueue(task);

    animated_particle_pool_init(base + WORK_ANIMATED_PARTICLES, 0x400);

    task = effect_task_alloc(yojimbo_summon_particle_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
