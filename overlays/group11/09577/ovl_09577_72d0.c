#include "anima_scene.h"
#include "ego_init.h"

extern EgoTaskTag g_precam_task_tag;
extern int g_camera_state;
extern void dark_anima_summon_camera_task(EgoTaskCall *);

void dark_anima_summon_camera_start(AnimaCameraTask *camera)
{
    ego_task_init(&camera->task, dark_anima_summon_camera_task, camera);
    ego_task_push_back(&g_precam_task_tag, &camera->task);
    camera->time = camera->stateTime = 0.0f;
    g_camera_state = 0;
}
