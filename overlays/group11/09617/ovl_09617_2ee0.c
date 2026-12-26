/* Effect 09617 (Triumphant Grasp): the five motions of the caster. From frame 40 on he rises until he stands on the
 * ground. */
#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "ovl_resident.h"
#include "externs.h"

extern s32 g_caster_motion_ids[][5];

static inline void triumphant_grasp_caster_motion_step(EgoTaskCall *call, GraspCasterMotion *motion) {
    switch (motion->state) {
        case GRASP_CASTER_MOTION_0:
            MsEffectSetMotion(motion->caster->id, g_caster_motion_ids[motion->motionSet][0]);
            motion->state++;
            break;
        case GRASP_CASTER_MOTION_1:
            if (MsEffectCheckMotion(motion->caster->id) != 0) {
                MsEffectSetMotion(motion->caster->id, g_caster_motion_ids[motion->motionSet][1]);
                motion->timer = 69;
                motion->state++;
            }
            break;
        case GRASP_CASTER_MOTION_1_WAITS:
            if (motion->timer <= 0) {
                motion->state = GRASP_CASTER_MOTION_2;
                triumphant_grasp_caster_motion_step(call, motion);
                return;
            }
            break;
        case GRASP_CASTER_MOTION_2:
            MsEffectSetMotion(motion->caster->id, g_caster_motion_ids[motion->motionSet][2]);
            motion->state++;
            break;
        case GRASP_CASTER_MOTION_3:
            if (MsEffectCheckMotion(motion->caster->id) != 0) {
                MsEffectSetMotion(motion->caster->id, g_caster_motion_ids[motion->motionSet][3]);
                motion->timer = 30;
                motion->state++;
            }
            break;
        case GRASP_CASTER_MOTION_3_WAITS:
            if (motion->timer <= 0) {
                motion->state = GRASP_CASTER_MOTION_4;
                triumphant_grasp_caster_motion_step(call, motion);
                return;
            }
            break;
        case GRASP_CASTER_MOTION_4:
            MsEffectSetMotion(motion->caster->id, g_caster_motion_ids[motion->motionSet][4]);
            motion->state++;
            break;
        case GRASP_CASTER_MOTION_4_ENDS:
            if (MsEffectCheckMotion(motion->caster->id) != 0) {
                ego_chr_clear_org_mtx(motion->caster);
                MsEffectEndMotion(motion->caster->id, 0);
                ego_task_unlink(call->task);
                motion->state = GRASP_CASTER_DONE;
            }
            break;
    }

    if (motion->frame++ >= 40) {
        if (motion->position.v.y > motion->ground) {
            motion->position.v.y -= 0.15f;
            if (motion->position.v.y <= motion->ground) {
                motion->position.v.y = motion->ground;
            }
        }
    }
    motion->timer--;
}

void triumphant_grasp_caster_motion_task(EgoTaskCall *call) {
    EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */

    triumphant_grasp_caster_motion_step(call, call->context);
}
