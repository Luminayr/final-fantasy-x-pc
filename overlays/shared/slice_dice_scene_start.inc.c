/* Start of the scene of Slice & Dice and its two tasks (09435, 09492 under water). The includer has the type
 * TargetScene (its motion.h or scene.h) and defines SLICE_DICE_SCENE, the pointer to the scene,
 * SLICE_DICE_MOTION_SEQ, the motions of the caster, and SLICE_DICE_INIT_STATE, the function that fills the scene. */
#include "p8_particle_setup.h"
#include "effect_script.h"
#include "p8_api.h"

extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern ShapeDrawWork g_shape_draw_work;
extern int g_effect_id;
extern int g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern void *g_shape_packet_buf;
extern u8 g_work_mem[];

extern void MsEffectTerminate(int);
extern void SLICE_DICE_INIT_STATE(void);
extern void slice_dice_restore_target_weights(void);
extern int animated_particle_pool_get_active_count(void);

void slice_dice_script_task(P8Task *);
void slice_dice_particle_task(P8Task *);

int slice_dice_scene_start(void)
{
    u8 *base = g_work_mem;
    P8PppMgr *particles = &g_particle_mgr;
    P8Task *t;

    g_ppp_packet_buf = base + 0x40000;
    g_particle_heap_buf = 0;
    g_shape_packet_buf = base + 0x140000;
    SLICE_DICE_SCENE = (TargetScene *)(base + 0x190000);
    particles->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(particles, g_particle_prop_ops, base, 0x40000);
    SLICE_DICE_INIT_STATE();
    effect_script_start(&g_scene_script, g_scene_script_code);
    effect_set_map_color_mod(1);
    t = effect_task_alloc(slice_dice_script_task);
    t->group = 1;
    effect_task_enqueue(t);
    animated_particle_pool_init(base + 0x180000, 0x200);
    t = effect_task_alloc(slice_dice_particle_task);
    t->group = 2;
    effect_task_enqueue(t);
    return 0;
}

void slice_dice_script_task(P8Task *task)
{
    TargetScene *scene = SLICE_DICE_SCENE;
    int scriptDone;
    int motionDone;

    shape_draw_work_reset();
    g_shape_draw_work.draw.packet = g_shape_packet_buf;
    scriptDone = effect_script_run(&g_scene_script);
    motionDone = effect_motion_seq_update(&SLICE_DICE_MOTION_SEQ);
    if (scriptDone != 0 && motionDone != 0) {
        scene->done = 1;
        slice_dice_restore_target_weights();
        effect_task_free(task);
    }
}

void slice_dice_particle_task(P8Task *task)
{
    TargetScene *scene = SLICE_DICE_SCENE;
    int idle = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);

    if (idle == 1 && animated_particle_pool_get_active_count() == 0 && scene->done == 1) {
        MsEffectTerminate(g_effect_id);
    }
}
