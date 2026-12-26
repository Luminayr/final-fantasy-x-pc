/* Effect 09719 (Snow Flurry, Black Ice): Init of the scene. It starts one particle with sound per hit, 20 frames
 * apart, each on the target of that hit; the particle deals the damage itself. Flying targets get a different
 * particle than those on the ground. The scene is darkened to half and gets bright again 40 frames after the start of
 * the last hit. The shared task of 09128 updates the particles every frame and ends the effect. */
#include "ffx/types.h"
#include "ffx/oef2.h"
#include "p8_hit_effect.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern u8 g_work_mem[];
extern u8 *g_env_tri_packet_buf;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern P8PppMgr g_particle_mgr;
extern P8PObj g_hit_particles[16];
extern Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern ScriptSlotCallback g_ground_hit_slot_callbacks[];
extern ScriptSlotCallback g_flying_hit_slot_callbacks[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8Targets g_targets;
extern P8Fade g_screen_fades[2];
extern void effect_env_tri_draw_shape1(struct ScriptWork *, int);
extern void effect_env_tri_draw_shape8(struct ScriptWork *, int);
extern void effect_env_tri_particles_task(P8Task *);

extern void vu0_env_tri_set_rot(float, float);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_ENV_TRIANGLE_PACKETS = 0x140000,
    WORK_SOUNDS = 0x1C0000
};

int snow_flurry_scene_init(void)
{
    s8 order[16];
    u8 *heap = g_work_mem;
    P8PppMgr *mgr;
    P8PObj *particle;
    int i;
    int delay = 0;
    float heading;

    g_particle_heap_buf = heap;
    g_ppp_packet_buf = heap + WORK_PPP_PACKETS;
    g_env_tri_packet_buf = heap + WORK_ENV_TRIANGLE_PACKETS;
    mgr = &g_particle_mgr;
    mgr->cfg = op_oef2_a_get(&g_effect_oef2_data, OEF2_TABLE_PARTICLES, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
    effect_targets_pick_weighted_hits(order);
    particle = g_hit_particles;
    heading = effect_target_get_yaw(-1);
    g_ground_hit_slot_callbacks[10] = effect_env_tri_draw_shape1;
    g_flying_hit_slot_callbacks[13] = effect_env_tri_draw_shape8;

    for (i = 0; i < g_targets.total; i++) {
        int slot = order[i];
        float scale = op_random_p(0.2f) * 0.2f + 0.2f;
        P8HitSound *hit;

        if (effect_target_is_flying(slot) == 0) {
            particle_mgr_start(mgr, particle, 0, scale, delay, 0x14, particle_apply_damage);
            effect_target_get_pos(slot, particle->trans.f, 7);
            particle->slotCallbacks = g_ground_hit_slot_callbacks;
            particle->trans.v.y -= 0.5f;
        } else {
            particle_mgr_start(mgr, particle, 1, scale, delay, 0x14, particle_apply_damage);
            effect_target_get_pos(slot, particle->trans.f, 5);
            particle->slotCallbacks = g_flying_hit_slot_callbacks;
        }
        particle->rot.v.y = heading;
        particle->param.chr = effect_target_get_chr_id(slot);
        delay += 0x14;
        hit = (P8HitSound *)(heap + WORK_SOUNDS) + i;
        effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
        particle->attachment = &hit->sound;
        particle++;
    }

    vu0_env_tri_set_rot(-0.2f, 0.0f);
    effect_screen_fade_gray_start(g_screen_fades, 1.0f, 0.5f, 8, 0);
    effect_screen_fade_gray_start(&g_screen_fades[1], 0.5f, 1.0f, 0x10, delay + 0x14);
    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(effect_env_tri_particles_task));
    return 0;
}
