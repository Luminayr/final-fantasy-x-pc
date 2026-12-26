#include "jecht_beam.h"
#include "ovl_resident.h"

extern int g_caster_id;

void jecht_beam_motion_task(EgoTaskCall *call)
{
    BeamMotion *motion = call->context;

    switch (motion->state) {
    case BEAM_MOTION_START:
        motion->timer = 10;
        motion->state++;
    case BEAM_MOTION_WAITS:
        if (motion->timer <= 0) {
            motion->state = BEAM_MOTION_PLAY;
            jecht_beam_motion_task(call);
            return;
        }
        break;
    case BEAM_MOTION_PLAY:
        if (MsGetMotionNum(g_caster_id) == 0x79) {
            MsEffectSetMotion(g_caster_id, 0x7A);
        } else {
            MsEffectSetMotion(g_caster_id, 0x8A);
        }
        motion->state++;
        break;
    case BEAM_MOTION_WAIT_END:
        if (MsEffectCheckMotion(g_caster_id)) {
            ego_task_unlink(call->task);
            motion->state = BEAM_MOTION_FINISHED;
        }
        break;
    }
    motion->timer--;
}
