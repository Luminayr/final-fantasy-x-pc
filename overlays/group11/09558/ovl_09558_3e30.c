#include "scene.h"
#include "passado_steps.h"

void passado_mindy_anim_start(Animation *animation, EgoChr *source)
{
    ego_task_init(&animation->task, passado_mindy_anim_task, animation);
    ego_task_push_back(&g_task_tag, &animation->task);
    animation->source = source;
    animation->state = PASSADO_CASTER_MOTION_184;
}
