#include "total_annihilation.h"
#include "ovl_resident.h"

/* A step that goes on at once calls the function again; the compiler makes a jump of it. */
static inline void total_annihilation_damage_seq_step(EgoTaskCall *call, DamageSequence *w)
{
    switch (w->state) {
    case ANNIHILATION_DAMAGE_SET_DELAY:
        w->timer = 90;
        w->state = ANNIHILATION_DAMAGE_WAITS;
        /* fallthrough */
    case ANNIHILATION_DAMAGE_WAITS:
        if (w->timer <= 0) {
            w->state = ANNIHILATION_DAMAGE_BEGIN;
            total_annihilation_damage_seq_step(call, w);
            return;
        }
        break;

    case ANNIHILATION_DAMAGE_BEGIN:
        w->interval = 112 / w->pending;
        w->state = ANNIHILATION_DAMAGE_DEALS;
        w->timer = 0;
        /* fallthrough */
    case ANNIHILATION_DAMAGE_DEALS:
        if (w->timer <= 0) {
            int target;
            int i;
            float probability = frnd() - 0.99f;

            target = 0;
            while (target < w->targets->count - 1 && !(probability < w->probs[target])) {
                probability -= w->probs[target];
                target++;
            }
            MsSetDamage(g_caster_id, w->targets->chrs[target].id, 6);
            if (--w->pending <= 0) {
                w->state = ANNIHILATION_DAMAGE_END;
                total_annihilation_damage_seq_step(call, w);
                return;
            }
            w->weights[target]--;
            for (i = 0; i < w->targets->count; i++) {
                w->probs[i] = (float)w->weights[i] / w->pending;
            }
            w->timer = w->interval;
        }
        break;

    case ANNIHILATION_DAMAGE_END:
        ego_task_unlink(call->task);
        ego_task_free(call->task);
        w->state = ANNIHILATION_TASK_FINISHED;
        break;
    }
    w->timer--;
}

void total_annihilation_damage_seq_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */
    DamageSequence *w = call->context;

    total_annihilation_damage_seq_step(call, w);
}
