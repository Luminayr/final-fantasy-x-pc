/* 09549: start of a blitzball match. One bubble, and the two particles at the ball, "spnball" and "ballup" in the log
 * texts, both at a fixed place above the origin. */
#include "looping_particle.h"
#include "random_unit.h"
#include "animated_particle.h"
#include "p8_api.h"

extern Slot80 g_spinball_part;
extern int g_effect_frame;
extern float g_spinball_pos[4];
extern char g_msg_scene_spnball_init[];

int effect_unused_stub_return_1(void)
{
    return 1;
}

void blitzoff_spawn_bubble(AnimatedParticlePool *pool, ShapeAnimation *shape_anim, struct Vec4 *center)
{
    AnimatedParticle *particle;

    particle = anim_particle_pool_alloc(pool, shape_anim);
    if (particle == 0) {
        return;
    }
    particle->remaining = 20;
    particle->life = 20;
    particle->flags = ANIM_PARTICLE_FADE;
    particle->pos[0] = center->x + RANDOM_SIGNED() * 1.7f;
    particle->pos[1] = center->y + RANDOM_SIGNED() * 1.7f;
    particle->pos[2] = center->z + RANDOM_SIGNED() * 1.7f;
    particle->anim.rotation = TkDegtoRad(RANDOM_UNIT() * 360.0f);
    particle->anim.scale = RANDOM_UNIT() * 0.0625f * 0.1f;
}

void blitzoff_spinball_init(void)
{
    effect_debug_log(g_msg_scene_spnball_init, g_effect_frame);
    g_PppCurrentHeapMgr = &g_particle_heap_mgr;
    _pppStartPart(&g_spinball_part, 0x1000, PARTICLE_PART(g_particle_cfg->parts, 0), 1);
    g_spinball_part.pose.position.x = 0.0f;
    g_spinball_part.pose.position.y = 0.0f;
    g_spinball_part.pose.position.z = 0.0f;
    g_spinball_part.pose.position.w = 1.0f;
    SetPartAngles(&g_spinball_part, 0, 0, 0);
    SetPartScale(&g_spinball_part, 0.01875f);
    g_spinball_pos[0] = 0.0f;
    g_spinball_pos[1] = -503.5f;
    g_spinball_pos[2] = 0.0f;
    g_spinball_pos[3] = 1.0f;
}

#define SHARED_FN blitzoff_spinball_update
#define BALL_PART g_spinball_part
#define BALL_POSITION g_spinball_pos
#include "shared/func_01B05660_09549.inc.c"
#undef SHARED_FN
#undef BALL_PART
#undef BALL_POSITION
