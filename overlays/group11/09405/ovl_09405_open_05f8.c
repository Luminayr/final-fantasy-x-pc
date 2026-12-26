/* Effect 09405 (Munch, Chow Time): the first step. It notes the color status of the target and whether the target
 * will die, and whether the caster is model 0x1041, which stops farther from its target. Then it starts the sound
 * stream and waits until the resources are loaded. */
#include "rcef_overlay.h"

int MsGetColorStatus(int id);

extern W3Task *g_target_task;
extern int g_use_long_approach_dist;
extern int g_target_will_die;
extern int g_target_color_status;

extern void munch_ready_seq(W3Task *task);

void munch_init_seq(W3Task *task)
{
    int target = g_RcefMainCtx.targets[0];
    int caster = g_RcefMainCtx.caster;

    g_target_color_status = MsGetColorStatus(target);
    g_target_task = 0;
    g_use_long_approach_dist = (MsGetChrModelID(caster) == 0x1041);
    g_target_will_die = MsGetDamageStatus(g_RcefMainCtx.eff_id, target, 0, 0, 0, 0, 0, 0);
    rcefPlayStream(2, 0);
    rcefTaskSetSeq(task, munch_ready_seq);
    rcefTaskCallSeq(task, rcefTaskWaitCueIdleSeq);
}
