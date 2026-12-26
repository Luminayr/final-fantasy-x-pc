#include "razzia.h"
#include "p8_particle_setup.h"
#include "ovl_resident.h"
#include "externs.h"

extern void razzia_lance_trail_task(EgoTaskCall *);

void razzia_lance_trail_start(RazziaLanceTrail *trail, EgoStdMat *source, int end)
{
    ego_task_init(&trail->task, razzia_lance_trail_task, trail);
    ego_task_push_back(&g_task_tag, &trail->task);

    ego_vec_init(&trail->position, &g_scene_root);
    sceVu0CopyVector(&trail->position.v, &source->mA0[3]);

    ego_vec_init(&trail->scale, &g_scene_root);
    sceVu0CopyVector(&trail->scale.v, &source->n2->v);
    trail->scale.v.w *= 350.0f;

    ego_ivec_init(&trail->rotation, &g_scene_root);
    trail->rotation.v.x = source->n1->v.x + 0x8000;
    trail->rotation.v.y = source->n1->v.y;
    trail->rotation.v.z = source->n1->v.z;

    ego_std_mat_init(&trail->transform, &g_scene_root, &g_root_mat, &trail->position, &trail->rotation, &trail->scale);

    trail->source = source;
    trail->animation = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_DATA, RAZZIA_SPRITE_LANCE_TRAIL);
    trail->state = RAZZIA_TRAIL_WAITS;
    trail->timer = (1 - end) * 15;
}
