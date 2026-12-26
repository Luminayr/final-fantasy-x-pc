/* Effect 09486 (Demi Fury): init of the scene, which sets up all hits of the command at once, 75 frames apart. Every
 * hit is a pair of particles with sound high above the middle of the targets, or at the first target if its model is
 * in a short list, and applies damage to all targets after 30 frames. From the second hit on the place moves a little
 * at random. The screen is brighter than normal meanwhile. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "p8_effects.h"
#include "p8_particle_setup.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_hit_particles[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern s32 g_optpos17_target_models[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8MotCmd g_caster_motion_cmds[];
extern P8Dmg g_target_damage;
extern P8Motion g_motion_seq;
extern P8Fade g_screen_fades[];

s32 demi_fury_scene_init(void)
{
    P8Vec base_pos;
    P8Vec spawn_pos;
    u8 *buf = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8PObj *particle;
    P8Fade *fade;
    s32 id;
    s32 found;
    s32 *model;
    float yaw;
    s32 i, hits;
    s32 delay;
    s32 end_delay;

    g_ppp_packet_buf = buf + 0x40000;
    g_particle_heap_buf = buf;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);

    effect_targets_get_center_pos(&base_pos);
    id = effect_target_get_model_id(0);
    model = g_optpos17_target_models;
    found = 0;
    for (; *model != -1; model++) {
        if (*model == id) {
            found = 1;
            break;
        }
    }
    if (!found) {
        base_pos.v.y = effect_target_get_ground_y(0) - 40.0f;
    } else {
        effect_target_get_pos(0, &base_pos, 5);
    }

    yaw = effect_target_get_yaw(-1);
    particle = g_hit_particles;
    delay = 0;
    MMI_COPY_VEC_A3(&spawn_pos, &base_pos);
    hits = g_target_damage.amount;
    for (i = 0; i < hits; i++) {
        float scale;
        u8 *sound;
        s32 off;

        scale = (op_random_p(0.2f) + 1.0f) * 0.27f;
        particle_mgr_start(mgr, particle, 0, scale, delay, 30, effect_apply_damage_all);
        MMI_COPY_VEC_A3(&particle->trans, &spawn_pos);
        particle->rot.v.y = yaw;
        off = (i << 6) + 0x140000;
        sound = buf + off;
        effect_sound_seq_init(sound, &g_effect_oef2_data, g_hit_sound_cmds);
        particle->attachment = sound;
        particle++;

        particle_mgr_start(mgr, particle, 1, scale, delay, 0, 0);
        MMI_COPY_VEC_A3(&particle->trans, &spawn_pos);
        particle->rot.v.y = yaw;
        delay += 75;
        particle++;

        spawn_pos.v.x = base_pos.v.x + op_random(10.0f);
        spawn_pos.v.y = base_pos.v.y - op_random_p(10.0f);
        spawn_pos.v.z = base_pos.v.z + op_random(10.0f);
    }

    end_delay = delay - 75;
    g_caster_motion_cmds[0].arg = end_delay;
    effect_motion_seq_init(-1, &g_motion_seq, (end_delay > 0) ? &g_caster_motion_cmds[0] : &g_caster_motion_cmds[1]);

    fade = g_screen_fades;
    effect_screen_fade_gray_start(&fade[0], 1.0f, 1.5f, 8, 0);
    effect_screen_fade_gray_start(&fade[1], 1.5f, 1.0f, 16, delay + 5);
    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(effect_motion_particles_wait_done_task));
    return 0;
}
