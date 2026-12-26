#include "scene_objects.h"
#include "ovl_resident.h"

void scene_actor_set_visible(SceneActor *actor, int visible)
{
    if (actor->id != 255) {
        MsSetChrVisible(actor->id, visible);
    }
}
