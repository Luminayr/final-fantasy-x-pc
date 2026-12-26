#include "draws_sword_tasks.h"
#include "ovl_resident.h"

void draws_sword_fp_enable_task(EgoTaskCall *call)
{
    FpEnableWork *work = call->context;

    switch (work->state) {
    case FP_SET_DELAY:
        work->timer = 119;
        work->state++;
    case FP_WAITS:
        if (work->timer <= 0) {
            work->state = FP_ENABLE;
            draws_sword_fp_enable_task(call);
            return;
        }
        break;
    case FP_ENABLE:
        pppFpIDon(g_fp_id_pairs[work->index].second);
        ego_task_unlink(call->task);
        work->state = FP_FINISHED;
        break;
    }
    work->timer--;
}
