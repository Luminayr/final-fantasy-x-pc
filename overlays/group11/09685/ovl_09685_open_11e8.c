/* Effect 09685: the trail of the ball, two sparks a frame at the place of its actor, and the flags of the nine
 * windows: flags 0 to 8 are read while flag 9 is set, and flag 10 takes them all as cleared. */
#include "particle_runtime.h"
#include "animated_particle.h"

#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"
#include "p8_api.h"
extern u8 *g_anim_particle_packet_buf;
extern u8 *g_anim_particle_packet_ptr;
extern void *g_trail_shape_anim; /* DEBT(TYPE): a ShapeAnimation; with that type the stores change order, 5 instructions off */
extern ShapeDrawWork g_shape_draw_work;
extern AnimatedParticle *g_trail_particles;
extern AnimatedParticlePool g_trail_particle_pool;
extern struct Chr *g_ball_chr;
extern char g_msg_per_overflow[];
extern char g_msg_s2_trail_init[];
extern char g_msg_ball_hd[];
extern char g_msg_packet_oanm_overflow[];
extern char g_msg_s2_trail_close[];

extern void jecht_shot_window_flags_clear(void);
extern void jecht_shot_window_flags_poll(void);
extern void jecht_shot_windows_state_update(int);

struct Chr;
struct Vec4;
extern struct Chr *AtelGetCharHandleFromBindPC2(int);

/* 0 to 1 */
#define RANDOM_01() ((float)(rand() & 0x7FFF) / 32767.0f)

/* A spark near the ball; it grows to four times its size and fades out in 16 frames. */
void jecht_shot_trail_spawn_particle(AnimatedParticlePool *pool, ShapeAnimation *shape_anim, struct Vec4 *pos)
{
    AnimatedParticle *particle;
    float scale;

    particle = anim_particle_pool_alloc(pool, shape_anim);
    if (particle == 0) {
        effect_debug_log(g_msg_per_overflow);
        return;
    }
    particle->remaining = 0x10;
    particle->life = 0x10;
    particle->flags = ANIM_PARTICLE_COLOR | ANIM_PARTICLE_SCALE;
    particle->pos[0] = pos->x + (RANDOM_01() - 0.5f) * 2.0f;
    particle->pos[1] = pos->y + (RANDOM_01() - 0.5f) * 2.0f;
    particle->pos[2] = pos->z + (RANDOM_01() - 0.5f) * 2.0f;
    particle->velocity[0] = (RANDOM_01() - 0.5f) * 2.0f;
    particle->velocity[1] = (RANDOM_01() - 0.5f) * 2.0f;
    particle->velocity[2] = (RANDOM_01() - 0.5f) * 2.0f;
    particle->anim.rotation = TkDegtoRad(RANDOM_01() * 360.0f);
    particle->anim.scale = RANDOM_01() * 0.0625f;
    scale = RANDOM_01() * 0.0625f;
    particle->color0[0] = 0x62;
    particle->color0[1] = 0x74;
    particle->color0[2] = 0xBA;
    particle->color0[3] = 0x10;
    particle->color1[0] = 0x2B;
    particle->color1[1] = 0x2A;
    particle->color1[2] = 0x6B;
    particle->color1[3] = 0;
    particle->scale0 = scale;
    particle->scale1 = scale * 4.0f;
}

int jecht_shot_trail_init(void)
{
    effect_debug_log(g_msg_s2_trail_init);
    g_ball_chr = AtelGetCharHandleFromBindPC2(0x14);
    if (g_ball_chr == 0) {
        effect_debug_error(g_msg_ball_hd);
    }
    g_trail_shape_anim = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, 0);
    memset(&g_shape_draw_work, 0, sizeof(g_shape_draw_work));
    g_shape_draw_work.draw.flags = 0x80;
    g_shape_draw_work.draw.color = 0x80808080;
    anim_particle_pool_init(&g_trail_particle_pool, g_trail_particles, 0x64);
    anim_particle_pool_set_forces(&g_trail_particle_pool, 0.0f, 0.0f, 0);
    return 1;
}

int jecht_shot_trail_update(void)
{
    Vec4 pos;

    Ch_ElemGetPos(g_ball_chr, 0, 0, &pos);
    jecht_shot_trail_spawn_particle(&g_trail_particle_pool, g_trail_shape_anim, &pos);
    jecht_shot_trail_spawn_particle(&g_trail_particle_pool, g_trail_shape_anim, &pos);
    anim_particle_pool_update(&g_trail_particle_pool);
    g_anim_particle_packet_ptr = anim_particle_pool_draw(&g_trail_particle_pool, &g_shape_draw_work, g_anim_particle_packet_ptr,
                                                         0.0f);
    if (g_anim_particle_packet_ptr >= g_anim_particle_packet_buf + 0x80000) {
        effect_debug_error(g_msg_packet_oanm_overflow);
    }
    sceGsSyncPath(0, 0);
    return 1;
}

int jecht_shot_trail_close(void)
{
    effect_debug_log(g_msg_s2_trail_close);
    return 1;
}

void jecht_shot_window_before_wot_cb(void *arg0, void *arg1)
{
    if (AtelGetEffectFlag(9) == 0) {
        return;
    }
    op_zbuf_fill(0);
    if (AtelGetEffectFlag(10) != 0) {
        jecht_shot_window_flags_clear();
        jecht_shot_windows_state_update(0);
    } else {
        jecht_shot_window_flags_poll();
        jecht_shot_windows_state_update(1);
    }
    timed_effect_ring_update(&g_s1_tt_scene);
}

void jecht_shot_window_flags_clear(void)
{
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        g_window_flags_prev[i] = g_window_flags[i];
        g_window_flags[i] = 0;
    }
}

void jecht_shot_window_flags_poll(void)
{
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        g_window_flags_prev[i] = g_window_flags[i];
    }
    for (i = 0; i < WINDOW_COUNT; i++) {
        if (AtelGetEffectFlag(i) != 0) {
            g_window_flags[i] = 1;
        } else {
            g_window_flags[i] = 0;
        }
    }
}
