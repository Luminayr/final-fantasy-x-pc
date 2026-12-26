#include "death_scene.h"

#include "ovl_resident.h"
#include "externs.h"
#include "ffx/oef2.h"

extern void ego_death_sprite_batch_task(EgoTaskCall *);

void ego_death_sprite_batch_start(DeathSprites *sprites, EgoChr *source) {
    EgoTask *task = &sprites->task;

    ego_task_init(task, ego_death_sprite_batch_task, sprites);
    ego_task_push_back(&g_task_tag, task);

    sprites->fading = 0;
    sprites->animation = op_oef2_a_get(g_effect_oef2, OEF2_TABLE_DATA, 0);
    sprites->source = source;
    sprites->state = DEATH_SPRITES_SET_DELAY;
}

void ego_death_subpart_task(EgoTaskCall *call) {
    DeathSubpart *part = call->context;

    part->position.v.x = part->originX + (0.5f - (frnd() - 0.99f)) * 3.0f;
    part->position.v.z = part->originZ + (0.5f - (frnd() - 0.99f)) * 3.0f;

retry:
    switch (part->state) {
    case DEATH_FALL_SET_DELAY:
        part->timer = 30;
        part->state = DEATH_FALL_WAITS;
        break;
    case DEATH_FALL_WAITS:
        if (part->timer <= 0) {
            part->state = DEATH_FALL_START;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case DEATH_FALL_START:
        part->fallAcceleration = 0.005f;
        part->fallSpeed = 0.05f;
        part->timer = 180;
        part->state = DEATH_FALL_START_FADE;
        /* fallthrough */
    case DEATH_FALL_START_FADE:
        if (part->timer <= 0) {
            ego_chr_set_transparent(part->source, 0.0f, 64);
            part->sprites.fading = 1;
            part->timer = 64;
            part->state++;
            /* fallthrough */
        } else {
            break;
        }
    case DEATH_FALL_FADES:
        if (part->timer <= 0) {
            part->state = DEATH_FALL_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case DEATH_FALL_END:
        ego_task_unlink(call->task);
        ego_task_free(call->task);
        part->state = DEATH_FINISHED;
        break;
    }
    part->timer--;
}
