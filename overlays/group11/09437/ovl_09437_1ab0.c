/* Effect 09437 (Blitz Ace): the camera gets the character with the highest affection, or -1 if there is none. */
#include "common.h"
#include "ovl_resident.h"

extern int MsEffectChrGetLoveLoveMax(void);

void blitz_ace_set_partner_cam_buf(void)
{
    int partner = MsEffectChrGetLoveLoveMax();
    int camera = -1;
    if (partner > camera) {
        camera = partner;
    }
    MsEffectSetCameraBuf(0, camera);
}
