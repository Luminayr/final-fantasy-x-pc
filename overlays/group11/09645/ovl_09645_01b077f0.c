#include "anima_summon.h"
#include "anima_summon_steps.h"

extern EgoTaskTag g_task_tag;

extern void unused_anima_summon_scene_task(EgoTaskCall *);

void unused_anima_summon_scene_start(AnimaScene *scene)
{
    ego_task_init(&scene->task, unused_anima_summon_scene_task, scene);
    ego_task_push_back(&g_task_tag, &scene->task);
    scene->state = ANIMA_SCENE_START;
    scene->time = scene->phaseTime = 0.0f;
}
