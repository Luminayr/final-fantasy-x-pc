/* Effect 09724 (Icefall, Winter Storm, Krysta, Ice Gem): Init of the scene. It starts one particle with sound per
 * hit, 45 frames apart, on the target of that hit; the particle deals the damage itself. A target on the ground gets
 * a second particle on the ground, a flying one a different particle. The scene turns dark and bluish and gets
 * bright again 85 frames after the start of the last hit. The main task updates the particles every frame and then ends the effect. */
#include "p8_particle_setup.h"
#include "p8_hit_effect.h"

#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
#include "ice_fury_particles.h"
extern u8 g_work_mem[];
extern u8 g_particle_prop_ops[];
extern ScriptSlotCallback g_ground_ice_slot_callbacks[];
extern ScriptSlotCallback g_flying_hit_slot_callbacks[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8Targets g_targets;
extern P8Fade g_screen_fades[];
extern P8PppMgr g_particle_mgr;
extern P8PObj g_hit_particles[];
extern void *g_particle_heap_buf;

extern void icefall_main_task(P8Task *);
extern void effect_env_tri_draw_shape1_rot094(struct ScriptWork *, int);
extern void effect_env_tri_draw_shape8_rot0(struct ScriptWork *, int);

static inline void copy_vec(float *dst, float *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

int icefall_scene_init(void)
{
    float pos[4];
    signed char ids[16];
    u8 *mem = g_work_mem;
    P8PppMgr *mgr;
    P8PObj *particle;
    P8Fade *fade;
    int delay;
    int i;

    g_particle_heap_buf = mem;
    g_ppp_packet_buf = mem + 0x40000;
    g_env_tri_packet_buf = mem + 0x120000;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, 0x40000);
    effect_targets_pick_weighted_hits(ids);
    particle = g_hit_particles;
    effect_target_get_yaw(-1);

    g_ground_ice_slot_callbacks[30] = effect_env_tri_draw_shape1_rot094;
    g_flying_hit_slot_callbacks[30] = effect_env_tri_draw_shape8_rot0;

    delay = 0;
    for (i = 0; i < g_targets.total; i++, delay += 45) {
        int id = ids[i];
        float yaw = op_random(3.1415927410125732f);
        float scale = op_random_p(0.2f) + 1.0f;

        effect_target_get_pos(id, pos, 5);
        if (effect_target_is_flying(id) == 0) {
            P8HitSound *hit;

            particle_mgr_start(mgr, particle, ICE_FURY_PARTICLE_HIT, scale * 0.4f, delay, 18, particle_apply_damage);
            copy_vec(particle->trans.f, pos);
            particle->rot.v.y = yaw;
            particle->param.chr = effect_target_get_chr_id(id);
            hit = (P8HitSound *)(mem + 0x200000) + i;
            effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
            particle->attachment = &hit->sound;

            particle++;
            particle_mgr_start(mgr, particle, ICE_FURY_PARTICLE_GROUND_ICE, scale * 0.3f, delay + 20, 0, 0);
            copy_vec(particle->trans.f, pos);
            particle->trans.f[1] = effect_target_get_ground_y(id) - 0.5f;
            particle->rot.v.y = yaw;
            particle->slotCallbacks = g_ground_ice_slot_callbacks;
            particle++;
        } else {
            P8HitSound *hit;

            particle_mgr_start(mgr, particle, ICE_FURY_PARTICLE_HIT_FLYING, scale * 0.3f, delay, 18,
                               particle_apply_damage);
            copy_vec(particle->trans.f, pos);
            particle->rot.v.y = yaw;
            particle->param.chr = effect_target_get_chr_id(id);
            hit = (P8HitSound *)(mem + 0x200000) + i;
            effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
            particle->attachment = &hit->sound;
            particle->slotCallbacks = g_flying_hit_slot_callbacks;
            particle++;
        }
    }

    g_env_tri_rot_y = 0.0f;
    fade = g_screen_fades;
    effect_screen_fade_gray_start(fade, 1.0f, 0.33f, 8, 0);
    fade->end[2] = 0.45f;
    fade++;
    effect_screen_fade_gray_start(fade, 0.33f, 1.0f, 16, delay + 40);
    fade->start[2] = 0.45f;

    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(icefall_main_task));
    return 0;
}
