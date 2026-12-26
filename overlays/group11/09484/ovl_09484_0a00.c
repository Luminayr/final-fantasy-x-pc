/* Effect 09484 (Blizzaga Fury): init of the scene, which sets up all hits of the command at once. The hits come 45
 * frames apart, each at a target picked at random, weighted by the number of hits it takes; each one is a particle
 * with sound that applies the damage after 18 frames. Targets on the ground also get a second particle on the ground,
 * flying ones get a different particle. The screen is dark blue meanwhile. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "p8_particle_setup.h"
#include "p8_hit_effect.h"

#include "vector_ops.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "ice_fury_particles.h"
extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern ScriptSlotCallback g_ground_ice_slot_callbacks[];
extern ScriptSlotCallback g_flying_hit_slot_callbacks[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8MotCmd g_caster_motion_cmds[];
extern P8Targets g_targets;
extern P8Motion g_caster_motion_seq;
extern P8Fade g_screen_fades[];
extern P8PppMgr g_particle_mgr;
extern P8PObj g_hit_particles[];
extern void *g_particle_heap_buf;

extern void blizzaga_fury_main_task(P8Task *);
extern void effect_env_tri_draw_shape1_rot094(struct ScriptWork *, int);
extern void effect_env_tri_draw_shape8_rot0(struct ScriptWork *, int);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_ENV_TRIANGLE_PACKETS = 0x120000,
    WORK_SOUNDS = 0x200000
};

int blizzaga_fury_scene_init(void)
{
    float pos[4];
    signed char ids[16];
    u8 *p = g_work_mem;
    P8PppMgr *mgr;
    P8PObj *ctx;
    P8Fade *fade;
    int delay;
    int i;

    g_particle_heap_buf = p;
    g_ppp_packet_buf = p + WORK_PPP_PACKETS;
    g_env_tri_packet_buf = p + WORK_ENV_TRIANGLE_PACKETS;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
    effect_targets_pick_weighted_hits(ids);
    ctx = g_hit_particles;
    effect_target_get_yaw(-1);

    g_ground_ice_slot_callbacks[30] = effect_env_tri_draw_shape1_rot094;
    g_flying_hit_slot_callbacks[30] = effect_env_tri_draw_shape8_rot0;

    delay = 0;
    for (i = 0; i < g_targets.total; i++, delay += 45) {
        int id = ids[i];
        float ang = op_random(3.1415927410125732f);
        float scale = op_random_p(0.2f) + 1.0f;

        effect_target_get_pos(id, pos, 5);
        if (effect_target_is_flying(id) == 0) {
            P8HitSound *hit;

            particle_mgr_start(mgr, ctx, ICE_FURY_PARTICLE_HIT, scale * 0.4f, delay, 18, particle_apply_damage);
            copy_vec(ctx->trans.f, pos);
            ctx->rot.v.y = ang;
            ctx->param.chr = effect_target_get_chr_id(id);
            hit = (P8HitSound *)(p + WORK_SOUNDS) + i;
            effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
            ctx->attachment = &hit->sound;

            ctx++;
            particle_mgr_start(mgr, ctx, ICE_FURY_PARTICLE_GROUND_ICE, scale * 0.3f, delay + 20, 0, 0);
            copy_vec(ctx->trans.f, pos);
            ctx->trans.f[1] = effect_target_get_ground_y(id) - 0.5f;
            ctx->rot.v.y = ang;
            ctx->slotCallbacks = g_ground_ice_slot_callbacks;
            ctx++;
        } else {
            P8HitSound *hit;

            particle_mgr_start(mgr, ctx, ICE_FURY_PARTICLE_HIT_FLYING, scale * 0.3f, delay, 18, particle_apply_damage);
            copy_vec(ctx->trans.f, pos);
            ctx->rot.v.y = ang;
            ctx->param.chr = effect_target_get_chr_id(id);
            hit = (P8HitSound *)(p + WORK_SOUNDS) + i;
            effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
            ctx->attachment = &hit->sound;
            ctx->slotCallbacks = g_flying_hit_slot_callbacks;
            ctx++;
        }
    }

    g_caster_motion_cmds[0].arg = delay - 45;
    effect_motion_seq_init(-1, &g_caster_motion_seq, (delay - 45 > 0) ? &g_caster_motion_cmds[0] : &g_caster_motion_cmds[1]);

    g_env_tri_rot_y = 0.0f;
    fade = g_screen_fades;
    effect_screen_fade_gray_start(fade, 1.0f, 0.33f, 8, 0);
    fade->end[2] = 0.45f;
    fade++;
    effect_screen_fade_gray_start(fade, 0.33f, 1.0f, 16, delay + 40);
    fade->start[2] = 0.45f;

    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(blizzaga_fury_main_task));
    return 0;
}
