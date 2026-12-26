#include "p6_pair.h"
#include "ego_init.h"
#include "externs.h"
#include "power_wave_steps.h"

extern void power_wave_parented_caster_task(EgoTaskCall *);

int power_wave_parented_caster_start(EgoPair9693 *pair, EgoPairActor *actor, int side, EgoVec *origin,
                                     EgoStdMat *parent)
{
    ego_task_init(&pair->common.task, power_wave_parented_caster_task, pair);
    ego_task_push_back(&g_task_tag, &pair->common.task);

    pair->parent = parent;
    pair->common.secondOrigin = origin;
    pair->common.side = side;
    pair->common.actor = actor;
    pair->common.state = POWER_WAVE_CASTER_PLAY_178;
    HOST_ONLY(return 0;)
}
