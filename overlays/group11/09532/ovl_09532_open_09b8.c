/* Overlay 09532: Event Luca Water Lines, bubbles and wakes at the monsters. */
#include "particle_step.h"
#include "particle_runtime.h"
#include "animated_particle.h"

#include "random_unit.h"
#include "ovl_resident.h"
#include "ovl_globals.h"
#include "externs.h"
#include "ffx/oef2.h"
#include "p8_api.h"
extern float g_bubble_alpha_curve[];
extern struct Chr *g_monster_chrs[];
extern HeapCfg *g_particle_cfg;
extern HeapMgr g_particle_heap_mgr;
extern Slot80 g_wake_parts[];
extern void *g_bubble_shape_anim; /* DEBT(TYPE): a ShapeAnimation; with that type the stores change order, 5 instructions off */
extern ShapeDrawWork g_bubble_draw_work;
extern AnimatedParticlePool g_bubble_pool;
extern char g_msg_per_overflow[];
extern char g_msg_s1_saha_bubble_init[];
extern char g_msg_s1_saha_bubble_close[];
extern char g_msg_s1_saha_close[];

void luca_water_spawn_bubble(AnimatedParticlePool *pool, ShapeAnimation *shape_anim, float *center)
{
    AnimatedParticle *bubble;

    bubble = anim_particle_pool_alloc(pool, shape_anim);
    if (bubble == 0) {
        effect_debug_log(g_msg_per_overflow);
        return;
    }
    bubble->remaining = 0x10;
    bubble->pos[0] = center[0] + RANDOM_SIGNED() * 7.0f;
    bubble->pos[1] = center[1] + RANDOM_SIGNED() * 7.0f;
    bubble->pos[2] = center[2] + RANDOM_SIGNED() * 7.0f;
    bubble->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    bubble->anim.scale = RANDOM_UNIT() * 0.0625f;
}

int luca_water_saha_bubble_init(void)
{
    effect_debug_log(g_msg_s1_saha_bubble_init);
    g_bubble_shape_anim = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, 0);
    memset(&g_bubble_draw_work, 0, 0x30);
    g_bubble_draw_work.draw.color = 0x80808080;
    g_bubble_draw_work.draw.flags = 0x80;
    anim_particle_pool_init(&g_bubble_pool, g_bubble_particles, 1000);
    anim_particle_pool_set_forces(&g_bubble_pool, 0.0f, 0.0f, 0);
    return 1;
}

int luca_water_saha_bubble_update(void)
{
    float root_mtx[4][4];
    int i;
    int j;
    AnimatedParticle *bubble;

    for (i = 0; i < 5; i++) {
        Ch_GetRootGlobalMatrix(g_monster_chrs[i], root_mtx);
        for (j = 0; j < 10; j++) {
            luca_water_spawn_bubble(&g_bubble_pool, g_bubble_shape_anim, root_mtx[3]);
        }
    }
    bubble = g_bubble_pool.items;
    for (i = 0; i < g_bubble_pool.count; i++, bubble++) {
        if (bubble->active != 0) {
            bubble->anim.alpha = g_bubble_alpha_curve[0x10 - bubble->remaining];
        }
    }
    anim_particle_pool_update(&g_bubble_pool);
    g_anim_particle_packet_ptr = anim_particle_pool_draw(&g_bubble_pool, &g_bubble_draw_work, g_anim_particle_packet_ptr, 0.0f);
    return 1;
}

int luca_water_saha_bubble_close(void)
{
    effect_debug_log(g_msg_s1_saha_bubble_close);
    return 1;
}

int luca_water_saha_wake_init(Slot80 *wake)
{
    StartParticlePart(wake, &g_particle_heap_mgr, g_particle_cfg, 1);
    wake->pose.position.x = 0.0f;
    wake->pose.position.y = 0.0f;
    wake->pose.position.z = 0.0f;
    wake->pose.position.w = 1.0f;
    wake->pose.angles[0] = 0;
    wake->pose.angles[1] = 0;
    wake->pose.angles[2] = 0;
    wake->pose.angles[3] = 1;
    wake->pose.scale[2] = wake->pose.scale[1] = wake->pose.scale[0] = 0.0625f;
    wake->pose.scale[3] = 1.0f;
    return 1;
}

int luca_water_saha_wake_draw(Slot80 *wake, float (*parent)[4])
{
    pppSetMatrix(wake);
    sceVu0MulMatrix(&g_pppWorldMatrix, parent, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    return _pppRunPart(wake, PARTICLE_STEP_CALLBACKS) == 0;
}

int luca_water_saha_wake_update(Slot80 *wake)
{
    float root_mtx[4][4];
    float scale_mtx[4][4];

    Ch_GetRootGlobalMatrix(g_monster_chrs[wake - g_wake_parts], root_mtx);
    sceVu0UnitMatrix(scale_mtx);
    scale_mtx[0][0] = scale_mtx[1][1] = scale_mtx[2][2] = 100.0f;
    sceVu0MulMatrix(root_mtx, root_mtx, scale_mtx);
    return luca_water_saha_wake_draw(wake, root_mtx);
}

int luca_water_saha_wake_close(Slot80 *wake)
{
    effect_debug_log(g_msg_s1_saha_close, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppAllFreePObject(wake);
    return 1;
}
