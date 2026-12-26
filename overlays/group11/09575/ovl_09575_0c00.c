#include "ovl_resident.h"
/* The same in 2 overlays (units.json lists them), here for 09575 (Blaster, Hyper Blaster): the caster plays motion
 * 178 or 186, by the one it is in now, and the scene waits for its end. */
extern int g_caster_id;

int blaster_caster_motion_start(void)
{
    int motionNum = MsGetMotionNum(g_caster_id);
    if (motionNum >= 177 && motionNum < 179) {
        MsEffectSetMotion(g_caster_id, 178);
    } else if (motionNum >= 185 && motionNum < 187) {
        MsEffectSetMotion(g_caster_id, 186);
    }
    return 1;
}

int blaster_caster_motion_wait(void)
{
    if (MsEffectCheckMotion(g_caster_id) == -1) {
        MsEffectEndMotion(g_caster_id, 0);
        return 0;
    }
    return 1;
}
