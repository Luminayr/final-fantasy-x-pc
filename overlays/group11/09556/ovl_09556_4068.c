#include "razzia.h"
#include "externs.h"

extern void razzia_sandy_anim_task(EgoTaskCall *);

void razzia_sandy_anim_start(RazziaMotion *motion, EgoChr *sandy)
{
    ego_task_init(&motion->task, razzia_sandy_anim_task, motion);
    ego_task_push_back(&g_task_tag, &motion->task);

    motion->character = sandy;
    motion->state = RAZZIA_MOTION_PLAY_B8;
}
