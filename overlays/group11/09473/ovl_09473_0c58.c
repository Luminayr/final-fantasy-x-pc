/* Effect 09473 (Death): holds the effect back until its resources are loaded, reports it as ready, and waits until
 * the battle lets it start. */
#include "ffx/oef2.h"
#include "ovl_resident.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern int g_effect_id;
int effect_wait_ready_gated(void) {
    if (Sg_GetCurExecFrames() == 0) {
        return 0;
    }
    if (g_cue_done == 0) {
        if (op_et_cue_busy_check(OEF2_USER_TIMED_EFFECT) != 0) {
            return 1;
        }
        g_cue_done++;
    }
    if (g_ready_sent == 0) {
        g_ready_sent = 1;
        MsEffectReady(g_effect_id, 0);
    }
    if (g_motion_ready == 0) {
        if (MsEffectMotionLevel(g_effect_id) > 0) {
            g_motion_ready++;
        } else {
            return 1;
        }
    }
    HOST_ONLY(return 1;) /* the original leaves the counter in $v0; 0 would end the entry of the timeline */
}
