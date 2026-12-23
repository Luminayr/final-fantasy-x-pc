#include "scene_objects.h"

int MsEffectSetMotion(int, int);

/* The scenes use the number of frames as the result: MsEffectSetMotion leaves it in the register. */
EE_ONLY(void) HOST_ONLY(int) scene_actor_set_motion(SceneActor *p, int a)
{
    if (p->id != 255) {
        p->motion = a;
        p->counter = 0;
        p->motionResult = MsEffectSetMotion(p->id, a);
        HOST_ONLY(return p->motionResult;)
    }
    HOST_ONLY(return 0;)
}
