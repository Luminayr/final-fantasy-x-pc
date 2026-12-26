/* Effect 09606 (Death): the dying caster dissolves, in the same scene as 09293. This init starts the caster's
 * motions, six particles, the sounds, a flash and the darkening of the picture, which goes back after 350 frames. A
 * copy of the caster's model is then drawn that is transparent inside six growing spheres, until nothing is left. The
 * tasks that move and draw all this every frame are in 09293/ovl_09293_01b01de0.c. */
#include "ffx/types.h"
#include "p8_motion.h"
#include "color_flash.h"
#include "p8_effects.h"
#include "p8_particle_setup.h"
#include "vu0.h"
#include "p8_api.h"

typedef union Ovl09606Vec {
    float f[4];
    u_long128 q;
} Ovl09606Vec;

extern PppPropOps g_particle_prop_ops[];
extern P8SeqCmd g_caster_sound_cmds[];
extern const P8MotCmd g_caster_motion_cmds[];
extern void death_effect_update_task(P8Task *);
extern void death_blade_spark_emitter_task(P8Task *);
extern void death_sync_par_to_bone45_cb(P8PObj *);
extern void death_aura_activate_cb(P8PObj *);
extern P8Motion g_caster_motion_seq;
extern P8PObj g_death_particles[];
extern ColorTrack g_screen_flash;
extern P8Fade g_screen_fades[];
extern P8SoundFollower g_caster_sound_follower;
extern u8 *g_caster_mdc;
extern u8 *g_shape_packet_buf;
extern int g_dissolve_started;
extern int g_dissolve_final_growth;
extern P8PppMgr g_particle_mgr;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

void death_aura_nodes_init(void);
void death_target_apply_tex_and_mdc(void);

/* Places in the work memory; the particle heap is at its start. */
enum {
    WORK_HEAP_SIZE = 0x40000,
    WORK_PPP_PACKETS = WORK_HEAP_SIZE,
    WORK_SHAPE_PACKETS = 0x140000,
    WORK_CASTER_MDC = 0x150000,
    WORK_SIMPLE_PARTICLES = 0x190000
};

int dissolve_death_alt_scene_init(void)
{
    u8 *base = g_work_mem;
    float casterPos[4];
    float yaw;
    P8PppMgr *manager;
    P8PObj *particle;
    P8Task *task;

    g_particle_heap_buf = base;
    g_ppp_packet_buf = base + WORK_PPP_PACKETS;
    g_shape_packet_buf = base + WORK_SHAPE_PACKETS;
    g_caster_mdc = base + WORK_CASTER_MDC;

    manager = &g_particle_mgr;
    manager->cfg = P8ParticleConfig(&g_effect_oef2_data, 0);
    particle_mgr_init(manager, g_particle_prop_ops, g_particle_heap_buf, WORK_HEAP_SIZE);

    effect_target_get_pos(-1, casterPos, 0);
    yaw = effect_target_get_yaw(-1);

    /* after 10 and 35 frames the same particle twice, 30 units above the caster's place */
    particle = &g_death_particles[0];
    particle_mgr_start(&g_particle_mgr, particle, 3, 0.06f, 10, -1, 0);
    MMI_COPY_VEC_A3(particle->trans.f, casterPos);
    particle->rot.v.y = yaw;
    particle->trans.f[1] -= 30.0;

    particle = &g_death_particles[1];
    particle_mgr_start(&g_particle_mgr, particle, 3, 0.06f, 35, -1, 0);
    MMI_COPY_VEC_A3(particle->trans.f, casterPos);
    particle->rot.v.y = yaw;
    particle->trans.f[1] -= 30.0;

    /* after 98 frames one at bone 69 */
    particle = &g_death_particles[2];
    particle_mgr_start(&g_particle_mgr, particle, 1, 0.6f, 98, 0, death_sync_par_to_bone45_cb);
    particle->offset.v.x += 500.0f;

    /* after 118 and 168 frames two more above his place */
    particle = &g_death_particles[3];
    particle_mgr_start(&g_particle_mgr, particle, 4, 0.03f, 118, -1, 0);
    MMI_COPY_VEC_A3(particle->trans.f, casterPos);
    particle->rot.v.y = yaw;
    particle->trans.f[1] -= 10.0f;
    particle->offset.v.z -= 20.0f;

    particle = &g_death_particles[4];
    particle_mgr_start(&g_particle_mgr, particle, 5, 0.52f, 168, -1, 0);
    MMI_COPY_VEC_A3(particle->trans.f, casterPos);
    particle->rot.v.y = yaw;
    particle->trans.f[1] -= 20.0f;
    particle->offset.v.z -= 5.0f;

    /* after 208 frames the last one; with it he begins to dissolve */
    particle = &g_death_particles[5];
    particle_mgr_start(&g_particle_mgr, particle, 2, 0.32f, 208, 0, death_aura_activate_cb);
    MMI_COPY_VEC_A3(particle->trans.f, casterPos);
    particle->rot.v.y = yaw;
    particle->trans.f[1] -= 12.0f;
    particle->offset.v.z -= 7.0f;

    death_target_apply_tex_and_mdc();
    effect_target_set_draw_en_effect(-1, 1);
    death_aura_nodes_init();

    g_dissolve_started = 0;
    g_dissolve_final_growth = 0;

    effect_sound_follower_start(&g_caster_sound_follower, &g_effect_oef2_data, g_caster_sound_cmds, 1);
    g_caster_sound_follower.target = -1;

    /* a flash in the first 24 frames; the picture gets dark in 90 and light again in 90 from frame 350 on */
    set_flash(&g_screen_flash, 0x40, 0x80, 0, 0);
    effect_color_flash_start(&g_screen_flash, 0x18);

    effect_screen_fade_gray_start(&g_screen_fades[0], 1.0f, 0.45f, 0x5A, 0);
    g_screen_fades[0].end[1] = 0.5f;
    effect_screen_fade_gray_start(&g_screen_fades[1], 0.45f, 1.0f, 0x5A, 0x15E);
    g_screen_fades[1].start[1] = 0.5f;

    effect_set_map_color_mod(1);
    effect_motion_seq_init(-1, &g_caster_motion_seq, g_caster_motion_cmds);

    task = effect_task_alloc(shape_draw_work_reset_packet);
    task->group = 1;
    effect_task_enqueue(task);

    /* sparks at the blade, a large and three small ones a frame: for 24 frames from the start, 25 from frame 60, 11
     * from frame 105 */
    task = effect_task_alloc(death_blade_spark_emitter_task);
    task->arg.half[0] = 0;
    task->arg.half[1] = 0x19;
    effect_task_enqueue(task);

    task = effect_task_alloc(death_blade_spark_emitter_task);
    task->arg.half[0] = 0x3C;
    task->arg.half[1] = 0x1A;
    effect_task_enqueue(task);

    task = effect_task_alloc(death_blade_spark_emitter_task);
    task->arg.half[0] = 0x69;
    task->arg.half[1] = 0x0C;
    effect_task_enqueue(task);

    simple_particle_pool_init(base + WORK_SIMPLE_PARTICLES, 0x100);

    task = effect_task_alloc(death_effect_update_task);
    task->group = 2;
    effect_task_enqueue(task);

    return 0;
}
