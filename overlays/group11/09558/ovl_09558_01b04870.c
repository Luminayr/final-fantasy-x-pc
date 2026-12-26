/* Effect 09558 (Passado): the model of one needle, which fades out within a few frames. */
#include "scene.h"
#include "passado_steps.h"

static inline void passado_needle_mesh_step(EgoTaskCall *call, MeshEffect *needle)
{
    switch (needle->state) {
    case PASSADO_NEEDLE_START:
        needle->state++;
        /* fallthrough */
    case PASSADO_NEEDLE_FADES:
        needle->draw.alpha -= 0x10;
        if (needle->draw.alpha != 0) {
            break;
        }
        needle->state = PASSADO_NEEDLE_END;
        passado_needle_mesh_step(call, needle);
        return;
    case PASSADO_NEEDLE_END:
        ego_omd_detach(&needle->draw);
        ego_omd_free(&needle->draw);
        ego_std_mat_detach(&needle->transform);
        ego_std_mat_free(&needle->transform);
        ego_vec_detach(&needle->position);
        ego_vec_free(&needle->position);
        ego_vec_detach(&needle->scale);
        ego_vec_free(&needle->scale);
        ego_task_unlink(call->task);
        needle->state = PASSADO_DONE;
        break;
    }
    needle->timer--;
}

void passado_needle_mesh_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */

    passado_needle_mesh_step(call, call->context);
}
