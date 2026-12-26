/* Effect 09437 (Blitz Ace): sets the particle to point 6 of the ball on its first tick; it does not follow. */
#include "common.h"

#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

void blitz_ace_track_ball_opt6_once(P8PObj *particle)
{
    effect_target_get_opt_pos(1, 6, &particle->trans);
    particle->on_tick = 0;
}
