#include "p8_motion.h"
#include "blur_track.h"
#include "particle_shake.h"
#include "p8_types.h"
#include "common.h"
#include "externs.h"
#include "p8_api.h"

extern P8Motion g_caster_motion_seq;
extern P8Motion g_monster_motion_seq;
extern BlurTrack g_screen_blur;
extern ParticleShake g_screen_shake;

void desperado_main_task(P8Task *task)
{
    s32 casterDone = effect_motion_seq_update(&g_caster_motion_seq);
    s32 monsterDone = effect_motion_seq_update(&g_monster_motion_seq);

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && casterDone == 1 && monsterDone == 1) {
        g_screen_blur.flags &= ~1;
        g_screen_shake.flags &= ~4;
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
