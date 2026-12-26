#include "scene.h"
#include "vu0.h"
#include "ovl_resident.h"
#include "externs.h"

extern void reels_attack_ball_flight_task_underwater(P8Task *);
extern void particle_fade_out_60f_tick(P8PObj *);

#define REELS_ATTACK_FLIGHT_TASK reels_attack_ball_flight_task_underwater
#include "../../reels_attack_throw_step.inc.c"

void reels_attack_wait_done(EffectScript *script)
{
    BounceGroup *group = &g_scene->bounce;
    if (group->count == group->completed) {
        group->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
