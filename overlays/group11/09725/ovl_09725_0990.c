/* Effect 09725 (Icefall, Winter Storm, Krysta, Ice Gem, underwater): Init of the scene. It starts one particle with
 * sound per hit, 45 frames apart, on the target of that hit; the particle deals the damage itself. Unlike 09724 it
 * uses the same particle for all targets. The scene turns dark and bluish and gets bright again 65 frames after the
 * start of the last hit. A task shared with 09136 updates the particles every frame. */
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
extern ScriptSlotCallback g_hit_slot_callbacks[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8Targets g_targets;
extern P8Fade g_screen_fades[2];
extern void blizzaga_uw_draw_ice_cb(struct ScriptWork *, int);
extern void effect_env_tri_particles_task_slow(P8Task *);

extern void vu0_env_tri_set_rot(float, float);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_ENV_TRIANGLE_PACKETS = 0x120000,
    WORK_SOUNDS = 0x200000
};

int icefall_uw_scene_init(void)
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
    g_hit_slot_callbacks[30] = blizzaga_uw_draw_ice_cb;

    for (i = 0; i < g_targets.total; i++) {
        int slot = order[i];
        float scale = (op_random_p(0.2f) + 1.0f) * 0.3f;
        P8HitSound *hit;

        particle_mgr_start(mgr, particle, 0, scale, delay, 0x12, particle_apply_damage);
        delay += 0x2D;
        effect_target_get_pos(slot, particle->trans.f, 5);
        particle->rot.v.y = heading;
        particle->param.chr = effect_target_get_chr_id(slot);
        hit = (P8HitSound *)(heap + WORK_SOUNDS) + i;
        effect_sound_seq_init(&hit->sound, &g_effect_oef2_data, g_hit_sound_cmds);
        particle->attachment = &hit->sound;
        particle->slotCallbacks = g_hit_slot_callbacks;
        particle++;
    }

    vu0_env_tri_set_rot(0.0f, 0.0f);
    effect_screen_fade_gray_start(g_screen_fades, 1.0f, 0.33f, 8, 0);
    g_screen_fades[0].end[2] = 0.45f;
    effect_screen_fade_gray_start(&g_screen_fades[1], 0.33f, 1.0f, 0x10, delay + 0x14);
    g_screen_fades[1].start[2] = 0.45f;
    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(effect_env_tri_particles_task_slow));
    return 0;
}
