#include "trail_scene.h"

void reels_status_wait_done(EffectScript *script) {
    TrailVolley *volley = &g_scene->volley;

    if (volley->count == volley->completed) {
        volley->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
