/* Effect 09558 (Passado): one needle hits, at a random place on the target that depends on its width. Particle,
 * damage and vibration start together. */
#include "ffx/oef2.h"
#include "scene.h"
#include "passado_steps.h"
#include "ovl_resident.h"

/* `last` marks the last needle; it is not used. */
void passado_needle_hit_start(SecondaryEffect *hit, EgoStdMat *target, EgoChr *targetChr, EgoIVec *rotation, s32 last)
{
    EgoFloat4 offset;
    float width;

    width = MsGetChrWidth(g_target_ids);
    if (width > 20.0f) {
        width = 20.0f;
    }
    width *= 0.1f;

    ego_task_init(&hit->task, passado_needle_hit_task, hit);
    ego_task_push_back(&g_task_tag, &hit->task);

    ego_vec_init(&hit->origin, &g_scene_root);
    ego_chr_get_optpos17(targetChr, &hit->origin.v);
    offset.x = width * ((frnd() - 0.99f) * 14.0f + -7.0f);
    offset.y = width * ((frnd() - 0.99f) * 14.0f + -7.0f);
    offset.z = width * ((frnd() - 0.99f) * 5.0f + 4.0f);
    offset.w = 0.0f;
    sceVu0ApplyMatrix(&offset, target->mE0, &offset);
    sceVu0AddVector(&hit->origin.v, &hit->origin.v, &offset);
    hit->origin.v.w = 1.0f;
    ego_vec_init(&hit->scale, &g_scene_root);
    hit->scale.v.x = 1.0f;
    hit->scale.v.y = 1.0f;
    hit->scale.v.z = 1.0f;
    hit->scale.v.w = (frnd() - 0.99f) + 0.5f;
    ego_std_mat_init(&hit->transform, &g_scene_root, &g_root_mat, &hit->origin, rotation, &hit->scale);
    ego_part_init(&hit->part, &g_effect_root, &hit->transform, g_particle_cfg,
                  &g_particle_heap_mgr, PASSADO_PARTICLE_HIT);

    MsSetDamage(g_caster_id, g_target_ids, 0);
    TkSetVibrateStream(7, 1, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
    hit->target = target;
    hit->state = PASSADO_HIT_START;
}
