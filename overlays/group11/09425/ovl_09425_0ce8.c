/* Effect 09425: the main task. When the motions of caster and target and the particles are finished, the effect ends
 * 4 frames later. */
#include "p8_motion.h"
#include "p8_types.h"
#include "p8_api.h"

extern P8Motion g_caster_motion_seq;
extern P8Motion g_target_motion_seq;
extern struct P8PppMgr g_particle_mgr;
extern void *g_ppp_packet_buf;

void dual_fade_death_main_task(P8Task *task)
{
    int motion0_done = effect_motion_seq_update(&g_caster_motion_seq);
    int motion1_done = effect_motion_seq_update(&g_target_motion_seq);
    int particles_done = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);

    if (particles_done == 1 && motion0_done == 1 && motion1_done == 1) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
