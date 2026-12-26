#include "razzia.h"
#include "externs.h"

void razzia_slash_arc_task(EgoTaskCall *call)
{
    RazziaSlashArc *slash = call->context;
    EgoFloat4 color;

retry:
    switch (slash->state) {
    case RAZZIA_EFFECT_START:
        slash->state = RAZZIA_EFFECT_WAITS;
        /* fallthrough */
    case RAZZIA_EFFECT_WAITS:
        if (slash->timer <= 0) {
            if (slash->targetFlying != 0) {
                ego_part_init(&slash->arc, &g_effect_root, &slash->span.base, g_particle_cfg, &g_particle_heap_mgr,
                              RAZZIA_PARTICLE_ARC_FLYING);
                ego_part_init(&slash->groundArc, &g_effect_root, &slash->groundSpan.base, g_particle_cfg,
                              &g_particle_heap_mgr, RAZZIA_PARTICLE_GROUND_ARC);
                ego_part_set_delay(&slash->groundArc, 1);

                color.w = 1.0f - slash->height / -30.0f;
                if (color.w < 0.0f) {
                    color.w = 0.0f;
                }
                slash->groundArc.particle.scale[3] = color.w * 4096.0f;
            } else {
                ego_part_init(&slash->arc, &g_effect_root, &slash->span.base, g_particle_cfg, &g_particle_heap_mgr,
                              RAZZIA_PARTICLE_ARC);
            }
            slash->state++;
            slash->timer = slash->delay + 30;
        }
        break;
    case RAZZIA_EFFECT_RUNS:
        if (slash->timer <= 0) {
            slash->state = RAZZIA_EFFECT_FADES;
            color.x = 1.0f;
            color.y = 1.0f;
            color.z = 1.0f;
            color.w = 0.0f;
        }
        break;
    case RAZZIA_EFFECT_FADES:
        slash->state = RAZZIA_EFFECT_END;
        goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
    case RAZZIA_EFFECT_END:
        ego_task_unlink(call->task);
        slash->state = RAZZIA_EFFECT_FINISHED;
        break;
    }

    slash->timer--;
}
