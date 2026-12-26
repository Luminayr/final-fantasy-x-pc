#include "collapse_scene.h"

extern EgoTaskTag g_task_tag;

extern void geosgano_tidus_fall_task(EgoTaskCall *);

void geosgano_tidus_fall_start(TidusFall *fall)
{
    ego_task_init(&fall->task, geosgano_tidus_fall_task, fall);
    ego_task_push_back(&g_task_tag, &fall->task);
    fall->state = 0;
}
