/* Effect 09558 (Passado): starts one volley: a particle in front of Mindy and room for five needles and their hits. */
#include "scene.h"
#include "passado_steps.h"

void passado_volley_start(EffectBatch *volley, EgoStdMat *source, EgoStdMat *target, EgoChr *targetChr, EgoIVec *rotation)
{
    s32 i;

    ego_task_init(&volley->task, passado_volley_task, volley);
    ego_task_push_back(&g_task_tag, &volley->task);

    ego_vec_init(&volley->origin, &g_scene_root);
    volley->origin.v.x = 0.0f;
    volley->origin.v.y = -4.5f;
    volley->origin.v.z = -3.2f;
    volley->origin.v.w = 1.0f;
    ego_vec_init(&volley->scale, &g_scene_root);
    volley->scale.v.x = 1.0f;
    volley->scale.v.y = 1.0f;
    volley->scale.v.z = 1.0f;
    volley->scale.v.w = 75.0f;
    ego_std_mat_init(&volley->transform, &g_scene_root, source, &volley->origin, &g_root_rot, &volley->scale);
    ego_part_init(&volley->part, &g_effect_root, &volley->transform, g_particle_cfg,
                  &g_particle_heap_mgr, PASSADO_PARTICLE_VOLLEY);

    for (i = 0; i < 5; i++) {
        volley->meshes[i].state = PASSADO_DONE;
        volley->secondary[i].state = PASSADO_DONE;
    }
    volley->rotation = rotation;
    volley->targetChr = targetChr;
    volley->target = target;
    volley->source = source;
    volley->state = PASSADO_VOLLEY_START;
}
