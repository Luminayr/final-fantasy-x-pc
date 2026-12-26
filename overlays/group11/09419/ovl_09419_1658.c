/* Event scene 09419 (Geosgano, the way out): one bubble at Tidus, up to 7.5 units away on each axis. It drifts for 32
 * frames at half a unit per frame, with a random angle and size. The bubbles of the burst start closer and fly apart. */
#include "common.h"

#include "animated_particle.h"
#include "ovl_resident.h"
#include "random_unit.h"
#include "p8_api.h"

extern char g_msg_per_overflow[];

AnimatedParticle *geosgano_escape_spawn_tidus_bubble(AnimatedParticlePool *pool, ShapeAnimation *shape_anim, struct Vec4 *pos)
{
    AnimatedParticle *p = anim_particle_pool_alloc(pool, shape_anim);
    if (p == 0) {
        effect_debug_log(g_msg_per_overflow);
        return 0;
    }
    p->remaining = 32;
    p->pos[0] = pos->x + RANDOM_SIGNED() * 7.5;
    p->pos[1] = pos->y + RANDOM_SIGNED() * 7.5;
    p->pos[2] = pos->z + RANDOM_SIGNED() * 7.5;
    p->velocity[0] = -0.04906800017f;
    p->velocity[1] = 0.0f;
    p->velocity[2] = 0.9987949729f;
    p->velocity[3] = 0.0f;
    sceVu0ScaleVectorXYZ(p->velocity, p->velocity, 0.5f);
    p->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    p->anim.scale = RANDOM_UNIT() * 0.005625 + 0.001;
    p->anim.r = 0x80;
    p->anim.g = 0x80;
    p->anim.b = 0x80;
    return p;
}

AnimatedParticle *geosgano_escape_spawn_tidus_burst_bubble(AnimatedParticlePool *pool, ShapeAnimation *shape_anim, struct Vec4 *pos)
{
    AnimatedParticle *p = anim_particle_pool_alloc(pool, shape_anim);
    if (p == 0) {
        effect_debug_log(g_msg_per_overflow);
        return 0;
    }
    p->remaining = 32;
    p->pos[0] = pos->x + RANDOM_SIGNED() * 4.549999833106995;
    p->pos[1] = pos->y + RANDOM_SIGNED() * 4.549999833106995;
    p->pos[2] = pos->z + RANDOM_SIGNED() * 4.549999833106995;
    p->velocity[0] = -0.04906800017f;
    p->velocity[1] = 0.0f;
    p->velocity[2] = 0.9987949729f;
    p->velocity[3] = 0.0f;
    sceVu0ScaleVectorXYZ(p->velocity, p->velocity, 0.5f);
    p->velocity[0] += RANDOM_SIGNED() * 0.5f;
    p->velocity[1] += RANDOM_SIGNED() * 0.5f;
    p->velocity[2] += RANDOM_SIGNED() * 0.5f;
    p->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    p->anim.scale = RANDOM_UNIT() * 0.005 + 0.001;
    p->anim.r = 0x80;
    p->anim.g = 0x80;
    p->anim.b = 0x80;
    return p;
}
