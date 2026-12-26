#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "externs.h"

extern void triumphant_grasp_scale_task(EgoTaskCall *);

void triumphant_grasp_scale_start(GraspScale *scaling, EgoStdMat *parent, EgoVec *position) {
    ego_task_init(&scaling->task, triumphant_grasp_scale_task, scaling);
    ego_task_push_back(&g_task_tag, &scaling->task);

    ego_vec_init(&scaling->scale, &g_scene_root);
    scaling->scale.v.x = 1.0f;
    scaling->scale.v.y = 1.0f;
    scaling->scale.v.z = 1.0f;
    scaling->scale.v.w = 0.0f;
    ego_std_mat_init(&scaling->transform, &g_scene_root, parent, position, &g_root_rot, &scaling->scale);
    ego_part_init(&scaling->particle, &g_effect_root, &scaling->transform, g_particle_cfg, &g_particle_heap_mgr,
                  GRASP_PARTICLE_GROW);

    scaling->minSize = 0.0f;
    scaling->w1C = 0;
    scaling->state = GRASP_SCALE_START;
}
