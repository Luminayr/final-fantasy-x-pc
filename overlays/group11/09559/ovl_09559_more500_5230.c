#include "scene_objects.h"

SceneActor *scene_actor_find_by_id(SceneActor *actor, int count, int id)
{
    while (count--) {
        if (actor->id == id) {
            return actor;
        }
        actor++;
    }
    return 0;
}
