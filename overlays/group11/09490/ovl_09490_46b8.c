/* Effect 09490 (Power Shot): from now on a ball starts in the hand of the caster (ovl_09490_30c8.c). */
#include "trail_scene.h"

void reels_attack_set_single_mode(void) {
    g_scene->bounce.mode = 1;
}
