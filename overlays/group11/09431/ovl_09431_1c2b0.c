#include "total_annihilation.h"
#include "ovl_resident.h"

void total_annihilation_barrage_task(EgoTaskCall *call)
{
    EgoFloat4 point;
    Barrage *w = call->context;
    int i;
    int target;
    int rnd;
    int byDamage;
    int side;

again:
    switch (w->state) {
    case ANNIHILATION_SALVO_WAIT:
        if (w->wait > 0) {
            break;
        }
        ego_se_init(&w->se, &g_scene_root, &g_root_mat, &g_root_pos, g_effect_oef2, ANNIHILATION_SE_MISSILES);
        w->se.flags |= 6;
        ego_se_start(&w->se, 0);
        w->state = ANNIHILATION_SALVO_BEGIN;
        goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */

    case ANNIHILATION_SALVO_BEGIN:
        w->remaining = 112;
        w->state = ANNIHILATION_SALVO_FIRES;
        w->wait = 0;
        /* fallthrough */
    case ANNIHILATION_SALVO_FIRES:
        if (w->wait > 0) {
            break;
        }
        i = w->sequence % 16;
        if (w->missiles[i].state != ANNIHILATION_EFFECT_FINISHED) {
            break;
        }
        side = i & 1;
        rnd = MsRnd();
        byDamage = w->pending > 0;
        if (byDamage) {
            float probability = frnd() - 0.99f;

            target = 0;
            while (target < w->targets->count - 1 && !(probability < w->probs[target])) {
                probability -= w->probs[target];
                target++;
            }
            w->pending--;
        } else {
            target = rnd % w->targets->count;
        }
        sceVu0CopyVector(&point, &w->position);
        sceVu0ApplyMatrix(&point, w->mat.mA0, &point);
        total_annihilation_missile_start(&w->missiles[i], (frnd() + 0.2f) - 0.99f, &point, &w->rotation, rnd & 0x3FFF,
                                         side * 2 - 1, &w->targets->chrs[target], &w->mat, w->shake);
        w->sequence++;
        if (w->remaining <= 0) {
            w->state = ANNIHILATION_SALVO_END;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        if (byDamage) {
            w->weights[target]--;
            for (i = 0; i < w->targets->count; i++) {
                w->probs[i] = (float)w->weights[i] / w->pending;
            }
        }
        w->wait = MsRnd() % 8 + 4;
        break;

    case ANNIHILATION_SALVO_END:
        side = ANNIHILATION_EFFECT_FINISHED;
        for (i = 0; i < 16; i++) {
            int free = side & ANNIHILATION_EFFECT_FINISHED;

            side = free & w->missiles[i].state;
        }
        if (side) {
            ego_bone_pos_detach(&w->bonePos);
            ego_bone_pos_free(&w->bonePos);
            ego_ivec_detach(&w->rotation);
            ego_ivec_free(&w->rotation);
            ego_std_mat_detach(&w->mat);
            ego_std_mat_free(&w->mat);
            ego_task_unlink(call->task);
            ego_task_free(call->task);
            w->state = ANNIHILATION_TASK_FINISHED;
        }
        break;
    }
    w->wait--;
    w->remaining--;
}
