/* Effect 09536 (Bio Fury): sets up the scene. The hits are dealt out to the targets at random and follow each other
 * every 60 frames. Each hit starts a particle effect with sound that applies its damage, one kind for targets on the
 * ground and another for flying ones, and tints the target green for a while. The map is darkened until the last hit
 * is over. */
#include "ffx/types.h"
#include "p8_particle_setup.h"
#include "p8_motion.h"
#include "p8_api.h"
#include "p8_effects.h"
#include "target_shade_pulse.h"
#include "ovl_resident.h"

extern unsigned char g_work_mem[];
extern unsigned char *g_particle_heap_buf;
extern unsigned char *g_ppp_packet_buf;
extern PppPropOps g_particle_prop_ops[];
extern P8SeqCmd g_hit_sound_cmds[];
extern P8MotCmd g_caster_motion_cmds[];
extern P8Targets g_targets;
extern P8Motion g_caster_motion_seq;
extern P8Fade g_screen_fades[];
extern P8PppMgr g_particle_mgr;
extern P8PObj g_hit_particles[];
extern struct Oef2Hdr g_effect_oef2_data;
extern TargetShadePulse *g_last_target_shade_pulse;

extern void bio_fury_main_task(P8Task *);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHADE_PULSES = 0x140400
};

int bio_fury_scene_init(void) {
    signed char targets[16];
    int i;
    int delay;
    int end_delay;
    unsigned char *buf;
    P8PppMgr *mgr;
    P8PObj *obj;
    TargetShadePulse *pulse;
    P8Fade *fades;
    P8Task *task;
    float casterYaw;

    buf = g_work_mem;
    mgr = &g_particle_mgr;
    g_ppp_packet_buf = buf + WORK_PPP_PACKETS;
    g_particle_heap_buf = buf;
    mgr->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);
    effect_targets_pick_weighted_hits(targets);

    obj = g_hit_particles;
    pulse = (TargetShadePulse *)(buf + WORK_SHADE_PULSES);
    delay = 0;
    casterYaw = effect_target_get_yaw(-1);

    for (i = 0; i < g_targets.total; i++) {
        int id = targets[i];
        float scale = (op_random_p(0.2f) + 1.0f) * 0.12f;
        void *slot;

        if (effect_target_is_flying(id) == 0) {
            particle_mgr_start(mgr, obj, 0, scale, delay, 30, particle_apply_damage);
            effect_target_get_pos(id, &obj->trans, 7);
            obj->trans.v.y -= 0.5f;
        } else {
            particle_mgr_start(mgr, obj, 1, scale, delay, 30, particle_apply_damage);
            effect_target_get_pos(id, &obj->trans, 5);
        }

        obj->rot.v.y = casterYaw;
        obj->param.chr = effect_target_get_chr_id(id);
        slot = buf + ((i << 6) + 0x140000);
        effect_sound_seq_init(slot, &g_effect_oef2_data, g_hit_sound_cmds);
        obj->attachment = slot;

        /* green within 32 frames from frame 12 of the hit on; 59 frames after its start it goes back within 16 */
        pulse->shadeR = 0.5f;
        pulse->shadeG = 1.3f;
        pulse->shadeB = 0.5f;
        pulse->shadeFadeFrames = 32;
        pulse->shadeFadeDelay = delay + 12;
        pulse->endFadeFrames = 16;
        pulse->endFadeDelay = 58;
        pulse->targetIndex = id;
        effect_target_shade_pulse_start(pulse);
        g_last_target_shade_pulse = pulse;

        obj++;
        delay += 60;
        pulse++;
    }

    end_delay = delay - 60;
    g_caster_motion_cmds[0].arg = end_delay;
    effect_motion_seq_init(-1, &g_caster_motion_seq, (end_delay > 0) ? &g_caster_motion_cmds[0] : &g_caster_motion_cmds[1]);

    fades = g_screen_fades;
    effect_screen_fade_gray_start(&fades[0], 1.0f, 0.5f, 8, 0);
    fades[0].end[1] = 0.7f;
    effect_screen_fade_gray_start(&fades[1], 0.5f, 1.0f, 16, delay + 20);
    fades[1].start[1] = 0.7f;

    effect_set_map_color_mod(1);
    task = effect_task_alloc(bio_fury_main_task);
    task->group = 2;
    effect_task_enqueue(task);
    return 0;
}
