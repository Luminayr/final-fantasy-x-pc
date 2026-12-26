/* Effect 09536 (Bio Fury): the main task. When the motion, the particles, the fade of the screen and the tint of the
 * last target are finished, the effect ends 4 frames later. */
#include "p8_motion.h"
#include "p8_api.h"
#include "target_shade_pulse.h"

extern P8Motion g_caster_motion_seq;
extern struct P8PppMgr g_particle_mgr;
extern u8 *g_ppp_packet_buf;
extern int g_screen_fade_in_frames_left;
extern TargetShadePulse *g_last_target_shade_pulse;

void bio_fury_main_task(P8Task *task)
{
    int motion_done = effect_motion_seq_update(&g_caster_motion_seq);
    int particles_done = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);

    if (particles_done == 1 && motion_done == 1 && g_screen_fade_in_frames_left <= 0 && (g_last_target_shade_pulse->flags & 0x8000)) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
