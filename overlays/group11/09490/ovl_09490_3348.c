#include "trail_scene.h"

void reels_attack_wait_done(EffectScript *script) {
    BounceGroup *group = &g_scene->bounce;

    if (group->count == group->completed) {
        group->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
