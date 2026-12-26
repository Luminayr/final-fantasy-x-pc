#include "effect.h"
#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"

void ronso_seed_cannon_shot_task(EgoTaskCall *call)
{
    EgoFloat4 unused[3]; /* DEBT(PADDING): 48 bytes of the stack, nothing uses them */
    Work09464 *work = call->context;
    EgoTrwGdHit *motion = &work->motion;

    work->elapsed += 1.0f / 30.0f;
    if (work->elapsed >= 3.0f) {
        work->phase = SEED_FADES;
    }

    switch (work->phase) {
    case SEED_FLIES:
        if (work->motion.arrived == 0) {
            break;
        }
        /* fallthrough */
    case SEED_HITS:
        ego_vec_init(&work->hitPosition, &g_scene_root);
        *(u_long128 *)&work->hitPosition.v = *(u_long128 *)&g_target_pos.v;
        ego_ivec_init(&work->hitRotation, &g_scene_root);
        work->hitRotation.v.x = g_caster_ang.base.v.x;
        work->hitRotation.v.y = g_caster_ang.base.v.y + 0x8000;
        work->hitRotation.v.z = g_caster_ang.base.v.z;
        ego_std_mat_init(&work->hitTransform, &g_scene_root, &g_root_mat, &work->hitPosition, &work->hitRotation,
                         &g_hit_effect_scale);
        ego_part_init(&work->hitEffect, &g_effect_root, &work->hitTransform, g_particle_cfg, &g_particle_heap_mgr, 0);
        TkSetVibrateStream(7, 1, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
        motion->base.v.x *= -0.2f;
        motion->base.v.z *= -0.2f;
        ego_se_init(&g_shot_ses[2], &g_scene_root, &g_target_mat, &g_root_pos, g_effect_oef2, 1);
        ego_se_start(&g_shot_ses[2], 0);
        MsSetDamage(g_caster_id, -5, 0);
        work->phase = SEED_FADES;
        break;
    case SEED_FADES:
        if (work->motion.bounceCount != 0) {
            work->mesh.alpha -= 0x10;
            if (work->mesh.alpha == 0) {
                ego_omd_detach_thunk(&work->mesh);
                ego_task_unlink(call->task);
            }
        }
        break;
    }
}
