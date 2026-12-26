/* The same in 4 overlays (units.json lists them), here for 09486 (Demi Fury): the main task. When the motion, the
 * particles and the fade of the screen are finished, the effect ends 4 frames later. */
#include "p8_motion.h"
#include "p8_types.h"
#include "p8_api.h"

extern P8Motion g_motion_seq;
extern struct P8PppMgr g_particle_mgr;
extern void *g_ppp_packet_buf; /* work memory of the particle programs */
extern int g_screen_fade_in_frames_left;

void effect_motion_particles_wait_done_task(P8Task *task)
{
    int motionDone = effect_motion_seq_update(&g_motion_seq);
    int particlesDone = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
    if (particlesDone == 1 && motionDone == 1 && g_screen_fade_in_frames_left <= 0) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
