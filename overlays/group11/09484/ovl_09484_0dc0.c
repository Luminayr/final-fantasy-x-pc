/* Effect 09484 (Blizzaga Fury): the main task. It turns the reflection on the ice by 9 degrees a frame. When the
 * motion, the particles and the fade of the screen are finished, the effect ends 4 frames later. */
#include "p8_motion.h"
#include "p8_types.h"
#include "externs.h"
#include "p8_math.h"
#include "p8_api.h"

extern P8Motion g_caster_motion_seq;
extern int g_fade_in_frames_left;
extern struct P8PppMgr g_particle_mgr;

extern void vu0_env_tri_set_pkt_buf(void *);

void blizzaga_fury_main_task(P8Task *task)
{
    int motionDone = effect_motion_seq_update(&g_caster_motion_seq);

    wrap_angle(&g_env_tri_rot_y, 0.15707963705062866f);
    vu0_env_tri_set_pkt_buf(g_env_tri_packet_buf);
    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && motionDone == 1 && g_fade_in_frames_left <= 0) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
