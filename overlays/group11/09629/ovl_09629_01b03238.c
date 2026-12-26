#include "draws_sword_tasks.h"
#include "ovl_resident.h"

void draws_sword_aura_fp_task(EgoTaskCall *call)
{
    AuraFpWork *work = call->context;

    switch (work->state) {
    case FP_SET_DELAY:
        work->timer = 20;
        work->state++;
    case FP_WAITS:
        if (work->timer <= 0) {
            work->state = FP_ENABLE;
            draws_sword_aura_fp_task(call);
            return;
        }
        break;
    case FP_ENABLE:
        pppFpIDon(21);
        pppFpIDon(22);
        ego_task_unlink(call->task);
        work->state = FP_FINISHED;
        break;
    }
    work->timer--;
}
