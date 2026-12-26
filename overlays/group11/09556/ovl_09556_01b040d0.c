#include "razzia.h"
#include "externs.h"

void razzia_lance_aura_task(EgoTaskCall *call)
{
    RazziaLanceAura *aura = call->context;
    EgoFloat4 color;

retry:
    switch (aura->state) {
    case RAZZIA_EFFECT_START:
        aura->timer = 12;
        aura->state = RAZZIA_EFFECT_WAITS;
        /* fallthrough */
    case RAZZIA_EFFECT_WAITS:
        if (aura->timer <= 0) {
            ego_part_init(&aura->particle, &g_effect_root, &aura->transform, g_particle_cfg, &g_particle_heap_mgr,
                          RAZZIA_PARTICLE_LANCE_AURA);
            aura->state++;
            aura->timer = aura->delay + 30;
        }
        break;
    case RAZZIA_EFFECT_RUNS:
        if (aura->timer <= 0) {
            color.x = 1.0f;
            color.y = 1.0f;
            color.z = 1.0f;
            color.w = 0.0f;
            ego_part_start_color_fade(&aura->particle, &color, 20);
            aura->state++;
        }
        break;
    case RAZZIA_EFFECT_FADES:
        if (!(aura->particle.flags & 1)) {
            aura->state = RAZZIA_EFFECT_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case RAZZIA_EFFECT_END:
        ego_part_free(&aura->particle);
        ego_part_stop(&aura->particle);
        ego_std_mat_detach(&aura->transform);
        ego_std_mat_free(&aura->transform);
        ego_vec_detach(&aura->scale);
        ego_vec_free(&aura->scale);
        ego_vec_detach(&aura->position);
        ego_vec_free(&aura->position);
        ego_ivec_detach(&aura->rotation);
        ego_ivec_free(&aura->rotation);
        ego_task_unlink(call->task);
        aura->state = RAZZIA_EFFECT_FINISHED;
        break;
    }

    aura->timer--;
}
