/* Start of the scene of Blitz Ace (09437, 09494 under water). The includer has the type BlitzAceWork (its scene.h)
 * and defines BLITZ_ACE_INIT_STATE, the function that fills the scene, and BLITZ_ACE_PARTICLE_TASK. */
#include "effect_script.h"
#include "p8_particle_setup.h"

extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern int g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern u8 *g_framebuffer_save_buf;
extern u8 *g_shape_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

extern void blitz_ace_script_task(P8Task *);
extern void BLITZ_ACE_PARTICLE_TASK(P8Task *);
extern void BLITZ_ACE_INIT_STATE(void);
extern void effect_set_map_color_mod(int);
extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);
extern void particle_mgr_init(void *, void *, void *, int);
extern void effect_script_start(void *, const void *);
extern void *animated_particle_pool_init(void *, int);
extern void particle_obj_pool_init(void *, int);

int blitz_ace_scene_start(void)
{
    u8 *heap = g_work_mem;
    P8PppMgr *mgr;
    P8Task *task;

    g_particle_heap_buf = 0;
    g_ppp_packet_buf = heap + 0x40000;
    g_shape_packet_buf = heap + 0x140000;
    g_framebuffer_save_buf = heap + 0x180000;
    g_scene_work = (BlitzAceWork *)(heap + 0x1F5000);
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, heap, 0x40000);
    BLITZ_ACE_INIT_STATE();
    particle_obj_pool_init(heap + 0x1F0000, 0x40);
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_set_map_color_mod(1);
    task = effect_task_alloc(blitz_ace_script_task);
    task->group = 1;
    effect_task_enqueue(task);
    animated_particle_pool_init(heap + 0x1E8000, 0x100);
    task = effect_task_alloc(BLITZ_ACE_PARTICLE_TASK);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
