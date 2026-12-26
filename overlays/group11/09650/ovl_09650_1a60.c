/* Effect 09650 (Diamond Dust): starts the scene of the short version; 09209 is the full one. It starts two effect
 * scripts, one for the action, one for camera and sound, and one task runs both every frame. The targets are tinted
 * blue and stand still at once. After 70 frames a spark appears at a bone of the caster, then the ice shatters, one
 * shard for each triangle of its model (room for 100), with a flash and blur, and all targets take damage 12 frames
 * later. */
#include "p8_particle_setup.h"
#include "effect_script.h"
#include "common.h"
#include "ffx/types.h"
#include "scene.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern EffectScriptWord g_camera_script_code[];
extern P8PppMgr g_particle_mgr;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern EffectScript g_camera_script;
extern u8 *g_shiva_mdc;
extern u8 *g_shape_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;

extern void diamond_dust_short_init_state(void);
extern void diamond_dust_camera_init(void);
extern void diamond_dust_script_task(P8Task *);
extern void diamond_dust_particle_task(P8Task *);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x1C0000,
    WORK_SHIVA_MDC = 0x1E0000,
    WORK_ANIMATED_PARTICLES = 0x220000,
    WORK_SCENE = 0x230000
};

s32 diamond_dust_short_scene_start(void) {
    u8 *work_buf = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8Task *task;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = work_buf + WORK_PPP_PACKETS;
    g_shape_packet_buf = work_buf + WORK_SHAPE_PACKETS;
    g_shiva_mdc = work_buf + WORK_SHIVA_MDC;
    g_scene_work = (DiamondDustWork *)(work_buf + WORK_SCENE);
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, work_buf, WORK_HEAP_SIZE);
    diamond_dust_short_init_state();
    diamond_dust_camera_init();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_script_start(&g_camera_script, g_camera_script_code);
    effect_set_map_color_mod(1);
    task = effect_task_alloc(diamond_dust_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    animated_particle_pool_init(work_buf + WORK_ANIMATED_PARTICLES, 0x200);
    task = effect_task_alloc(diamond_dust_particle_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
