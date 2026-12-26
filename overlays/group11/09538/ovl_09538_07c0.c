/* Effect 09538 (Blizzard Fury): sets up the scene. The hits are dealt out to the targets at random and follow each
 * other every 15 frames. Each hit starts one particle effect of random size with its sound at the target and applies
 * the damage 18 frames later. The caster gets its motion here too. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "p8_particle_setup.h"
#include "p8_hit_effect.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8MotCmd g_caster_motion_cmds[];
extern P8Targets g_targets;
extern P8Motion g_caster_motion_seq;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_hit_particles[];

int blizzard_fury_scene_init(void)
{
    u8 *buf = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    signed char order[16];
    int i;
    int delay = 0;
    P8PObj *particle;
    int end_delay;

    g_ppp_packet_buf = buf + 0x40000;
    g_particle_heap_buf = buf;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    effect_targets_pick_weighted_hits(order);
    particle = g_hit_particles;
    effect_target_get_yaw(-1);
    for (i = 0; i < g_targets.total; i++) {
        int index = order[i];
        P8HitSound *hit;
        float scale = op_random_p(0.2f) * 0.2f + 0.2f;
        particle_mgr_start(mgr, particle, 0, scale, delay, 18, particle_apply_damage);
        delay += 15;
        effect_target_get_pos(index, &particle->trans.v.x, 5);
        particle->param.chr = effect_target_get_chr_id(index);
        hit = (P8HitSound *)(buf + 0x140000) + i;
        effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
        particle->attachment = &hit->sound;
        particle++;
    }
    end_delay = delay - 15;
    g_caster_motion_cmds[0].arg = end_delay;
    effect_motion_seq_init(-1, &g_caster_motion_seq, end_delay > 0 ? &g_caster_motion_cmds[0] : &g_caster_motion_cmds[1]);
    effect_task_enqueue(effect_task_alloc(effect_script_particles_poll));
    return 0;
}
