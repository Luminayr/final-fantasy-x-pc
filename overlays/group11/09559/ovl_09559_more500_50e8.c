#include "scene_objects.h"

void scene_actor_set_pos(SceneActor *actor, float x, float y, float z)
{
    actor->position.pos[0] = x;
    actor->position.pos[1] = y;
    actor->position.pos[2] = z;
    actor->position.pos[3] = 1.0f;
}
