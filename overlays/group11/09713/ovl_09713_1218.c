#include "animated_particle.h"

#include "ovl_resident.h"
#include "p8_api.h"
#include "externs.h"
extern float g_tail_red_scale;
extern float g_tail_red_life_frames;
extern float g_tail_red_speed;
extern float g_tail_red_spread;
extern char g_msg_per_overflow[];

void yu_yevon_tail_genko_spawn_red(AnimatedParticlePool *pool, ShapeAnimation *animation, float *origin)
{
    AnimatedParticle *particle;

    particle = anim_particle_pool_alloc(pool, animation);
    if (particle == 0) {
        effect_debug_log(g_msg_per_overflow);
        return;
    }
    particle->flags = ANIM_PARTICLE_FADE;
    particle->life = particle->remaining = (int)g_tail_red_life_frames;
    particle->pos[0] = origin[0] + g_tail_red_spread * ((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f);
    particle->pos[1] = origin[1] + g_tail_red_spread * ((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f);
    particle->pos[2] = origin[2] + g_tail_red_spread * ((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f);
    particle->velocity[0] = g_tail_red_speed * ((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f);
    particle->velocity[1] = g_tail_red_speed * ((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f);
    particle->velocity[2] = g_tail_red_speed * ((((float)(rand() & 0x7FFF) / 32767.0f) - 0.5f) * 2.0f);
    particle->anim.rotation = TkDegtoRad(((float)(rand() & 0x7FFF) / 32767.0f) * 360.0f);
    particle->anim.scale = g_tail_red_scale * 0.899999976f + (g_tail_red_scale * 0.100000001f) * ((float)(rand() & 0x7FFF) / 32767.0f);
    particle->anim.r = 0xFF;
    particle->anim.g = 0x20;
    particle->anim.b = 0x20;
}
