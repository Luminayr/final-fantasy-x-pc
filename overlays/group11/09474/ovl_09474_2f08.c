/* 09474, Yojimbo is summoned: the task that goes on dropping petals, its start and its end. */
#include "vector_ops.h"
#include "yojimbo_scene.h"

#include "../../yojimbo_petals_loop_task.inc.c"

void yojimbo_summon_petals_loop_start(void)
{
    YojimboWork *work = g_scene;
    P8Task *task;

    work->petalsFrames = 1;
    task = effect_task_alloc(yojimbo_summon_petals_loop_task);
    task->group = 1;
    effect_task_enqueue(task);
    work->petalsTask = task;
}

void yojimbo_summon_petals_loop_stop(void)
{
    YojimboWork *work = g_scene;

    if (work->petalsTask != 0) {
        effect_task_free(work->petalsTask);
        work->petalsTask = 0;
    }
}
