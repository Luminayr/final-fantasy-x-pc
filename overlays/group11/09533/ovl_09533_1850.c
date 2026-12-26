/* 09533 (battle on the S.S. Liki): one puff of smoke. It lives for 24 frames, grows to twice its size and fades out. */
#include "common.h"

#include "random_unit.h"
#include "ovl_resident.h"
#include "externs.h"

void ss_liki_spawn_smoke_particle(AnimatedParticlePool *pool, ShapeAnimation *animation, struct Vec4 *pos, float *dir)
{
    float velocity[4];
    float scale;
    AnimatedParticle *smoke = anim_particle_pool_alloc(pool, animation);
    if (smoke == 0) {
        effect_debug_log(g_msg_per_overflow);
        return;
    }
    sceVu0ScaleVectorXYZ(velocity, dir, RANDOM_SIGNED() * 0.1f + 0.1f);
    smoke->remaining = 24;
    smoke->life = 24;
    smoke->flags = ANIM_PARTICLE_COLOR | ANIM_PARTICLE_SCALE;
    smoke->pos[0] = pos->x + RANDOM_SIGNED();
    smoke->pos[1] = pos->y + RANDOM_SIGNED();
    smoke->pos[2] = pos->z + RANDOM_SIGNED();
    smoke->velocity[0] = velocity[0];
    smoke->velocity[1] = velocity[1];
    smoke->velocity[2] = velocity[2];
    smoke->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    smoke->color0[0] = 0x81;
    smoke->color0[1] = 0x86;
    smoke->color0[2] = 0x8D;
    smoke->color0[3] = 0x08;
    smoke->color1[0] = 0x71;
    smoke->color1[1] = 0x84;
    smoke->color1[2] = 0xA7;
    smoke->color1[3] = 0;
    scale = (RANDOM_UNIT() * 0.03125f + 0.0625f) * 1.4f;
    smoke->scale0 = scale;
    smoke->scale1 = scale * 2.0f;
}
