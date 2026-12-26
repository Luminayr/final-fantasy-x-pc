#include "razzia.h"
#include "externs.h"

void razzia_slash_ring_task(EgoTaskCall *call)
{
    RazziaSlashRing *ring = call->context;
    EgoFloat4 color; /* DEBT(PADDING): 16 bytes of the stack, nothing uses them */

retry:
    switch (ring->state) {
    case RAZZIA_EFFECT_START:
        ring->timer = 8;
        ring->state++;
        /* fallthrough */
    case RAZZIA_EFFECT_WAITS:
        if (ring->timer <= 0) {
            ego_part_init(&ring->particle, &g_effect_root, &ring->transform, g_particle_cfg, &g_particle_heap_mgr,
                          RAZZIA_PARTICLE_RING);
            ring->state++;
        }
        break;
    case RAZZIA_EFFECT_RUNS:
        if (ring->particle.flags & 4) {
            ring->state = RAZZIA_EFFECT_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case RAZZIA_EFFECT_END:
        ego_task_unlink(call->task);
        ring->state = RAZZIA_EFFECT_FINISHED;
        break;
    }

    ring->timer--;
}
