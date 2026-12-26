/* Effect 09518 (Gaze): init of the scene. The map gets darker and one particle starts 150 units in front of the
 * caster. After 60 frames a second one starts at the first target, and the damage of all targets is applied in the
 * same moment. If the first target is an aeon, that particle is larger and the screen flashes white. The caster has a
 * motion of its own for each of its four motion levels. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "color_flash.h"
#include "p8_hit_effect.h"
#include "p8_particle_setup.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern u8 g_target_sound_cmds[];
extern P8SeqCmd g_caster_sound_cmds[];
extern const P8MotCmd *g_caster_motion_cmds_by_level[];
extern P8Motion g_motion_seq;
extern ColorTrack g_hit_flash;
extern P8Fade g_screen_fades[];
extern P8PppMgr g_particle_mgr;
extern P8PObj g_gaze_particles[];
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;

extern int effect_target_get_motion_level(int);
extern void effect_motion_particles_wait_done_task(P8Task *);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SOUNDS = 0x140000
};

int boss_gaze_scene_init(void)
{
    u8 *p = g_work_mem;
    P8PppMgr *mgr;
    P8PObj *ctx;
    P8Fade *fade;
    float scale;
    int chr;

    g_particle_heap_buf = p;
    g_ppp_packet_buf = p + WORK_PPP_PACKETS;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
    ctx = &g_gaze_particles[0];
    particle_mgr_start(mgr, ctx, 0, 0.8f, 0, 0, 0);
    effect_target_get_pos(-1, &ctx->trans.v.x, 0);
    ctx->rot.v.y = effect_target_get_yaw(-1);
    ctx->trans.v.y -= 20.0f;
    ctx->offset.v.z = -150.0f;
    {
        u8 *caster_seq = p + WORK_SOUNDS + sizeof(P8HitSound);
        effect_sound_seq_init(caster_seq, &g_effect_oef2_data, g_caster_sound_cmds);
        ctx->attachment = caster_seq;
    }
    chr = effect_target_get_chr_id(0);
    if (chr >= 8 && chr < 18) {
        scale = 0.17999999f;
        set_flash(&g_hit_flash, 255, 128, 0, 60);
        effect_color_flash_start(&g_hit_flash, 40);
    } else {
        scale = 0.12f;
    }
    ctx = &g_gaze_particles[1];
    particle_mgr_start(mgr, ctx, 1, scale, 60, 0, effect_apply_damage_all);
    effect_target_get_pos(0, &ctx->trans.v.x, 1);
    ctx->rot.v.y = effect_target_get_yaw(0);
    {
        u8 *target_seq = p + WORK_SOUNDS;
        effect_sound_seq_init(target_seq, &g_effect_oef2_data, g_target_sound_cmds);
        ctx->attachment = target_seq;
    }
    fade = g_screen_fades;
    effect_screen_fade_gray_start(&fade[0], 1.0f, 0.5f, 30, 0);
    effect_screen_fade_gray_start(&fade[1], 0.5f, 1.0f, 30, 80);
    effect_set_map_color_mod(1);
    {
        int idx = effect_target_get_motion_level(-1);
        effect_motion_seq_init(-1, &g_motion_seq, g_caster_motion_cmds_by_level[idx]);
    }
    effect_task_enqueue(effect_task_alloc(effect_motion_particles_wait_done_task));
    return 0;
}
