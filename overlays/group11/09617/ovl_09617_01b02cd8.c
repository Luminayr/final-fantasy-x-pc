#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "externs.h"

void triumphant_grasp_scale_task(EgoTaskCall *call) {
    GraspScale *grow = call->context;

    switch (grow->state) {
    case GRASP_SCALE_START:
        grow->size = 0.0f;
        grow->state++;
        /* fallthrough */
    case GRASP_SCALE_GROWS:
        grow->size += 0.008f;
        if (grow->size >= 1.0f) {
            grow->state = GRASP_SCALE_WAIT_PARTICLE;
        }
        break;
    case GRASP_SCALE_WAIT_PARTICLE:
        if (grow->particle.flags & 4) {
            ego_task_unlink(call->task);
            grow->state = GRASP_SCALE_DONE;
        }
        break;
    }
    grow->scale.v.w = (grow->size + grow->minSize) * 0.02f * 4.5f;
}
