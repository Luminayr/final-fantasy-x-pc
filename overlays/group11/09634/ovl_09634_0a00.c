/* Effect 09634 (Negation): sets up the whole scene. One particle part follows bone 151 of the caster from the start.
 * A second one starts after 70 frames, 120 units away from the caster on the line along which it faces, and applies
 * the hit result to all targets on its frame 130. The effect ends when all particles are done. */
#include "p8_particle_setup.h"

extern u8 g_work_mem[];
extern u8 g_effect_oef2_data[];
extern u8 g_particle_prop_ops[];
extern void effect_apply_damage_all(P8PObj *);
extern u8 g_damage_particle_sound_cmds[];
extern u8 g_caster_bone_sound_cmds[];
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_caster_particles[];

extern void particle_mgr_init(void *, void *, void *, int);
extern float effect_target_get_yaw(int);
extern void *particle_mgr_start(void *, void *, int, float, int, int, void *);
extern void effect_target_get_pos(int, void *, int);
extern void effect_sound_seq_init(void *, void *, void *);
extern void effect_set_map_color_mod(int);
extern P8Task *effect_task_alloc(P8TaskFn);
extern void effect_task_enqueue(P8Task *);
extern void effect_poll_particles_and_terminate(P8Task *);
extern void boss_attach_bone151_cb(P8PObj *);

/* Brings an angle back between -pi and pi. */
static __inline__ float wrap_angle(float a)
{
    if (a > 3.1415927f) {
        a -= 6.2831855f;
    } else if (a < -3.1415927f) {
        a += 6.2831855f;
    }
    return a;
}

int boss_negation_alt_scene_init(void) {
    u8 *mem = g_work_mem;
    P8PppMgr *mgr = &g_particle_mgr;
    P8PObj *particle;
    u8 *damageSounds;
    u8 *casterSounds;
    float yaw;

    g_ppp_packet_buf = mem + 0x40000;
    g_particle_heap_buf = mem;
    mgr->cfg = P8ParticleConfig(g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    yaw = effect_target_get_yaw(-1);
    yaw = wrap_angle(yaw + 1.5707964f);
    particle = g_caster_particles;
    particle_mgr_start(mgr, particle, 0, 0.2f, 70, 130, effect_apply_damage_all);
    effect_target_get_pos(-1, &particle->trans.v.x, 0);
    particle->rot.v.y = yaw;
    particle->offset.v.x = 120.0f;
    particle->trans.v.y -= 30.0f;
    damageSounds = mem + 0x140000;
    effect_sound_seq_init(damageSounds, g_effect_oef2_data, g_damage_particle_sound_cmds);
    particle->attachment = damageSounds;
    particle++;
    particle_mgr_start(mgr, particle, 1, 0.8f, 0, 0, 0);
    particle->rot.v.y = effect_target_get_yaw(-1);
    particle->on_tick = boss_attach_bone151_cb;
    casterSounds = mem + 0x140040;
    effect_sound_seq_init(casterSounds, g_effect_oef2_data, g_caster_bone_sound_cmds);
    particle->attachment = casterSounds;
    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(effect_poll_particles_and_terminate));
    return 0;
}
