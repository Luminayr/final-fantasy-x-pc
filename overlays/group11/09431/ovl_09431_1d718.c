#include "total_annihilation.h"
#include "ovl_resident.h"

void total_annihilation_dual_laser_task(EgoTaskCall *call)
{
    DualLaser *w = call->context;
    EgoFloat4 point;
    EgoFloat4 unused; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */
    int i;

again:
    switch (w->state) {
    case ANNIHILATION_BURSTS_WAIT_LASERS:
        if (w->lasers[0].state > ANNIHILATION_LASER_WAIT && w->lasers[1].state > ANNIHILATION_LASER_WAIT) {
            w->state = ANNIHILATION_BURSTS_BEGIN;
        }
        break;

    case ANNIHILATION_BURSTS_BEGIN:
        w->index = 0;
        w->timer = g_laser_burst_delay_frames[0];
        w->state = ANNIHILATION_BURSTS_START;
        /* fallthrough */
    case ANNIHILATION_BURSTS_START:
        if (w->timer > 0) {
            break;
        }
        ego_vec_init(&w->chargePos[w->index], &g_scene_root);
        point.x = g_laser_burst_offset_x[w->index];
        point.y = 0.0f;
        point.z = 0.0f;
        point.w = 1.0f;
        sceVu0ApplyMatrix(&w->chargePos[w->index].v, w->mat.mA0, &point);

        ego_vec_init(&w->chargeScale[w->index], &g_scene_root);
        w->chargeScale[w->index].v.x = 1.0f;
        w->chargeScale[w->index].v.y = 1.0f;
        w->chargeScale[w->index].v.z = 1.0f;
        if (w->index >= 2) {
            w->chargeScale[w->index].v.w = 0.6f * 0.8f;
        } else {
            w->chargeScale[w->index].v.w = (frnd() * 0.3f + 0.0f) * 0.8f;
        }
        ego_std_mat_init(&w->chargeMat[w->index], &g_scene_root, &g_root_mat, &w->chargePos[w->index], &g_root_rot,
                         &w->chargeScale[w->index]);
        ego_part_init(&w->chargePart[w->index], &g_effect_root, &w->chargeMat[w->index], g_particle_cfg,
                      &g_particle_heap_mgr, ANNIHILATION_PARTICLE_BURST);
        point.x = w->chargeScale[w->index].v.w;
        ego_shake_start(w->shake, point.x * 3.0f, point.x * 8.0f, point.x * 12.0f, point.x * 20.0f, 25.0f, 0);
        if (w->index == 0) {
            ego_se_init(&w->se, &g_scene_root, &g_root_mat, &w->position, g_effect_oef2, ANNIHILATION_SE_LASERS);
            ego_se_start(&w->se, 0);
        }
        w->index++;
        if (w->index >= 3) {
            w->timer = 5;
            w->state++;
        } else {
            for (i = 0; i < w->targets->count; i++) {
                MsDamageSetMotion(w->targets->chrs[i].id, g_damage_motion_kinds[MsRnd() & 1], 1);
            }
            w->timer = g_laser_burst_delay_frames[w->index];
        }
        break;

    case ANNIHILATION_BURSTS_DAMAGE:
        if (w->timer <= 0) {
            for (i = 0; i < w->targets->count; i++) {
                MsSetDamage(g_caster_id, w->targets->chrs[i].id, 0);
            }
            w->state = ANNIHILATION_BURSTS_END;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case ANNIHILATION_BURSTS_END:
        i = ANNIHILATION_EFFECT_FINISHED;
        i &= w->lasers[0].state;
        i &= w->lasers[1].state;
        if (i) {
            ego_bone_mat_detach(&w->bone);
            ego_bone_mat_free(&w->bone);
            ego_ivec_detach(&w->turn);
            ego_ivec_free(&w->turn);
            ego_std_mat_detach(&w->mat);
            ego_std_mat_free(&w->mat);
            ego_vec_detach(&w->position);
            ego_vec_free(&w->position);
            ego_ivec_detach(&w->rotation);
            ego_ivec_free(&w->rotation);
            ego_task_unlink(call->task);
            ego_task_free(call->task);
            w->state = ANNIHILATION_EFFECT_FINISHED;
        }
        break;
    }
    w->timer--;
}
