#include "p8_motion.h"
#include "p8_types.h"
#include "externs.h"
#include "p8_api.h"

extern void stone_breath_emit_cloud_step(void);

extern P8Motion g_caster_motion_seq;
extern s32 g_screen_fade_in_remaining;

void stone_breath_main_task(P8Task *task)
{
    s32 particlesDone;

    stone_breath_emit_cloud_step();
    particlesDone = particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf);
    if (effect_motion_seq_update(&g_caster_motion_seq) == 1 && particlesDone == 1 && g_scaled_breath_particle_active_count == 0 && g_screen_fade_in_remaining <= 0) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
