/* Effect 09463 (Self-Destruct): the main task. When the bomb goes off, the caster disappears and its path ends. The
 * effect ends 4 frames after the particles, the path and the fade of the screen are finished. */
#include "p8_character_path.h"

#include "task_transition.h"
#include "p8_api.h"

extern int g_detonation_timer;
extern struct P8CharacterPath g_caster_path;
extern struct P8PppMgr g_particle_mgr;
extern u8 *g_ppp_packet_buf;
extern u16 g_caster_path_flags;
extern int g_screen_fade_in_remaining;

void bomb_self_destruct_main_task(P8Task *task)
{
    if (g_detonation_timer > 0) {
        g_detonation_timer--;
        if (g_detonation_timer == 0) {
            effect_target_set_visible(-1, 0);
            effect_target_set_shade_color(-1, 1.0f, 1.0f, 1.0f, 1);
            effect_motion_seq_end(&g_caster_path, 1);
        }
    }

    if (particle_mgr_update(&g_particle_mgr, g_ppp_packet_buf) == 1 && (g_caster_path_flags & P8_PATH_COMPLETE) && g_screen_fade_in_remaining <= 0) {
        SetTaskCountdown(task, 3, effect_task_terminate_after_delay);
    }
}
