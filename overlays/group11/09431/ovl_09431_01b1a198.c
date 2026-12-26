#include "total_annihilation.h"
#include "ovl_resident.h"
#include "total_annihilation_steps.h"

void total_annihilation_caster_motion_task(EgoTaskCall *call)
{
    CasterMotion *motion = call->context;
    EgoChr *caster = motion->caster;

    for (;;) {
        switch (motion->state) {
        case ANNIHILATION_CASTER_PLAY_186:
            MsEffectSetMotion(caster->id, 186);
            motion->state++;
            break;
        case ANNIHILATION_CASTER_PLAY_187:
            if (MsEffectCheckMotion(caster->id) != 0) {
                MsEffectSetMotion(caster->id, 187);
                motion->timer = 0;
                motion->state++;
            }
            break;
        case ANNIHILATION_CASTER_HOLDS_187:
            if (motion->timer < 89) {
                break;
            }
            motion->state = ANNIHILATION_CASTER_PLAY_188;
            continue;
        case ANNIHILATION_CASTER_PLAY_188:
            MsEffectSetMotion(caster->id, 188);
            motion->state++;
            break;
        case ANNIHILATION_CASTER_WAIT_188:
            if (MsEffectCheckMotion(caster->id) != 0) {
                motion->state = ANNIHILATION_CASTER_PLAY_190;
                continue;
            }
            break;
        case ANNIHILATION_CASTER_PLAY_190:
            MsEffectSetMotion(caster->id, 190);
            motion->state++;
            break;
        case ANNIHILATION_CASTER_WAIT_190:
            if (MsEffectCheckMotion(caster->id) != 0) {
                ego_task_unlink(call->task);
                motion->state = ANNIHILATION_TASK_FINISHED;
            }
            break;
        }
        motion->timer++;
        break;
    }
}
