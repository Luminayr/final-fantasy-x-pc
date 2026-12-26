/* 09474, Yojimbo is summoned: the sparks of the staff, the aura at the feet of Yuna, the grid that
 * warps the whole picture. */
#include "ffx/oef2.h"
#include "p8_particle_setup.h"
#include "animated_particle_slot.h"
#include "ffx/op_timed.h"

#include "p8_math.h"
#include "vector_ops.h"
#include "ovl_resident.h"
#include "yojimbo_scene.h"
extern int g_warp_grid_hook_id;
struct Oef2Hdr;
extern struct Oef2Hdr g_effect_oef2_data;

extern void warp_grid_draw(float, int);
extern void yojimbo_summon_get_staff_tip_pos(void *);

void yojimbo_summon_staff_sparks_cb(P8PObj *pobj) {
    AnimatedParticleSlot *spark;
    ShapeAnimation *shape;
    float vz;

    if (pobj->frame > 120) {
        pobj->on_tick = 0;
        return;
    }
    yojimbo_summon_get_staff_tip_pos(pobj->trans.f);
    spark = animated_particle_pool_alloc();
    if (spark == 0) {
        return;
    }
    shape = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_DATA, YOJIMBO_SPRITE_SPARK);
    shape_player_init(&spark->animation, shape);
    copy_vec(spark->pos, pobj->trans.f);
    spark->velocity[0] = op_random(0.03f);
    spark->velocity[1] = op_random(0.04f) + 0.1f;
    vz = op_random(0.03f);
    spark->velocity[2] = vz;
    spark->angle = 0.0f;
    spark->acceleration[0] = spark->velocity[0] * -0.01f;
    spark->acceleration[1] = 0.003f;
    spark->acceleration[2] = vz * -0.01f;
    spark->accelerationScale = 1.0f;
    spark->baseScale = 0.1f;
    spark->life = 24;
    spark->colorDuration = 0;
    spark->endColor.rgba[0] = 96;
    spark->endColor.rgba[1] = 96;
    spark->endColor.rgba[3] = 80;
}

void yojimbo_summon_staff_snap_pos_cb(P8PObj *pobj) {
    yojimbo_summon_get_staff_tip_pos(pobj->trans.f);
    pobj->on_tick = 0;
}

void yojimbo_summon_staff_aura_start(void) {
    YojimboWork *s = g_scene;
    P8PObj *obj;

    obj = &s->particles[4];
    particle_mgr_start(&g_particle_mgr, obj, YOJIMBO_PARTICLE_AURA, 0.012f, 0, 0, 0);
    copy_vec(obj->trans.f, s->origin.f);
    obj->rot.f[1] = s->yaw;
    obj->trans.f[1] -= 0.7f;

    obj = &s->particles[3];
    particle_mgr_start(&g_particle_mgr, obj, YOJIMBO_PARTICLE_STAFF_GLOW, 0.045f, 58, 0, 0);
    obj->on_tick = yojimbo_summon_staff_sparks_cb;
    obj->rot.f[1] = s->yaw;

    obj = &s->particles[2];
    particle_mgr_start(&g_particle_mgr, obj, YOJIMBO_PARTICLE_STAFF_GATHER, 0.045f, 58, 0, 0);
    obj->on_tick = yojimbo_summon_staff_snap_pos_cb;
    obj->rot.f[1] = s->yaw;
}

void yojimbo_summon_warp_grid_cb(void *arg0, void *arg1) {
    YojimboWork *s = g_scene;
    float phase = 0.0f;
    int intensity = 128;

    if (s->warpFrames > 0) {
        s->warpFrames--;
    }
    switch (s->warpPhase) {
    case 0: {
        int left = s->warpFrames;
        float t = (float)left / 50.0f;
        intensity = fade_level(128, 0, left, 50);
        phase = (1.0f - t) * HALF_PI + t * phase;
        if (left == 0) {
            s->warpFrames = 50;
            s->warpPhase = 1;
        }
        break;
    }
    case 1: {
        int left = s->warpFrames;
        float t = (float)left / 50.0f;
        intensity = fade_level(0, 128, left, 50);
        phase = (1.0f - t) * phase + t * HALF_PI;
        if (left == 0) {
            op_func_after_ot3d_free(g_warp_grid_hook_id);
            g_warp_grid_hook_id = -1;
            s->warpPhase++;
        }
        break;
    }
    }
    warp_grid_draw(phase, intensity);
}
