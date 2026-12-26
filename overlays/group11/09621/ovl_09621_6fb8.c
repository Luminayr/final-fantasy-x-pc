#include "jecht_shot.h"
#include "vu0.h"
#include "ovl_resident.h"

extern void MsEffectEndMotion(s32, s32);

/* Task for the motions of the caster, who jumps, kicks the meteor and lands at the start again. */
void jecht_shot_caster_motion_task(EgoTaskCall *call)
{
    EgoFloat4 v;
    CasterMotion *motion = call->context;

again:
    switch (motion->state) {
    case JECHT_CASTER_WAIT:
        sceVu0CopyVector(&motion->start, &motion->frame->n0->v);
        motion->timer = 30;
        motion->state++;
        /* fallthrough */
    case JECHT_CASTER_PLAY_E2:
        if (motion->timer <= 0) {
            MsEffectSetMotion(motion->actor->id, 0xE2);
            motion->state++;
        }
        break;
    case JECHT_CASTER_WAIT_E2:
        if (MsEffectCheckMotion(motion->actor->id)) {
            motion->state = JECHT_CASTER_PLAY_E3;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CASTER_PLAY_E3:
        MsEffectSetMotion(motion->actor->id, 0xE3);
        motion->timer = 130;
        motion->state++;
        break;
    case JECHT_CASTER_PLAY_E4:
        if (motion->timer <= 0) {
            MsEffectSetMotion(motion->actor->id, 0xE4);
            motion->state++;
        }
        break;
    case JECHT_CASTER_WAIT_E4:
        if (MsEffectCheckMotion(motion->actor->id)) {
            ego_chr_set_hide(motion->actor, 1);
            motion->state = JECHT_CASTER_HIDDEN;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CASTER_HIDDEN:
        motion->timer = 75;
        motion->state++;
        /* fallthrough */
    case JECHT_CASTER_PLAY_E5:
        if (motion->timer <= 0) {
            motion->frame->n0->v.y += 42.5f;
            ego_chr_set_hide(motion->actor, 0);
            MsEffectSetMotion(motion->actor->id, 0xE5);
            motion->angle = 0x10000;
            motion->turn = -0xE00;
            motion->startAngle = motion->frame->n1->v.y;
            motion->forward = 2000.0f;
            motion->up = 1000.0f;
            motion->timer = 40;
            motion->state++;
        }
        break;
    case JECHT_CASTER_E5_FLIES:
        if (motion->timer <= 0) {
            motion->angle += motion->turn;
            motion->turn *= 0.95f;
            v.x = 0.0f;
            v.y = motion->up;
            v.z = motion->forward;
            v.w = 0.0f;
            sceVu0ApplyMatrix(&v, motion->frame->mA0, &v);
            sceVu0AddVector(&motion->frame->n0->v, &motion->frame->n0->v, &v);
            motion->forward *= 0.7f;
            motion->up *= 0.7f;
            if (motion->angle <= 0) {
                motion->timer = 40;
                motion->turn = 40;
                motion->angle = 0;
                motion->frame->n1->v.y = motion->startAngle;
                motion->state++;
            }
        }
        break;
    case JECHT_CASTER_E5_TURNS:
        motion->angle += 0x30000 / motion->turn;
        motion->frame->n1->v.y = motion->startAngle + motion->angle;
        if (motion->timer <= 0) {
            motion->state++;
        }
        break;
    case JECHT_CASTER_WAIT_E5:
        if (MsEffectCheckMotion(motion->actor->id)) {
            ego_chr_set_hide(motion->actor, 1);
            motion->state = JECHT_CASTER_RETURN;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case JECHT_CASTER_RETURN:
        sceVu0CopyVector(&motion->frame->n0->v, &motion->start);
        motion->timer = 260;
        motion->state++;
        break;
    case JECHT_CASTER_PLAY_E6:
        if (motion->timer <= 0) {
            MsEffectSetMotion(motion->actor->id, 0xE6);
            motion->state++;
        }
        break;
    case JECHT_CASTER_WAIT_E6:
        if (MsEffectCheckMotion(motion->actor->id)) {
            ego_chr_clear_org_mtx(motion->actor);
            MsEffectEndMotion(motion->actor->id, 0);
            ego_task_unlink(call->task);
            motion->state = JECHT_TASK_FINISHED;
        }
        break;
    }
    motion->timer--;
}
