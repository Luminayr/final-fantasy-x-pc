/* Overlay 09420: Geosgano, smoke at Tidus (scene 3) and at the monster (scene 0), and the start of the splash (scene 2). */
#include "timed_effect.h"
#include "looping_particle.h"
#include "animated_particle.h"

#include "externs.h"
#include "random_unit.h"
#include "ffx/oef2.h"
#include "p8_api.h"

#define SMOKE_LIFE 32

extern float g_smoke_alpha_curve[];
extern ShapeDrawWork g_smoke_draw_work;
extern ShapeAnimation *g_smoke_shape_anim;
extern void *g_smoke_particle_bufs[2];
extern AnimatedParticlePool g_s0_smoke_pool;
extern AnimatedParticlePool g_s3_smoke_pool;
extern struct Chr *g_tidus_chr;
extern TtRing g_s0_tt_scene;
extern TtRing g_s3_tt_scene;

extern char g_msg_per_overflow[];
extern char g_msg_s3_smoke_init[];
extern char g_msg_smoke_spawn[];
extern char g_msg_s0_smoke_init[];
extern char g_msg_empty[];
extern char g_msg_s2_splash_init[];

struct Chr;

AnimatedParticle *geosgano_spawn_smoke_particle(AnimatedParticlePool *pool, ShapeAnimation *shape_anim, struct Vec4 *center)
{
    AnimatedParticle *smoke = anim_particle_pool_alloc(pool, shape_anim);

    if (smoke == 0) {
        effect_debug_log(g_msg_per_overflow);
        return 0;
    }
    smoke->remaining = SMOKE_LIFE;
    smoke->pos[0] = center->x + RANDOM_SIGNED() * 5.0f;
    smoke->pos[1] = center->y + RANDOM_SIGNED() * 5.0f;
    smoke->pos[2] = center->z + RANDOM_SIGNED() * 5.0f;
    smoke->velocity[0] = RANDOM_SIGNED() * 0.3f;
    smoke->velocity[1] = RANDOM_SIGNED() * 0.3f;
    smoke->velocity[2] = RANDOM_SIGNED() * 0.3f;
    smoke->anim.scale = RANDOM_UNIT() * 0.5f + 1.0f;
    smoke->anim.r = 0x12;
    smoke->anim.g = 0x13;
    smoke->anim.b = 0x10;
    return smoke;
}

int geosgano_s3_smoke_init(void)
{
    effect_debug_log(g_msg_s3_smoke_init);
    g_smoke_shape_anim = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, GEOSGANO_SPRITE_SMOKE);
    anim_particle_pool_init(&g_s3_smoke_pool, g_smoke_particle_bufs[1], 100);
    anim_particle_pool_set_forces(&g_s3_smoke_pool, 0.0f, 0.0f, 0);
    return 1;
}

int geosgano_s3_smoke_update(AnimatedParticlePool *pool)
{
    Vec4 pos;
    int i;
    AnimatedParticle *smoke;

    Ch_ElemGetPos(g_tidus_chr, 0x85, 0, &pos);
    if (g_s3_tt_scene.frame < 100) {
        smoke = geosgano_spawn_smoke_particle(pool, g_smoke_shape_anim, &pos);
        if (smoke == 0) {
            effect_debug_error(g_msg_smoke_spawn);
        }
        smoke->anim.scale *= 0.5f;
        smoke->pos[0] = pos.x + RANDOM_SIGNED() * 2.0f;
        smoke->pos[1] = pos.y + RANDOM_SIGNED() * 2.0f;
        smoke->pos[2] = pos.z + RANDOM_SIGNED() * 2.0f;
        smoke->anim.r = 0x46;
        smoke->anim.g = 0x50;
        smoke->anim.b = 0x5A;
    }
    smoke = pool->items;
    for (i = 0; i < pool->count; i++, smoke++) {
        if (smoke->active != 0) {
            smoke->anim.alpha = (float)((double)g_smoke_alpha_curve[SMOKE_LIFE - smoke->remaining] * 0.0390625);
        }
    }
    anim_particle_pool_update(pool);
    {
        void *packet = g_anim_particle_packet_ptr;
        g_anim_particle_packet_ptr = anim_particle_pool_draw(pool, &g_smoke_draw_work, packet, 0.0f);
    }
    return 1;
}

int geosgano_s0_smoke_init(void)
{
    effect_debug_log(g_msg_s0_smoke_init);
    g_smoke_shape_anim = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, GEOSGANO_SPRITE_SMOKE);
    anim_particle_pool_init(&g_s0_smoke_pool, g_smoke_particle_bufs[0], 100);
    anim_particle_pool_set_forces(&g_s0_smoke_pool, 0.0f, 0.0f, 0);
    return 1;
}

int geosgano_s0_smoke_update(AnimatedParticlePool *pool)
{
    Vec4 pos;
    int i;
    AnimatedParticle *smoke;

    Ch_ElemGetPos(g_monster_chr, 0xA, 0, &pos);
    if (g_s0_tt_scene.frame < 0x235 && g_s0_tt_scene.frame % 5 == 0) {
        geosgano_spawn_smoke_particle(pool, g_smoke_shape_anim, &pos);
    }
    smoke = pool->items;
    for (i = 0; i < pool->count; i++, smoke++) {
        if (smoke->active != 0) {
            int age = SMOKE_LIFE - smoke->remaining;
            smoke->anim.alpha = g_smoke_alpha_curve[age];
            if (age >= SMOKE_LIFE) {
                effect_debug_error(g_msg_empty);
            } else if (age < 0) {
                effect_debug_error(g_msg_empty);
            }
        }
    }
    anim_particle_pool_update(pool);
    {
        void *packet = g_anim_particle_packet_ptr;
        g_anim_particle_packet_ptr = anim_particle_pool_draw(pool, &g_smoke_draw_work, packet, 100.0f);
    }
    return 1;
}

void geosgano_splash_init(Slot80 *splash)
{
    effect_debug_log(g_msg_s2_splash_init, g_effect_frame);
    StartParticlePart(splash, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_SPLASH);
    SetPartScale(splash, 0.03114929982f);
    splash->pose.position.x = -29.0f;
    splash->pose.position.y = -121.0f;
    splash->pose.position.z = -6.0f;
    splash->pose.position.w = 0.0f;
    SetPartAngles(splash, 0, 0, 0);
}
