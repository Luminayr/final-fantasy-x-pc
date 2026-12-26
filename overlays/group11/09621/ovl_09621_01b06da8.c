#include "jecht_shot.h"
#include "ovl_resident.h"

extern EgoTaskTag g_task_tag;
extern int g_effect_id;                  /* key of the effect: character, kind and serial */

extern void MsEffectEndMotion(s32, s32);

/* Motions of a target: hit, knocked down, and the end with the damage. */
void jecht_shot_target_hit_task(EgoTaskCall *call)
{
    TargetHit *hit = call->context;

    switch (hit->state) {
    case JECHT_HIT_FIRST_PLAY_24:
        if (MsEffectCheckMotion(hit->target->id)) {
            MsEffectSetMotion(hit->target->id, 24);
            hit->state++;
        }
        break;
    case JECHT_HIT_SECOND:
        MsEffectSetMotion(hit->target->id, 64);
        hit->state++;
        break;
    case JECHT_HIT_SECOND_PLAY_24:
        if (MsEffectCheckMotion(hit->target->id)) {
            MsEffectSetMotion(hit->target->id, 24);
            hit->state++;
        }
        break;
    case JECHT_HIT_FIRST_PLAY_25:
    case JECHT_HIT_SECOND_PLAY_25:
        if (MsEffectCheckMotion(hit->target->id)) {
            MsEffectSetMotion(hit->target->id, 25);
            hit->state++;
        }
        break;
    case JECHT_HIT_DAMAGE:
        MsSetDamage(g_effect_id, hit->target->id, 2);
        MsDamageSetMotion(hit->target->id, 15, 1);
        hit->state++;
        /* fallthrough */
    case JECHT_HIT_WAIT_END:
        if (MsEffectCheckMotion(hit->target->id)) {
            MsEffectEndMotion(hit->target->id, 0);
            MsEffectEndMotion(hit->target->id, 5);
            ego_task_unlink(call->task);
            hit->state = JECHT_TASK_FINISHED;
        }
        break;
    }
    hit->timer--;
}

void jecht_shot_target_hit_start(TargetHit *hit, EgoChr *target)
{
    ego_task_init(&hit->task, jecht_shot_target_hit_task, hit);
    ego_task_push_back(&g_task_tag, &hit->task);
    MsEffectSetMotion(target->id, 64);
    hit->target = target;
    hit->state = JECHT_HIT_FIRST_PLAY_24;
}
