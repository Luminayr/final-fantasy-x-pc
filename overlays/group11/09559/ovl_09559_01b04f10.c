/* Effect 09559 (Delta Attack): shows or hides a list of characters. */
#include "scene_objects.h"
#include "ovl_resident.h"

void scene_actors_set_visible(SceneActor *actor, int count, int visible) {
    while (count-- != 0) {
        if (actor->id != 0xFF) {
            MsSetChrVisible(actor->id, visible);
        }
        actor++;
    }
}
