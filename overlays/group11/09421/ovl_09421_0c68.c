/* Effect 09421 (Pollen, Goodnight): the main task. When the motion, the particles and all spores are finished, the
 * effect ends 4 frames later. */
#include "p8_motion.h"
#include "pollen.h"

extern P8Motion g_motion_seq;
extern void *g_ppp_packet_buf;

extern int animated_particle_pool_get_active_count(void);

void pollen_main_task(P8Task *task)
{
    int motionDone = effect_motion_seq_update(&g_motion_seq);

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && animated_particle_pool_get_active_count() == 0 &&
        motionDone == 1) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
