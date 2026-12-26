#include "total_annihilation.h"
#include "ovl_resident.h"

void total_annihilation_damage_seq_start(DamageSequence *sequence, EgoTgts *targets)
{
    int unused;
    int i;
    float total;

    ego_task_init(&sequence->task, total_annihilation_damage_seq_task, sequence);
    ego_task_push_back(&g_task_tag, &sequence->task);

    sequence->pending = 0;
    for (i = 0; i < targets->count; i++) {
        EgoChr *target = &targets->chrs[i];

        sequence->weights[i] = MsGetDamageInfo(g_caster_id, target->id, &unused, &unused, &unused) - 2;
        sequence->pending += sequence->weights[i];
    }
    total = sequence->pending;
    for (i = 0; i < targets->count; i++) {
        sequence->probs[i] = (float)sequence->weights[i] / total;
    }
    sequence->targets = targets;
    sequence->state = ANNIHILATION_DAMAGE_SET_DELAY;
}
