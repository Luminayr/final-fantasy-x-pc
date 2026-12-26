/* Effect 09557 (Camisade): a velocity in the tree of the Ego runtime that bounces off the ground. */
#include "camisade.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern void EgoNode_visit_thunk(EgoIter *);
extern void ego_vec3_scale(void *, void *, float);

/* Adds the velocity to the position in its parent. Below the ground (y points down) the position is thrown back. */
void EgoVecGdHit_visit(register EgoIter *iter)
{
    float position[4];
    float rest[4];
    EgoVecGdHit *velocity;
    EgoVec *target;
    float part;
    float factor;

    EgoNode_visit_thunk(iter);
    if (!((u8)(iter->done & 1))) {
        return;
    }
    velocity = (EgoVecGdHit *)iter->cur;
    target = (EgoVec *)velocity->base.node.parent;
    sceVu0AddVector(position, &target->v, &velocity->base.v);
    if (position[1] > velocity->ground) {
        position[1] = position[1] - velocity->ground;
        part = position[1] / velocity->base.v.y;
        ego_vec3_scale(rest, &velocity->base.v, part);
        vu0_vec3_sub(position, &velocity->base.v, rest);
        factor = -velocity->bounce;
        velocity->base.v.y = rest[1] * factor;
        position[1] = velocity->ground + rest[1] * factor;
        factor = velocity->friction;
        velocity->base.v.x = rest[0] * factor;
        velocity->base.v.z = rest[2] * factor;
        position[0] = position[0] + (target->v.x + rest[0] * factor);
        position[2] = position[2] + (target->v.z + rest[2] * factor);
    }
    sceVu0CopyVector(&target->v, position);
}
