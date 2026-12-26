/* Effect 09612 (Summon): init of the scene in which the caster of a Summon command appears. It loads three particle
 * sets and starts two effect scripts, one for the scene and one for the camera. The script lifts the caster from
 * below the ground on two particle objects, breaks these into pieces, lets the caster go up and then drop to the
 * ground with a shake and blur. Part of its data is the same as in Hellfire (09607, 09351). */
#include "ffx/types.h"
#include "effect_script.h"
#include "particle_part_scene.h"
#include "p8_particle_setup.h"
#include "externs.h"
#include "p8_api.h"

extern PppPropOps g_particle_prop_ops_cfg0[];
extern PppPropOps g_particle_prop_ops_cfg1[];
extern PppPropOps g_particle_prop_ops_cfg2[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScriptWord g_camera_script_code[];
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern struct P8PppMgr g_particle_mgr_cfg1;
extern struct P8PppMgr g_particle_mgr_cfg2;
extern EffectScript g_scene_script;
extern EffectScript g_camera_script;
extern PartScene9612 *g_scene_work;
extern u8 g_work_mem[];

extern void dark_ifrit_summon_work_init(void);
extern void ifrit_summon_camera_init(void);
extern void dark_ifrit_summon_script_task(P8Task *);
extern void ifrit_summon_particles_task(P8Task *);

/* Places in the work memory; the particles of the first set are at its start. */
enum {
    WORK_HEAP_SIZE_0 = 0x50000,
    WORK_HEAP_SIZE_1 = 0x10000,
    WORK_HEAP_SIZE_2 = 0x20000,
    WORK_PARTICLES_1 = WORK_HEAP_SIZE_0,
    WORK_PARTICLES_2 = WORK_PARTICLES_1 + WORK_HEAP_SIZE_1,
    WORK_PPP_PACKETS = WORK_PARTICLES_2 + WORK_HEAP_SIZE_2,
    WORK_SHAPE_PACKETS = 0x160000,
    WORK_ANIMATED_PARTICLES = 0x1A0000,
    WORK_SCENE = 0x1C0000
};

s32 dark_ifrit_summon_scene_init(void) {
    u8 *base = g_work_mem;
    P8Task *task;
    P8PppMgr *mgr;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = base + WORK_PPP_PACKETS;
    g_shape_packet_buf = base + WORK_SHAPE_PACKETS;
    g_scene_work = (PartScene9612 *)(base + WORK_SCENE);

    mgr = &g_particle_mgr_cfg0;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops_cfg0, base, WORK_HEAP_SIZE_0);

    mgr = &g_particle_mgr_cfg1;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 1);
    particle_mgr_init(mgr, g_particle_prop_ops_cfg1, base + WORK_PARTICLES_1, WORK_HEAP_SIZE_1);

    mgr = &g_particle_mgr_cfg2;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 2);
    particle_mgr_init(mgr, g_particle_prop_ops_cfg2, base + WORK_PARTICLES_2, WORK_HEAP_SIZE_2);

    dark_ifrit_summon_work_init();
    ifrit_summon_camera_init();

    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);

    effect_set_map_color_mod(1);

    task = effect_task_alloc(dark_ifrit_summon_script_task);
    task->group = 1;
    effect_task_enqueue(task);

    animated_particle_pool_init(base + WORK_ANIMATED_PARTICLES, 0x400);

    task = effect_task_alloc(ifrit_summon_particles_task);
    task->group = 2;
    effect_task_enqueue(task);

    return 0;
}
