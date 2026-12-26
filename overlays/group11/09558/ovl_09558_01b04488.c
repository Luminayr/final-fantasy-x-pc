/* Effect 09558 (Passado): the hit of one needle, which ends with its particle. */
#include "scene.h"
#include "passado_steps.h"

static inline void passado_needle_hit_step(EgoTaskCall *call, SecondaryEffect *hit)
{
    switch (hit->state) {
    case PASSADO_HIT_START:
        hit->timer = 2;
        hit->state++;
        /* fallthrough */
    case PASSADO_HIT_START_WAITS:
        if (hit->timer > 0) {
            break;
        }
        hit->state = PASSADO_HIT_WAIT_PARTICLE;
        passado_needle_hit_step(call, hit);
        return;
    case PASSADO_HIT_WAIT_PARTICLE:
        if ((hit->part.flags & 4) != 0) {
            ego_std_mat_detach(&hit->transform);
            ego_std_mat_free(&hit->transform);
            ego_vec_detach(&hit->origin);
            ego_vec_free(&hit->origin);
            ego_vec_detach(&hit->scale);
            ego_vec_free(&hit->scale);
            ego_task_unlink(call->task);
            hit->state = PASSADO_DONE;
        }
        break;
    }
    hit->timer--;
}

void passado_needle_hit_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */

    passado_needle_hit_step(call, call->context);
}
