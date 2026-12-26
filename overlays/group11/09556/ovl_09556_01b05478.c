#include "razzia.h"
#include "ovl_resident.h"
#include "externs.h"

extern int g_caster_id;
extern u8 g_target_ids[];

void razzia_target_hit_task(EgoTaskCall *call)
{
    RazziaTargetHit *hit = call->context;
    EgoFloat4 color;

retry:
    switch (hit->state) {
    case RAZZIA_EFFECT_START:
        hit->timer = 35;
        hit->state++;
        break;
    case RAZZIA_EFFECT_WAITS:
        if (hit->timer <= 0) {
            ego_se_init(&hit->sound, &g_scene_root, &g_root_mat, &hit->position, g_effect_oef2, RAZZIA_SE_HIT);
            ego_se_start(&hit->sound, 0);

            if (hit->targetFlying != 0) {
                ego_part_init(&hit->hit, &g_effect_root, &hit->transform, g_particle_cfg, &g_particle_heap_mgr,
                              RAZZIA_PARTICLE_HIT_FLYING);
                ego_part_init(&hit->groundHit, &g_effect_root, &hit->groundTransform, g_particle_cfg,
                              &g_particle_heap_mgr, RAZZIA_PARTICLE_GROUND_HIT);

                color.w = 1.0f - (hit->position.v.y - hit->groundPosition.v.y) / -65.0f;
                if (color.w < 0.0f) {
                    color.w = 0.0f;
                }
                hit->groundHit.particle.scale[3] = color.w * 4096.0f;
            } else {
                ego_part_init(&hit->hit, &g_effect_root, &hit->transform, g_particle_cfg, &g_particle_heap_mgr,
                              RAZZIA_PARTICLE_HIT);
            }
            MsSetDamage(g_caster_id, g_target_ids[0], 0);
            hit->state++;
        }
        break;
    case RAZZIA_EFFECT_RUNS:
        if ((hit->hit.flags & 4) && (hit->targetFlying == 0 || (hit->groundHit.flags & 4))) {
            hit->state = RAZZIA_EFFECT_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case RAZZIA_EFFECT_END:
        ego_task_unlink(call->task);
        hit->state = RAZZIA_EFFECT_FINISHED;
        break;
    }

    hit->timer--;
}
