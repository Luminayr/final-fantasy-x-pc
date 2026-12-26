/* Effect 09616 (Mighty Guard): init of the scene, also used by Mighty Wall and the Mighty G commands. For each
 * target, 15 frames after the one before, it starts one particle effect with a sound; after 20 frames the particle
 * applies the result of the command to that target. If the caster is in the party, every particle also makes the pad
 * vibrate. The effect ends when all particles are done. */
#include "p8_particle_setup.h"
#include "ovl_msg_types.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern u8 g_effect_oef2_data[];
extern u8 g_particle_prop_ops[];
extern u8 g_sound_cmds[];
extern OvlHdr g_targets;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_target_particles[];

extern int effect_target_is_party(int);
extern void mighty_guard_vibrate_cb(P8PObj *);

int mighty_guard_scene_init(void)
{
    u8 *mem = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    int i;
    int delay = 0;

    g_ppp_packet_buf = mem + 0x40000;
    g_particle_heap_buf = mem;
    mgr->cfg = P8ParticleConfig(g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    for (i = 0; i < g_targets.count; i++) {
        P8PObj *particle = &g_target_particles[i];
        u8 *sounds;
        particle_mgr_start(mgr, particle, 0, 0.1f, delay, 20, particle_apply_damage);
        effect_target_get_pos(i, &particle->trans.v.x, 0);
        particle->rot.v.y = effect_target_get_yaw(i);
        particle->offset.v.z = -6.0f;
        particle->trans.v.y -= 13.0f;
        particle->param.chr = effect_target_get_chr_id(i);
        if (effect_target_is_party(-1) == 1) {
            particle->on_tick = mighty_guard_vibrate_cb;
        }
        sounds = mem + ((i << 6) + 0x140000);
        effect_sound_seq_init(sounds, g_effect_oef2_data, g_sound_cmds);
        particle->attachment = sounds;
        delay += 15;
    }
    effect_task_enqueue(effect_task_alloc(effect_poll_particles_and_terminate));
    return 0;
}
