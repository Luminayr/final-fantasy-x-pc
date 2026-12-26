#include "scene_objects.h"
#include "ovl_resident.h"

void scene_actor_set_draw_situation(SceneActor *actor, int situation)
{
    Ch_DrawSetSituation(actor->handle, situation);
}
