#include "razzia.h"
#include "externs.h"

extern void razzia_scene_task(EgoTaskCall *);

void razzia_scene_start(RazziaScene *scene)
{
    ego_task_init(&scene->task, razzia_scene_task, scene);
    ego_task_push_back(&g_task_tag, &scene->task);

    scene->frame = 0;
    scene->state = RAZZIA_SCENE_SETUP;
}
