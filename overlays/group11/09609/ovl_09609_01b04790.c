#include "scene.h"
#include "ffx/chr_shade.h"
#include "vu0.h"

extern void reels_elem_ball_flight_task_with_se(P8Task *);

extern void reels_elem_fire_trail_init(SeededTrail *);
extern void reels_elem_ball_aura_start(TrailFlight *, s32);

#define REELS_ELEM_FLIGHT_TASK reels_elem_ball_flight_task_with_se
#include "../../reels_elem_throw_targets.inc.c"
