/* Holds the effect back until its resources are loaded, reports it as ready, and waits until the battle lets it
 * start. The includer defines SHARED_FN and SHARED_S1 to SHARED_S4, and declares what is used here. */
#include "ffx/oef2.h"

int SHARED_FN(void)
{
    if (Sg_GetCurExecFrames() == 0) {
        return 0;
    }
    if (SHARED_S1 == 0) {
        if (op_et_cue_busy_check(OEF2_USER_TIMED_EFFECT) != 0) {
            return 1;
        }
        SHARED_S1++;
    }
    if (SHARED_S2 == 0) {
        SHARED_S2 = 1;
        MsEffectReady(SHARED_S3, 1);
    }
    if (SHARED_S4 == 0) {
        if (MsEffectMotionLevel(SHARED_S3) > 0) {
            SHARED_S4++;
        } else {
            return 1;
        }
    }
    HOST_ONLY(return 1;) /* the original leaves the counter in $v0; 0 would end the entry of the timeline */
}
