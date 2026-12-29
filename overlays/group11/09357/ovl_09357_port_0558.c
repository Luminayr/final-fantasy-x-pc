/* EE Battle-Effect Overlay: group 0x11, file 09357, 0x01B00558..0x01B00764.
 * The decomp has no C for this function. Written from its instructions for the port; it does not match. */
#include "shared/script/rcef/rcef_overlay.h"

float acosf(float);

extern int D_01B01108[3]; /* the target in the middle, the first and the last one */
extern float D_01B01118[3]; /* their directions from the caster in degrees */
extern float D_01B01124;
extern int D_01B01128;
extern int D_01B0112C;

void flamethrower_wait_ready_seq(W3Task *t);

void flamethrower_init_aim_seq(W3Task *t)
{
    float caster[4];
    float d[4];
    float farthest = 0.0f;
    int i;

    D_01B01108[2] = g_RcefMainCtx.target_count - 1;
    D_01B01108[0] = g_RcefMainCtx.target_count / 2;
    D_01B01108[1] = 0;
    rcefGetChrPos(g_RcefMainCtx.caster, 12, caster);
    for (i = 0; i < 3; i++) {
        float target[4];
        float length;

        rcefGetChrPosOpt(g_RcefMainCtx.targets[D_01B01108[i]], 6, target);
        d[0] = target[0] - caster[0];
        d[1] = 0.0f;
        d[2] = target[2] - caster[2];
        d[3] = 0.0f;
        length = rcVec3fLength(d);
        if (farthest < length) {
            farthest = length;
        }
        rcVec3fNormalize(d);
        D_01B01118[i] = acosf(d[2]);
        if (d[0] > 0.0f) {
            D_01B01118[i] = 6.2831855f - D_01B01118[i];
        }
        D_01B01118[i] = (6.2831855f - D_01B01118[i]) * 57.295780f;
    }
    D_01B0112C = 0;
    D_01B01128 = 0;
    D_01B01124 = farthest / 400.0f;
    rcefPlayStream(1, 0);
    rcefTaskSetSeq(t, flamethrower_wait_ready_seq);
    rcefTaskCallSeq(t, rcefTaskWaitCueIdleSeq);
}
