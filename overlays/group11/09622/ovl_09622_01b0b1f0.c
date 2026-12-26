#include "p6_beam.h"
#include "externs.h"
#include "power_wave_steps.h"

void power_wave_caster_motion_task(EgoTaskCall *);

void power_wave_caster_motion_start(EgoPair9622 *pair, EgoPairActor *actor, int side, EgoVec *origin)
{
    ego_task_init(&pair->common.task, power_wave_caster_motion_task, pair);
    ego_task_push_back(&g_task_tag, &pair->common.task);

    pair->common.secondOrigin = origin;
    pair->common.side = side;
    pair->common.actor = actor;
    pair->common.state = POWER_WAVE_CASTER_PLAY_178;
}

#include "shared/power_wave_orb_decay_task.inc.c"
