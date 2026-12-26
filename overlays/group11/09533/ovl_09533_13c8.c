/* Effect 09533 (event effect): adds one bubble to the trail behind the moving monster. It lives 16 frames, starts at
 * a random place close to the given one and moves along the given direction with a random speed. */
#include "common.h"

#include "random_unit.h"
#include "ovl_resident.h"
#include "externs.h"

void ss_liki_spawn_bubble_particle(AnimatedParticlePool *pool, ShapeAnimation *animation, struct Vec4 *pos, float *dir)
{
    float velocity[4];
    AnimatedParticle *bubble = anim_particle_pool_alloc(pool, animation);
    if (bubble == 0) {
        effect_debug_log(g_msg_per_overflow);
        return;
    }
    sceVu0ScaleVectorXYZ(velocity, dir, RANDOM_SIGNED() + 1.902639031f);
    bubble->remaining = 16;
    bubble->pos[0] = pos->x + RANDOM_SIGNED() * 1.5;
    bubble->pos[1] = pos->y + RANDOM_SIGNED() * 1.5;
    bubble->pos[2] = pos->z + RANDOM_SIGNED() * 1.5;
    bubble->velocity[0] = velocity[0];
    bubble->velocity[1] = velocity[1];
    bubble->velocity[2] = velocity[2];
    bubble->anim.scale = RANDOM_UNIT() * 0.00625f + 0.001;
    bubble->anim.r = 0x80;
    bubble->anim.g = 0x80;
    bubble->anim.b = 0x80;
    bubble->anim.alpha = 1.0f;
}
