#include "scene_objects.h"
#include "ovl_resident.h"

/* Starts a motion; returns its last frame (the opening of the formation scene reads it). */
int scene_actor_set_motion(SceneActor *actor, int motion)
{
    if (actor->id != 255) {
        actor->motion = motion;
        actor->frame = 0;
        actor->endFrame = MsEffectSetMotion(actor->id, motion);
        return actor->endFrame;
    }
    /* The original has no value for the empty actor. */
    HOST_ONLY(return 0;)
}
