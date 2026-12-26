#include "externs.h"
#include "ego_init.h"

/* Task and clocks at the end of Scene in update_ribbon_battle_scene.inc.c. */
typedef struct {
    u8 objects[0x2A00];
    EgoTask task;
    u32 state;
    float elapsed;
    float phaseTime;
} AnimaScenePrefix;


void anima_summon_scene_task(EgoTaskCall *);

void anima_summon_scene_start(AnimaScenePrefix *scene)
{
    ego_task_init(&scene->task, anima_summon_scene_task, scene);
    ego_task_push_back(&g_task_tag, &scene->task);

    scene->state = 0;
    scene->elapsed = scene->phaseTime = 0.0f;
}
