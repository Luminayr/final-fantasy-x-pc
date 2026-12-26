/* Shared: waits for the textures, reports that the effect is ready and waits for its motion. The includer declares
 * what is used here. */
#include "ffx/oef2.h"

int timed_effect_ready_poll_ungated(void)
{
    if (g_cue_done == 0) {
        if (op_et_cue_busy_check(OEF2_USER_TIMED_EFFECT) != 0) {
            return 1;
        }
        g_cue_done = g_cue_done + 1;
    }
    if (g_ready_sent == 0) {
        g_ready_sent = 1;
        MsEffectReady(g_effect_id, 0);
    }
    if (g_motion_ready == 0) {
        if (MsEffectMotionLevel(g_effect_id) > 0) {
            g_motion_ready = g_motion_ready + 1;
            return g_motion_ready;
        }
        return 1;
    }
    return g_motion_ready;
}
