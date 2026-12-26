#include "externs.h"
#include "p8_api.h"

extern void boss_hsv_death_hsv_shift_task(P8Task *);

void boss_hsv_death_hsv_shift_start(void)
{
    P8Task *task;
    g_scene_work->hsvFrames = 80;
    task = effect_task_alloc(boss_hsv_death_hsv_shift_task);
    task->group = 1;
    effect_task_enqueue(task);
}
