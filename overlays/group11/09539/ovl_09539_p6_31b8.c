/* The same in 41 overlays (units.json lists them), here for 09539 (Thunder Fury): the wait for the resources of the
 * effect; when they are there it reports the effect as ready. */
#include "p6_overlay.h"
#include "ovl_resident.h"
#include "effect_start_states.h"
#include "ffx/oef2.h"

extern int g_start_state;
extern int g_effect_id;

int ego_effect_wait_ready_immediate(void)
{
    /* Loading steps: go on to the next step in the same frame as soon as the present one is done. */
    for (;;) {
        switch (g_start_state) {
        case EFFECT_START_WAIT_CUE:
            if (op_et_cue_busy_check(OEF2_USER_EGO) == 0) {
                g_start_state++;
                continue;
            }
            return 0;
        case EFFECT_START_WAIT_TEXTURES:
            if (op_oef2_tex_clut_cue_check(OEF2_USER_EGO) == 0) {
                g_start_state++;
                continue;
            }
            return 0;
        case EFFECT_START_WAIT_SOUNDS:
            if (op_oef2_sound_cue_check(OEF2_USER_EGO) == 0) {
                MsEffectReady(g_effect_id, 0);
                g_start_state = EFFECT_START_READY;
            }
            return 0;
        default:
            return 0;
        }
    }
}
