/* Effect 09519 (Gravija): init of the scene, for two enemy commands of this name; 09513 and 09595 are other effects
 * with the same name. The map gets darker, and after 60 frames one particle starts 70 units from the origin of the
 * scene, in the direction in which the caster faces. The damage of all targets is applied 130 frames later. The
 * caster plays three motions and a sound follows it. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "p8_effects.h"
#include "p8_particle_setup.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern u8 g_caster_sound_cmds[];
extern const P8MotCmd g_caster_motion_cmds[];
extern P8Motion g_motion_seq;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_gravija_particle[];
extern P8SoundFollower g_caster_sound_follower;
extern P8Fade g_screen_fades[];

int sin_gravija_scene_init(void)
{
    u8 *memory = g_work_mem;
    P8PppMgr *mgr;
    P8PObj *ctx;
    P8SoundFollower *follower;
    P8Fade *fade;

    g_particle_heap_buf = memory;
    g_ppp_packet_buf = memory + 0x40000;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    ctx = g_gravija_particle;
    particle_mgr_start(mgr, ctx, 0, 0.35f, 60, 130, effect_apply_damage_all);
    ctx->offset.v.z = -70.0f;
    ctx->rot.v.y = effect_target_get_yaw(-1);
    follower = &g_caster_sound_follower;
    effect_sound_follower_start(follower, &g_effect_oef2_data, g_caster_sound_cmds, 1);
    follower->target = -1;
    fade = g_screen_fades;
    effect_screen_fade_gray_start(&fade[0], 1.0f, 0.5f, 30, 0);
    effect_screen_fade_gray_start(&fade[1], 0.5f, 1.0f, 30, 220);
    effect_set_map_color_mod(1);
    effect_motion_seq_init(-1, &g_motion_seq, g_caster_motion_cmds);
    effect_task_enqueue(effect_task_alloc(effect_motion_particles_wait_done_task));
    return 0;
}
