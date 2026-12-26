#include "scene.h"
#include "passado_steps.h"

/* A step that goes on at once calls the function again; the compiler makes a jump of it. */
static inline void passado_volley_step(EgoTaskCall *call, EffectBatch *volley)
{
    s32 i, n;

    switch (volley->state) {
    case PASSADO_VOLLEY_START:
        volley->timer = 40;
        volley->state++;
        /* fallthrough */
    case PASSADO_VOLLEY_START_WAITS:
        if (volley->timer > 0) {
            break;
        }
        volley->count = 16;
        volley->timer = 0;
        volley->state++;
        passado_volley_step(call, volley);
        return;
    case PASSADO_VOLLEY_SHOTS:
        if (volley->timer > 0) {
            break;
        }
        n = volley->count % 5;
        if (volley->meshes[n].state == PASSADO_DONE && volley->secondary[n].state == PASSADO_DONE) {
            passado_needle_mesh_start(&volley->meshes[n], volley->source, &volley->origin);
            if (--volley->count != 0) {
                passado_needle_hit_start(&volley->secondary[n], volley->target, volley->targetChr, volley->rotation, 0);
                volley->timer = 6;
            } else {
                passado_needle_hit_start(&volley->secondary[n], volley->target, volley->targetChr, volley->rotation, 1);
                volley->state = PASSADO_VOLLEY_END;
                passado_volley_step(call, volley);
                return;
            }
        }
        break;
    case PASSADO_VOLLEY_END:
        n = volley->part.flags & 4;
        if (n != 0) {
            n = PASSADO_DONE;
            for (i = 0; i < 5; i++) {
                n &= volley->meshes[i].state & PASSADO_DONE;
            }
            if (n != 0) {
                ego_std_mat_detach(&volley->transform);
                ego_std_mat_free(&volley->transform);
                ego_vec_detach(&volley->origin);
                ego_vec_free(&volley->origin);
                ego_vec_detach(&volley->scale);
                ego_vec_free(&volley->scale);
                ego_task_unlink(call->task);
                volley->state = PASSADO_DONE;
            }
        }
        break;
    }
    volley->timer--;
}

void passado_volley_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */

    passado_volley_step(call, call->context);
}
