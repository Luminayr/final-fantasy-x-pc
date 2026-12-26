/* Effect 09559 (Delta Attack): the matrices of the characters from their direction, scale and position, and the step
 * that gives them to the character system. */
#include "scene_objects.h"

#include "ovl_resident.h"
void mtx_scale_3x3(void *, void *, float);

void scene_actor_build_matrix(SceneActor *actor) {
    u_long128 rotation[4];
    pppGetRotMatrixY(rotation, -actor->yaw - 0x4000);
    mtx_scale_3x3(actor->mtx.q, rotation, actor->scale);
    actor->mtx.q[3] = actor->position.quad;
}

void scene_actors_build_matrices(SceneActor *actor, int count) {
    while (count-- != 0) {
        scene_actor_build_matrix(actor);
        actor++;
    }
}

void scene_actors_apply_org_matrices(SceneActor *actor, int count) {
    while (count-- != 0) {
        if (actor->id != 0xFF) {
            scene_actor_build_matrix(actor);
            Ch_SetOrgMatrix(actor->handle, actor->mtx.f);
        }
        actor++;
    }
}
