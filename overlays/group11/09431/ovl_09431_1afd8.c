#include "total_annihilation.h"

void total_annihilation_bolt_volley_start(BoltVolley *volley, EgoChr *caster, EgoTgts *targets, EgoVec *position)
{
    int i;

    ego_task_init(&volley->task, total_annihilation_bolt_volley_task, volley);
    ego_task_push_back(&g_task_tag, &volley->task);

    ego_ivec_init(&volley->rotation, &g_scene_root);
    ego_chr_get_yaw16(caster, &volley->rotation.v);
    ego_std_mat_init(&volley->mat, &g_scene_root, &g_root_mat, position, &volley->rotation, &g_ego_unit_scale);
    for (i = 0; i < 2; i++) {
        ego_vec_init(&volley->sidePos[i], &g_scene_root);
        volley->sidePos[i].v.x = g_bolt_side_offset_x[i];
        volley->sidePos[i].v.y = -33.0f;
        volley->sidePos[i].v.z = 0.0f;
        volley->sidePos[i].v.w = 1.0f;
        ego_ivec_init(&volley->sideRot[i], &g_scene_root);
        volley->sideRot[i].v.x = -0x700;
        volley->sideRot[i].v.y = 0;
        volley->sideRot[i].v.z = g_bolt_side_roll[i];
        ego_vec_init(&volley->sideScale[i], &g_scene_root);
        volley->sideScale[i].v.x = 1.0f;
        volley->sideScale[i].v.y = 1.0f;
        volley->sideScale[i].v.z = 1.0f;
        volley->sideScale[i].v.w = 0.22f;
        ego_std_mat_init(&volley->sideMat[i], &g_scene_root, &volley->mat, &volley->sidePos[i], &volley->sideRot[i],
                         &volley->sideScale[i]);
        ego_part_init(&volley->sidePart[i], &g_effect_root, &volley->sideMat[i], g_particle_cfg, &g_particle_heap_mgr,
                      ANNIHILATION_PARTICLE_BOLT_START);
    }
    for (i = 0; i < 8; i++) {
        volley->bolts[i].state = ANNIHILATION_EFFECT_FINISHED;
    }
    volley->targets = targets;
    volley->caster = caster;
    volley->wait = 20;
    volley->sequence = 0;
    volley->state = ANNIHILATION_SALVO_WAIT;
}
