/* 09522: Jecht Bomber, task of the hit: the target shakes, is lifted, shakes again and falls back. */
#include "scene.h"
#include "ovl_resident.h"

static inline void jecht_bomber_hit_step(EgoTaskCall *call, HitEffect *w)
{
    switch (w->state) {
    case JECHT_BOMBER_HIT_SHAKE:
        w->state++;
        w->lowered = 1.0f;
        w->timer = 6;
        w->delay = 0;
        w->direction = 0;
        /* fallthrough */
    case JECHT_BOMBER_HIT_SHAKES:
        /* up and down by a twentieth of its height, every frame the other way */
        w->lowered += (float)(1 - (w->direction & 1) * 2) * 0.05f;
        if (++w->delay > 0) {
            w->delay = 0;
            w->direction++;
        }
        if (w->timer > 0) {
            break;
        }
        w->state = JECHT_BOMBER_HIT_LIFT;
        jecht_bomber_hit_step(call, w);
        return;

    case JECHT_BOMBER_HIT_LIFT:
        /* 25 frames for the lift and the second shake together */
        w->timer = 25;
        w->speed = 0.15f;
        w->state = JECHT_BOMBER_HIT_LIFTS;
        /* fallthrough */
    case JECHT_BOMBER_HIT_LIFTS:
        w->speed -= 0.02f;
        if (w->speed <= 0.0f) {
            w->state = JECHT_BOMBER_HIT_SHAKE_LIFTED;
            jecht_bomber_hit_step(call, w);
            return;
        }
        w->lowered -= w->speed;
        break;

    case JECHT_BOMBER_HIT_SHAKE_LIFTED:
        w->delay = 0;
        w->state = JECHT_BOMBER_HIT_SHAKES_LIFTED;
        w->direction = 0;
        /* fallthrough */
    case JECHT_BOMBER_HIT_SHAKES_LIFTED:
        w->lowered += (float)(1 - (w->direction & 1) * 2) * 0.03f;
        if (++w->delay > 0) {
            w->delay = 0;
            w->direction++;
        }
        if (w->timer > 0) {
            break;
        }
        w->state = JECHT_BOMBER_HIT_FALL;
        jecht_bomber_hit_step(call, w);
        return;

    case JECHT_BOMBER_HIT_FALL:
        w->reaction = JECHT_BOMBER_REACTION_DAMAGE;
        w->state = JECHT_BOMBER_HIT_FALLS;
        /* fallthrough */
    case JECHT_BOMBER_HIT_FALLS:
        w->lowered += 0.05f;
        if (w->lowered >= 1.0f) {
            w->lowered = 1.0f;
            w->state = JECHT_BOMBER_HIT_END;
            jecht_bomber_hit_step(call, w);
            return;
        }
        break;

    case JECHT_BOMBER_HIT_END:
        ego_task_unlink(call->task);
        w->state = JECHT_BOMBER_HIT_FINISHED;
        break;
    }

    switch (w->reaction) {
    case JECHT_BOMBER_REACTION_PLAY_24:
        MsEffectSetMotion(w->target->id, 24);
        w->reaction++;
        break;
    case JECHT_BOMBER_REACTION_PLAY_25:
        if (MsEffectCheckMotion(w->target->id) != 0) {
            MsEffectSetMotion(w->target->id, 25);
            w->reaction++;
        }
        break;
    case JECHT_BOMBER_REACTION_DAMAGE:
        MsSetDamage(g_caster_id, w->target->id, 0);
        w->reaction++;
        break;
    }

    w->timer--;
    w->origin.v.y = w->groundY - w->height * (1.0f - w->lowered);
}

void jecht_bomber_hit_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */

    jecht_bomber_hit_step(call, call->context);
}
