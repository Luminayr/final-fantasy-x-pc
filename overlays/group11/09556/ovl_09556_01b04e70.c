#include "razzia.h"
#include "externs.h"

extern void razzia_slash_ring_task(EgoTaskCall *);

void razzia_slash_ring_start(RazziaSlashRing *ring, EgoStdMat *parent)
{
    ego_task_init(&ring->task, razzia_slash_ring_task, ring);
    ego_task_push_back(&g_task_tag, &ring->task);

    ego_vec_init(&ring->position, &g_scene_root);
    ring->position.v.w = 1.0f;
    ring->position.v.x = 0.0f;
    ring->position.v.z = 0.0f;
    ring->position.v.y = -15.0f;

    ego_ivec_init(&ring->rotation, &g_scene_root);
    ring->rotation.v.x = 0;
    ring->rotation.v.y = 0;
    ring->rotation.v.z = 0;

    ego_vec_init(&ring->scale, &g_scene_root);
    ring->scale.v.x = 1.0f;
    ring->scale.v.y = 1.0f;
    ring->scale.v.z = 1.0f;
    ring->scale.v.w = 300.0f;

    ego_std_mat_init(&ring->transform, &g_scene_root, parent, &ring->position, &ring->rotation, &ring->scale);

    ring->state = RAZZIA_EFFECT_START;
}
