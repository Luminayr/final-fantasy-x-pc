/* Effect 09558 (Passado): starts the model of one needle in front of Mindy. */
#include "ffx/oef2.h"
#include "scene.h"
#include "passado_steps.h"
#include "ovl_resident.h"

void passado_needle_mesh_start(MeshEffect *needle, EgoStdMat *parent, EgoVec *origin)
{
    ego_task_init(&needle->task, passado_needle_mesh_task, needle);
    ego_task_push_back(&g_task_tag, &needle->task);

    ego_vec_init(&needle->position, &g_scene_root);
    needle->position.v.x = origin->v.x;
    needle->position.v.y = -0.5f;
    needle->position.v.z = origin->v.z;
    needle->position.v.w = 1.0f;
    ego_vec_init(&needle->scale, &g_scene_root);
    needle->scale.v.x = 1.0f;
    needle->scale.v.y = 1.0f;
    needle->scale.v.z = 1.0f;
    needle->scale.v.w = 0.049999997f;
    ego_std_mat_init(&needle->transform, &g_scene_root, parent, &needle->position, &g_root_rot, &needle->scale);
    ego_omd_init(&needle->draw, &g_effect_root, &needle->transform,
                 op_oef2_a_get(g_effect_oef2, OEF2_TABLE_MODELS, PASSADO_MODEL_NEEDLE));
    needle->state = PASSADO_NEEDLE_START;
    needle->draw.alpha = 0x40;
}
