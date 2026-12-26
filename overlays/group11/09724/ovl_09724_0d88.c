/* Effect 09724 (Icefall, Winter Storm, Krysta, Ice Gem): the main task. It turns the reflection on the ice by 9
 * degrees a frame. When the particles and the fade of the screen are finished, the effect ends 4 frames later. */
#include "p8_types.h"
#include "p8_math.h"
#include "externs.h"
#include "p8_api.h"

extern int g_screen_fade_in_remaining;
extern struct P8PppMgr g_particle_mgr;

extern void vu0_env_tri_set_pkt_buf(void *);

void icefall_main_task(P8Task *task)
{
    wrap_angle(&g_env_tri_rot_y, 0.15707963705062866f);
    vu0_env_tri_set_pkt_buf(g_env_tri_packet_buf);
    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && g_screen_fade_in_remaining <= 0) {
        task->arg.value = 3;
        task->top->fn = effect_task_terminate_after_delay;
    }
}
