/* Effect 09461 (Stone Breath): sets up the scene. The caster breathes for 89 frames: ovl_09461_0e18.c emits clouds at
 * bone 11 in a fan that gets wider, and they fly as far as the most distant target. Then every target gets a particle
 * that applies its damage, at slightly different times. The map is darkened meanwhile; ovl_09461_0d78.c ends the
 * effect when motion and particles are done. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "p8_hit_effect.h"
#include "impact_particle.h"
#include "p8_particle_setup.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern u8 g_caster_sound_cmds[];
extern u8 g_target_sound_cmds[];
extern const P8MotCmd g_caster_motion_cmds[];
extern P8Targets g_targets;
extern void stone_breath_vibrate_cb(P8PObj *);
extern P8Motion g_caster_motion_seq;
extern P8PObj g_target_hit_particles[];
extern P8Fade g_screen_fades[];
extern void *g_shape_packet_buf;
extern int g_breath_travel_frames;
extern int g_breath_start_delay;
extern int g_breath_emit_frames;
extern int g_breath_widen_frames;
extern float g_max_target_distance;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_mouth_particle;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;

extern P8Task *scaled_breath_particle_pool_init(ScaledBreathParticle *, int);
extern void stone_breath_attach_bone11_cb(P8PObj *);
extern void stone_breath_main_task(P8Task *);

int stone_breath_scene_init(void)
{
    float casterPos[4];
    float targetPos[4];
    float angles[4];
    u8 *heap = g_work_mem;
    P8PppMgr *mgr;
    P8PObj *ctx;
    float maxDist;
    int i;
    int n;
    int t;
    P8Task *task;

    g_ppp_packet_buf = heap + 0x80000;
    g_shape_packet_buf = heap + 0x1A0000;
    g_particle_heap_buf = g_work_mem;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x80000);

    ctx = &g_mouth_particle;
    particle_mgr_start(mgr, ctx, 0, 0.03f, 0x1D, 0, stone_breath_vibrate_cb);
    effect_target_get_pos(-1, ctx->trans.f, 1);
    ctx->rot.v.y = effect_target_get_yaw(-1);
    ctx->offset.v.z = -0.5f;
    ctx->on_tick = stone_breath_attach_bone11_cb;
    effect_sound_seq_init(&((P8HitSound *)(heap + 0x1F0000))[0].sound, &g_effect_oef2_data, g_caster_sound_cmds);
    ctx->attachment = &((P8HitSound *)(heap + 0x1F0000))[0].sound;

    effect_target_get_pos(-1, casterPos, 0);
    maxDist = 0.0f;
    n = g_targets.count;
    for (i = 0; i < n; i++) {
        float d;
        effect_target_get_pos(i, targetPos, 0);
        d = vec3_distance(casterPos, targetPos);
        if (maxDist < d) {
            maxDist = d;
        }
    }

    g_breath_widen_frames = 0x3C;
    g_max_target_distance = maxDist;
    /* the clouds fly 4.5 to 7.5 units a frame; the time is that of the middle, 6 */
    t = (int)(maxDist / 6.0f);
    g_breath_travel_frames = t;

    ctx = g_target_hit_particles;
    {
        /* 44 to 53 frames after the first cloud has reached the most distant target */
        int baseDelay = t + 0x49;
        for (i = 0; i < n; i++, ctx++) {
            int r = rand() % 10;
            particle_mgr_start(mgr, ctx, 1, 0.2f, baseDelay + r, 0, particle_apply_damage);
            effect_target_get_pos(i, ctx->trans.f, 1);
            ctx->param.chr = effect_target_get_chr_id(i);
            vec3_dir_to_pitch_yaw(angles, ctx->trans.f, casterPos);
            ctx->rot.v.y = angles[1];
            effect_sound_seq_init(&((P8HitSound *)(heap + 0x1F0040))[i].sound, &g_effect_oef2_data, g_target_sound_cmds);
            ctx->attachment = &((P8HitSound *)(heap + 0x1F0040))[i].sound;
        }
    }

    effect_screen_fade_gray_start(&g_screen_fades[0], 1.0f, 0.5f, 0x20, 0);
    /* the light comes back when the last cloud has reached it */
    effect_screen_fade_gray_start(&g_screen_fades[1], 0.5f, 1.0f, 0x20, t + 0x75);
    effect_set_map_color_mod(1);
    g_breath_start_delay = 0x1D;
    g_breath_emit_frames = 0x59;
    effect_motion_seq_init(-1, &g_caster_motion_seq, g_caster_motion_cmds);

    task = effect_task_alloc(shape_draw_work_reset_packet);
    task->group = 1;
    effect_task_enqueue(task);

    scaled_breath_particle_pool_init((ScaledBreathParticle *)(heap + 0x1E0000), 0x200);

    task = effect_task_alloc(stone_breath_main_task);
    task->group = 2;
    effect_task_enqueue(task);

    return 0;
}
