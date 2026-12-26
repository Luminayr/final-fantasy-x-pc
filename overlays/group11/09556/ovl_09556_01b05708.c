#include "razzia.h"
#include "externs.h"

extern void razzia_target_hit_task(EgoTaskCall *);

void razzia_target_hit_start(RazziaTargetHit *hit, EgoChr *target, EgoChr *sandy, int targetFlying)
{
    ego_task_init(&hit->task, razzia_target_hit_task, hit);
    ego_task_push_back(&g_task_tag, &hit->task);

    ego_vec_init(&hit->position, &g_scene_root);
    ego_chr_get_optpos17_grounded(target, &hit->position.v, targetFlying == 0);
    hit->position.v.w = 1.0f;
    hit->position.v.y -= 0.2f;

    ego_ivec_init(&hit->rotation, &g_scene_root);
    ego_chr_get_yaw16(sandy, &hit->rotation.v);

    ego_vec_init(&hit->scale, &g_scene_root);
    ego_chr_get_clamped_width(target, &hit->scale.v, 10.0f, 18.0f);
    hit->scale.v.w *= 0.08400001f;

    ego_std_mat_init(&hit->transform, &g_scene_root, &g_root_mat, &hit->position, &hit->rotation, &hit->scale);

    ego_vec_init(&hit->groundPosition, &g_scene_root);
    ego_chr_get_optpos17_grounded(target, &hit->groundPosition.v, 1);
    hit->groundPosition.v.w = 1.0f;
    hit->groundPosition.v.y -= 0.2f;

    ego_vec_init(&hit->groundScale, &g_scene_root);
    ego_chr_get_clamped_width(target, &hit->groundScale.v, 10.0f, 18.0f);
    hit->groundScale.v.w *= 0.08400001f;

    ego_std_mat_init(&hit->groundTransform, &g_scene_root, &g_root_mat, &hit->groundPosition, &hit->rotation,
                     &hit->groundScale);

    hit->state = RAZZIA_EFFECT_START;
    hit->targetFlying = targetFlying;
}
