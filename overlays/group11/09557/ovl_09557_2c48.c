/* Effect 09557 (Camisade): starts the task for the motions of Cindy; and the task of the burst at the leap, which
 * ends with its particle. */
#include "camisade.h"
#include "camisade_steps.h"
#include "ovl_resident.h"

void camisade_cindy_anim_start(CasterMotion *motion, EgoChr *caster, EgoVec *position, EgoFloat4 *start)
{
    ego_task_init(&motion->task, camisade_cindy_anim_task, motion);
    ego_task_push_back(&g_task_tag, &motion->task);
    sceVu0CopyVector(&motion->start, start);
    motion->position = position;
    motion->caster = caster;
    motion->state = CAMISADE_CASTER_MOTION_184;
}

static inline void camisade_leap_burst_step(EgoTaskCall *call, Burst *burst)
{
    switch (burst->state) {
    case CAMISADE_BURST_RUNS:
        if (burst->part.flags & 4) {
            burst->state = CAMISADE_BURST_END;
            camisade_leap_burst_step(call, burst);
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

void camisade_leap_burst_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */

    camisade_leap_burst_step(call, call->context);
}
