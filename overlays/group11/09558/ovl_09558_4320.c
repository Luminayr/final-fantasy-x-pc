/* Effect 09558 (Passado): starts the glow in front of Mindy, where the needles come from. */
#include "scene.h"
#include "passado_steps.h"

void passado_muzzle_aura_start(AttachedEffect *aura, EgoStdMat *source)
{
    ego_task_init(&aura->task, passado_muzzle_aura_task, aura);
    ego_task_push_back(&g_task_tag, &aura->task);

    ego_vec_init(&aura->origin, &g_scene_root);
    aura->origin.v.x = 0.0f;
    aura->origin.v.y = -4.5f;
    aura->origin.v.z = -1.5f;
    aura->origin.v.w = 1.0f;
    ego_vec_init(&aura->scale, &g_scene_root);
    aura->scale.v.x = 1.0f;
    aura->scale.v.y = 1.0f;
    aura->scale.v.z = 1.0f;
    aura->scale.v.w = 120.0f;
    ego_std_mat_init(&aura->transform, &g_scene_root, source, &aura->origin, &g_root_rot, &aura->scale);
    ego_part_init(&aura->part, &g_effect_root, &aura->transform, g_particle_cfg,
                  &g_particle_heap_mgr, PASSADO_PARTICLE_AURA);
    aura->state = PASSADO_AURA_HOLDS;
}
