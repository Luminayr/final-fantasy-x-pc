/* Effect 09437 (Blitz Ace): sets the particle to point 8 of the caster on its first tick; it does not follow. */
#include "common.h"
#include "scene.h"

void blitz_ace_track_caster_opt8_once(P8PObj *particle)
{
    effect_target_get_opt_pos(-1, 8, &particle->trans);
    particle->on_tick = 0;
}
