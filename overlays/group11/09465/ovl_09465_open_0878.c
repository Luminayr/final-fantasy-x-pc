/* Effect 09465 (Aqua Breath): the breath begins, with sound and vibration. One task sweeps it over the field, and
 * for each target a task waits until it is hit. */
#include "rcef_overlay.h"
#include "aqua_breath.h"

extern void aqua_breath_ring_sweep_seq(W3Task *);

void aqua_breath_spawn_waves_vibrate_seq(W3Task *task)
{
    int caster;
    int i;

    caster = g_RcefMainCtx.caster;
    for (i = 0; i < g_target_count; i++) {
        W3Task *child = RcefStartTask(&g_RcefMainCtx, aqua_breath_target_hit_wait_seq);
        child->frame[child->sp].count = i;
    }
    rcefPlaySe(AQUA_BREATH_SE_BREATH);
    rcefSetVibrate(0, 0);
    rcefMainCreateTask(&g_RcefMainCtx, aqua_breath_ring_sweep_seq);
    rcefTaskSetSeq(task, aqua_breath_sustain_m193_90f_seq);
    rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
    task->frame[task->sp].count = caster;
}
