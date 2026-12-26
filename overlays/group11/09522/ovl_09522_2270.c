/* 09522: Jecht Bomber, start of the hit. */
#include "scene.h"
#include "ovl_resident.h"

void jecht_bomber_hit_start(HitEffect *hit, EgoChr *target)
{
    ego_task_init(&hit->task, jecht_bomber_hit_task, hit);
    ego_task_push_back(&g_task_tag, &hit->task);
    ego_vec_init(&hit->origin, &g_scene_root);
    ego_chr_get_pos(target, &hit->origin.v);
    hit->groundY = hit->origin.v.y;
    hit->origin.v.w = 1.0f;
    ego_ivec_init(&hit->rotation, &g_scene_root);
    ego_chr_get_yaw16(target, &hit->rotation.v);
    ego_vec_init(&hit->scale, &g_scene_root);
    ego_chr_get_scale(target, &hit->scale.v);
    hit->scaleY = hit->scale.v.y;
    ego_std_mat_init(&hit->transform, &g_scene_root, &g_root_mat, &hit->origin, &hit->rotation, &hit->scale);
    ego_chr_set_org_mtx(target, &hit->transform);
    hit->height = MsGetChrBtlPosHeight(target->id);
    hit->target = target;
    hit->reaction = JECHT_BOMBER_REACTION_PLAY_24;
    hit->state = JECHT_BOMBER_HIT_SHAKE;
}
