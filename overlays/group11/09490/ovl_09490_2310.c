#include "trail_scene.h"

void reels_elem_wait_done(EffectScript *script) {
    TrailGroup *group = &g_scene->group;

    if (group->count == group->completed) {
        group->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
