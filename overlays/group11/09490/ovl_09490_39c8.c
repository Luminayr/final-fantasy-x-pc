#include "trail_scene.h"

void reels_aurochs_wait_done(EffectScript *script) {
    TrailBurst *burst = &g_scene->burst;

    if (burst->count == burst->completed) {
        burst->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
