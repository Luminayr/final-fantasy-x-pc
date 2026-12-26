/* Overlay 09650: Diamond Dust (short), small effects that the script calls: gray fades of the picture, color and
 * standstill of the targets in the ice, and the spark at the hand that snaps its fingers. */
#include "common.h"
#include "ovl_resident.h"
#include "scene.h"
#include "effect_target_table.h"
#include "p8_api.h"
#include "p8_math.h"

extern EffectTargetTable g_targets;
extern struct P8PppMgr g_particle_mgr;

void diamond_dust_short_gray_fade_in(void)
{
    DiamondDustWork *work = g_scene_work;

    Sg_SetFocus(0, 0x10000);
    Sg_SetFocus(1, 0x20000);
    effect_screen_fade_gray_start(&work->fades[0], 1.0f, 0.5f, 0x14, 0);
}

void diamond_dust_get_hand_pos(float *out_pos)
{
    effect_target_get_bone_pos(-1, 0x8A, 0, out_pos);
}

void diamond_dust_targets_tint_ice_fast(void)
{
    int i;

    for (i = 0; i < g_targets.count; i++) {
        effect_target_set_shade_color(i, 0.7f, 0.7f, 1.4f, 1);
    }
}

void diamond_dust_targets_thaw_fade_out(void)
{
    DiamondDustWork *work = g_scene_work;
    int i;

    for (i = 0; i < g_targets.count; i++) {
        effect_target_set_shade_color(i, 1.0f, 1.0f, 1.0f, 0x3C);
    }
    effect_screen_fade_gray_start(&work->fades[1], 0.5f, 1.0f, 0x1E, 0x32);
}

void diamond_dust_targets_freeze_stop(void)
{
    int i;

    for (i = 0; i < g_targets.count; i++) {
        effect_target_set_motion_speed(i, 0);
    }
}

void diamond_dust_targets_resume_motion(void)
{
    int i;

    for (i = 0; i < g_targets.count; i++) {
        effect_target_set_motion_speed(i, -1);
    }
}

void diamond_dust_snap_spark_start(void)
{
    DiamondDustWork *work = g_scene_work;
    P8PObj *spark = &work->particles[6];
    float yaw;

    particle_mgr_start(&g_particle_mgr, spark, 6, 0.015f, 0, 0, 0);
    diamond_dust_get_hand_pos(spark->trans.f);
    spark->rot.v.x = 0.7853982f;
    yaw = wrapped_angle(work->yaw + 0.7853982f);
    spark->rot.v.y = yaw;
    spark->trans.v.y -= 0.5f;
}
