#include "triumphant_grasp.h"
#include "triumphant_grasp_steps.h"
#include "ovl_resident.h"
#include "externs.h"

extern u8 g_ego_visit_mark;                   /* visit mark of this frame */

void triumphant_grasp_grab_task(EgoTaskCall *call) {
    EgoFloat4 position;
    GraspGrab *grab = call->context;

retry:
    switch (grab->state) {
        case GRASP_GRAB_START:
            grab->timer = 27;
            grab->state++;
            /* fallthrough */
        case GRASP_GRAB_START_WAITS:
            if (grab->timer <= 0) {
                grab->state = GRASP_GRAB_TAKE;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_GRAB_TAKE:
            ego_mov_mat_set_parent(&grab->matrix, &grab->hand->base, 0.25f);
            grab->rotation.v.x -= 0x1800;
            grab->timer = 282;
            grab->state++;
            /* fallthrough */
        case GRASP_GRAB_TAKE_WAITS:
            if (grab->timer <= 0) {
                grab->state = GRASP_GRAB_THROW;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_GRAB_THROW:
            ego_mov_mat_set_parent(&grab->matrix, &g_root_mat, 1.0f);
            ego_mov_mat_visit(&grab->matrix, g_ego_visit_mark);
            sceVu0CopyVector(&grab->throwStart, &grab->matrix.position);
            ego_chr_get_btl_pos(grab->target, &position);
            sceVu0SubVector(&grab->throwPath, &position, &grab->throwStart);
            grab->timer = 4;
            grab->progress = 0.0f;
            grab->state++;
            /* fallthrough */
        case GRASP_GRAB_THROW_MOVES:
            grab->progress += 0.2f;
            sceVu0ScaleVector(&position, &grab->throwPath, grab->progress);
            sceVu0AddVector(&grab->matrix.position, &grab->throwStart, &position);
            grab->matrix.position.w = 1.0f;
            if (grab->timer == 0) {
                MsEffectSetMotion(grab->target->id, 0x49);
            }
            if (grab->progress >= 1.0f) {
                sceVu0AddVector(&grab->matrix.position, &grab->throwStart, &grab->throwPath);
                grab->matrix.position.w = 1.0f;
                grab->state = GRASP_GRAB_LANDING;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
            break;
        case GRASP_GRAB_LANDING:
            ego_chr_clear_org_mtx(grab->target);

            ego_vec_init(&grab->hitPosition, &g_scene_root);
            sceVu0CopyVector(&grab->hitPosition.v, &grab->matrix.position);
            grab->hitPosition.v.y -= 0.2f;
            ego_vec_init(&grab->hitScale, &g_scene_root);
            grab->hitScale.v.x = 1.0f;
            grab->hitScale.v.y = 1.0f;
            grab->hitScale.v.z = 1.0f;
            grab->hitScale.v.w = 0.8f;
            ego_std_mat_init(&grab->hitTransform, &g_scene_root, &g_root_mat, &grab->hitPosition, &g_root_rot,
                             &grab->hitScale);
            ego_part_init(&grab->hit, &g_effect_root, &grab->hitTransform, g_particle_cfg, &g_particle_heap_mgr,
                          GRASP_PARTICLE_HIT);
            ego_se_init(&grab->sound, &g_scene_root, &g_root_mat, &grab->hitPosition, g_effect_oef2, GRASP_SE_HIT);
            ego_se_start(&grab->sound, 0);

            MsSetDamage(g_caster_id, g_target_ids[0], 2);
            MsEffectEndMotion(grab->target->id, 5);
            grab->state = GRASP_GRAB_END;
            break;
        case GRASP_GRAB_END:
            ego_task_unlink(call->task);
            grab->state = GRASP_GRAB_DONE;
            break;
    }
    grab->timer--;
}
