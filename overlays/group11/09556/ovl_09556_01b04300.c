#include "razzia.h"
#include "externs.h"

extern void razzia_lance_aura_task(EgoTaskCall *);

/* `end` is 0 or 1, the end of the lance. */
void razzia_lance_aura_start(RazziaLanceAura *aura, EgoStdMat *parent, int end)
{
    ego_task_init(&aura->task, razzia_lance_aura_task, aura);
    ego_task_push_back(&g_task_tag, &aura->task);

    ego_vec_init(&aura->position, &g_scene_root);
    aura->position.v.w = 1.0f;
    aura->position.v.x = 0.0f;
    aura->position.v.y = 0.0f;
    aura->position.v.z = 0.0f;

    ego_ivec_init(&aura->rotation, &g_scene_root);
    aura->rotation.v.x = 0;
    aura->rotation.v.y = 0;
    aura->rotation.v.z = 0x4000;

    ego_vec_init(&aura->scale, &g_scene_root);
    aura->scale.v.x = 1.0f;
    aura->scale.v.y = 1.0f;
    aura->scale.v.z = 1.0f - end * 2.0f;
    aura->scale.v.w = 0.2f;

    ego_std_mat_init(&aura->transform, &g_scene_root, parent, &aura->position, &aura->rotation, &aura->scale);

    aura->state = RAZZIA_EFFECT_START;
    aura->delay = (1 - end) * 10;
}
