/* Effect 09421 (Pollen, Goodnight): the caster gives off yellow spores for 27 frames. Later a cloud of the same
 * spores forms above every target. Then a hit effect starts on each target, at slightly different times, and deals
 * the damage. This file sets the scene up, and pollen_main_task ends it when motion, particles and spores are
 * finished. */
#include "common.h"
#include "p8_motion.h"
#include "p8_particle_setup.h"

#include "vu0.h"
#include "pollen.h"
#include "p8_hit_effect.h"
#include "ovl_resident.h"

extern u8 g_work_mem[];
extern struct Oef2Hdr g_effect_oef2_data;
extern PppPropOps g_particle_prop_ops[];
extern P8SeqCmd g_caster_sound_cmds[];
extern P8SeqCmd g_target_sound_cmds[];
extern const P8MotCmd g_caster_motion_cmds[];
extern P8Targets g_targets;
extern P8Motion g_motion_seq;
extern PollenTarget g_target_particles[];
extern void *g_shape_packet_buf;
extern P8PObj g_caster_particle;
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;

extern void pollen_main_task(P8Task *);
extern void pollen_emit_spores_cb(P8PObj *);
extern void pollen_emit_cloud_task(P8Task *);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_ANIMATED_PARTICLES = 0x180000,
    WORK_SOUNDS = 0x190000
};

int pollen_scene_init(void)
{
    u8 *p = g_work_mem;
    struct Oef2Hdr *res;
    P8PppMgr *mgr;
    PollenTarget *target;
    P8Task *t;
    int i;

    g_particle_heap_buf = p;
    g_ppp_packet_buf = p + WORK_PPP_PACKETS;
    res = &g_effect_oef2_data;
    g_shape_packet_buf = p + WORK_SHAPE_PACKETS;
    mgr = &g_particle_mgr;
    mgr->cfg = P8ParticleConfig(res, 0);
    particle_mgr_init(mgr, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);

    particle_mgr_start(mgr, &g_caster_particle, 0, 0.15f, 23, 0, 0);
    effect_target_get_pos(-1, g_caster_particle.trans.f, 0);
    g_caster_particle.rot.v.y = effect_target_get_yaw(-1);
    g_caster_particle.trans.v.y -= 8.0f;
    g_caster_particle.on_tick = pollen_emit_spores_cb;
    {
        P8SoundSequence *sound = (P8SoundSequence *)(p + WORK_SOUNDS);
        effect_sound_seq_init(sound, res, g_caster_sound_cmds);
        g_caster_particle.attachment = sound;
    }

    target = g_target_particles;
    for (i = 0; i < g_targets.count; i++, target++) {
        float *pos = target->object.trans.f;
        /* the hit comes after 163 to 172 frames, the cloud above the target from frame 103 on for 29 frames */
        int delay = rand() % 10 + 163;
        P8SoundSequence *sound;

        particle_mgr_start(mgr, &target->object, 1, 0.15f, delay, 0, particle_apply_damage);
        effect_target_get_pos(i, pos, 1);
        target->object.rot.v.y = effect_target_get_yaw(i);
        target->object.param.chr = effect_target_get_chr_id(i);
        sound = &((P8HitSound *)(p + WORK_SOUNDS))[i + 1].sound;
        effect_sound_seq_init(sound, &g_effect_oef2_data, g_target_sound_cmds);
        target->object.attachment = sound;
        MMI_COPY_VEC_A3(target->cloudPosition, pos);
        target->cloudPosition[1] -= 50.0f;
        target->cloudDelay = 103;
        target->cloudFrames = 30;
        t = effect_task_alloc(pollen_emit_cloud_task);
        t->arg.work = target;
        effect_task_enqueue(t);
    }

    t = effect_task_alloc(shape_draw_work_reset_packet);
    t->group = 1;
    effect_task_enqueue(t);
    effect_motion_seq_init(-1, &g_motion_seq, g_caster_motion_cmds);
    animated_particle_pool_init(p + WORK_ANIMATED_PARTICLES, 512);
    t = effect_task_alloc(pollen_main_task);
    t->group = 2;
    effect_task_enqueue(t);
    return 0;
}
