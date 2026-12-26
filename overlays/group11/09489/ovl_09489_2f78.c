/* Effect 09489 (Ultima Fury): the task of one blast. After 90 frames all targets take the damage; when the particle
 * has ended the blast is freed. */
#include "ultima_fury_blast.h"
#include "ultima_fury_steps.h"
#include "ovl_resident.h"

extern int g_caster_id;

void ultima_fury_blast_task(EgoTaskCall *call)
{
    UltimaFuryBlast *blast = call->context;
    int i;

    switch (blast->state) {
    case FURY_BLAST_WAIT_DAMAGE:
        if (blast->timer < 90) {
            break;
        }
        for (i = 0; i < blast->targets->count; i++) {
            MsSetDamage(g_caster_id, blast->targets->chrs[i].id, 0x20);
        }
        blast->state++;
        break;
    case FURY_BLAST_WAIT_PARTICLE:
        if (blast->part.flags & 4) {
            ego_vec_detach(&blast->position);
            ego_vec_free(&blast->position);
            ego_vec_detach(&blast->scale);
            ego_vec_free(&blast->scale);
            ego_std_mat_detach(&blast->transform);
            ego_std_mat_free(&blast->transform);
            ego_se_detach_thunk(&blast->se);
            ego_se_free_thunk(&blast->se);
            ego_task_unlink(call->task);
            blast->state = FURY_BLAST_FREE;
        }
        break;
    }
    blast->timer++;
}
