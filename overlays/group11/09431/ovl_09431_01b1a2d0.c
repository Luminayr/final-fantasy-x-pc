#include "total_annihilation.h"

void total_annihilation_caster_motion_task(EgoTaskCall *call);

void total_annihilation_caster_motion_start(CasterMotion *motion, EgoChr *caster)
{
    void *message[4];

    message[0] = motion;
    message[1] = total_annihilation_caster_motion_task;
    message[2] = motion;
    EgoTask_init(message);
    message[0] = &g_task_tag;
    message[1] = motion;
    EgoTaskTag_push_back(message);
    motion->caster = caster;
    motion->unused30 = 0;
    motion->state = 0;
}
