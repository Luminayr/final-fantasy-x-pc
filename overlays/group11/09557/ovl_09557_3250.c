/* Effect 09557 (Camisade): the task of the burst at the landing, which ends with its particle. */
#include "camisade.h"
#include "camisade_steps.h"

static inline void camisade_landing_burst_step(EgoTaskCall *call, Burst *burst)
{
    switch (burst->state) {
    case CAMISADE_BURST_RUNS:
        if (burst->part.flags & 4) {
            burst->state = CAMISADE_BURST_END;
            camisade_landing_burst_step(call, burst);
            return;
        }
        break;
    case CAMISADE_BURST_END:
        ego_task_unlink(call->task);
        burst->state = CAMISADE_BURST_DONE;
        break;
    }
    burst->timer--;
}

void camisade_landing_burst_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */

    camisade_landing_burst_step(call, call->context);
}
