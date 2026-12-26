#include "scene.h"
#include "vu0.h"

#include "ovl_resident.h"
extern void reels_attack_ball_flight_task_with_return(P8Task *);
extern void particle_fade_out_60f_tick(P8PObj *);

#define REELS_ATTACK_FLIGHT_TASK reels_attack_ball_flight_task_with_return
#include "../../reels_attack_throw_step.inc.c"
