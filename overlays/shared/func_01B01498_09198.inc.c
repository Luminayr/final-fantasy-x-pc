/* Starts the script of a scene, with its resource file and the bank of resources that belongs to it. In debug mode
 * the debug controls can put another resource file in its place. Used by 09198, 09214, 09327, 09466, 09651 and 09750;
 * the includer defines SHARED_FN and SHARED_S1 to SHARED_S4, and declares V6DebugState and what else is used here. */
#include "ffx/oef2.h"
void SHARED_FN(int a)
{
    V6DebugState *hw = &g_OpDebugControls;
    void *end = SHARED_S1;
    Oef2Hdr *h;

    if (g_OpDebugMode == 0) {
        (&g_OpusHandlePool)->ovl = &SHARED_S2;
    } else if (hw->h40 & 0x10) {
        (&g_OpusHandlePool)->ovl = hw->wA8;
    } else {
        (&g_OpusHandlePool)->ovl = &SHARED_S2;
    }
    h = (&g_OpusHandlePool)->ovl;
    op_oef2_set2(h);
    op_oef2_set(h, SHARED_S3);
    SHARED_S4(opu_init(1, op_oef2_a_get(h, OEF2_TABLE_SCRIPTS, 0), h, end, 0x200, 0, a));
}
