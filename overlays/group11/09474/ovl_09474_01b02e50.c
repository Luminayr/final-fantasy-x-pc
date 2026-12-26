/* 09474, Yojimbo is summoned: starts and stops the task that draws the model of Yuna. The last of the four lights
 * starts black, and the fade has 100 frames. */
#include "yojimbo_scene.h"

extern void yojimbo_summon_draw_yuna_mdc_task(P8Task *);

void yojimbo_summon_yuna_mdc_start(void) {
    YojimboWork *work = g_scene;
    P8Task *task;
    work->lightPositions[3][0] = 0.0f;
    work->lightPositions[3][1] = 0.0f;
    work->lightPositions[3][2] = 0.0f;
    work->lightPositions[3][3] = 1.0f;
    work->lightColors[3][0] = 0.0f;
    work->lightColors[3][1] = 0.0f;
    work->lightColors[3][2] = 0.0f;
    work->lightColors[3][3] = 1.0f;
    work->yunaFadeFrames = 100;
    task = effect_task_alloc(yojimbo_summon_draw_yuna_mdc_task);
    effect_task_enqueue(task);
    work->yunaMdcTask = task;
}

void yojimbo_summon_yuna_mdc_stop(void) {
    YojimboWork *work = g_scene;
    if (work->yunaMdcTask != 0) {
        effect_task_free(work->yunaMdcTask);
        work->yunaMdcTask = 0;
    }
}
