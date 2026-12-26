/* The end of the cast of Aqua Breath (09428, 09465, 09579): the caster breathes on, plays the motion behind it and
 * goes back to its normal one. aqua_breath_task_end_seq is also the last step of the other tasks. The includer
 * defines AQUA_BREATH_SUSTAIN_SEQ and AQUA_BREATH_RECOVER_SEQ, the first two functions, AQUA_BREATH_SUSTAIN_MOTION
 * and AQUA_BREATH_RECOVER_MOTION, their motions, and AQUA_BREATH_SUSTAIN_FRAMES. */
#include "rcef_overlay.h"
extern int g_RcefMainCaster;
extern int g_cast_done;
void AQUA_BREATH_SUSTAIN_SEQ(W3Task *task);
void AQUA_BREATH_RECOVER_SEQ(W3Task *task);
void aqua_breath_finish_seq(W3Task *task);
void aqua_breath_task_end_seq(W3Task *task);

void AQUA_BREATH_SUSTAIN_SEQ(W3Task *task)
{
    rcefSetMotion(g_RcefMainCaster, AQUA_BREATH_SUSTAIN_MOTION);
    rcefTaskSetSeq(task, AQUA_BREATH_RECOVER_SEQ);
    rcefTaskWait(task, AQUA_BREATH_SUSTAIN_FRAMES);
}

void AQUA_BREATH_RECOVER_SEQ(W3Task *task)
{
    int caster = g_RcefMainCaster;
    rcefSetMotion(caster, AQUA_BREATH_RECOVER_MOTION);
    rcefTaskSetSeq(task, aqua_breath_finish_seq);
    rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
    task->frame[task->sp].count = caster;
}

void aqua_breath_finish_seq(W3Task *task)
{
    g_cast_done = 1;
    rcefResetCasterMotion();
    rcefTaskSetSeq(task, aqua_breath_task_end_seq);
}

void aqua_breath_task_end_seq(W3Task *task)
{
    task->flags |= RCEF_TASK_END;
}
