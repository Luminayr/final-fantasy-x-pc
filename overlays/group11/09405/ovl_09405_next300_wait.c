/* Effect 09405 (Munch, Chow Time): reports that the effect is ready and waits for the motions before the approach. */
#include "rcef_overlay.h"
void munch_approach_target_seq(W3Task *);
void munch_ready_seq(W3Task *task)
{
 rcefEffectReady(0);
 rcefTaskSetSeq(task,munch_approach_target_seq);
 rcefTaskCallSeq(task,rcefTaskWaitMotionLevelSeq);
}
