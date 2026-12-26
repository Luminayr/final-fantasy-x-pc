#include "scene.h"
#include "ffx/chr_shade.h"
#include "vu0.h"

extern void reels_status_ball_flight_task_with_se(P8Task *);

extern void reels_status_ball_aura_start(TrailFlight *, s32);

#define REELS_STATUS_FLIGHT_TASK reels_status_ball_flight_task_with_se
#include "../../reels_status_throw_targets.inc.c"
