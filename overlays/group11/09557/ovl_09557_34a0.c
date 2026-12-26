/* Effect 09557 (Camisade): the hit. After 3 frames the particle starts, the target takes the damage and the pad
 * vibrates. */
#include "camisade.h"
#include "camisade_steps.h"
#include "ovl_resident.h"

void camisade_impact_hit_task(EgoTaskCall *call)
{
    EgoFloat4 unused; /* DEBT(PADDING): never used; stack space of the original */
    Burst *burst = call->context;

loop:
    switch (burst->state) {
    case CAMISADE_BURST_START:
        burst->timer = 3;
        burst->state++;
        break;
    case CAMISADE_BURST_WAIT_START:
        if (burst->timer <= 0) {
            ego_part_init(&burst->part, &g_effect_root, &burst->mat, g_particle_cfg,
                          &g_particle_heap_mgr, CAMISADE_PARTICLE_HIT);
            MsSetDamage(g_caster_id, g_target_ids, 0);
            TkSetVibrateStream(7, 2, op_oef2_a_get(g_effect_oef2, OEF2_TABLE_VIBRATIONS, 0));
            burst->state++;
        }
        break;
    case CAMISADE_BURST_WAIT_PARTICLE:
        if (burst->part.flags & 4) {
            burst->state = CAMISADE_BURST_END;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case CAMISADE_BURST_END:
        ego_task_unlink(call->task);
        burst->state = CAMISADE_BURST_DONE;
        break;
    }
    burst->timer--;
}
