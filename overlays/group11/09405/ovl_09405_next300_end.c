#include "rcef_overlay.h"
void munch_target_end_motion_seq(W3Task *task)
{
 MsEffectEndMotion(g_RcefMainCtx.targets[0],0);
 task->flags |= RCEF_TASK_END;
}
