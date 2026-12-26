#include "total_annihilation.h"

void total_annihilation_laser_task(EgoTaskCall *call)
{
    Laser *laser = call->context;
    EgoFloat4 color;
    int fadeTimer;

retry:
    switch (laser->state) {
    case ANNIHILATION_LASER_WAIT_ARC:
        if (laser->arc.state >= ANNIHILATION_ARC_ARRIVED) {
            ego_part_init(&laser->part, &g_effect_root, &laser->mat, g_particle_cfg, &g_particle_heap_mgr,
                          ANNIHILATION_PARTICLE_LASER_HIT);
            laser->state = ANNIHILATION_LASER_WAIT;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case ANNIHILATION_LASER_WAIT:
        laser->timer = 8;
        laser->state = ANNIHILATION_LASER_START_EMITTER;
        /* fallthrough */
    case ANNIHILATION_LASER_START_EMITTER:
        if (laser->timer <= 0) {
            laser->emitter.active = 1;
            laser->state = ANNIHILATION_LASER_SWEEP;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case ANNIHILATION_LASER_SWEEP:
        laser->state = ANNIHILATION_LASER_FADE_PARTICLE;
        laser->fadeTimer = 4;
        laser->timer = 0;
        /* fallthrough */
    case ANNIHILATION_LASER_FADE_PARTICLE:
        if (laser->arc.state >= ANNIHILATION_ARC_FADE) {
            color.x = 1.0f;
            color.y = 1.0f;
            color.z = 1.0f;
            color.w = 0.0f;
            ego_part_start_color_fade(&laser->part, &color, 8);
            laser->state++;
        }
        /* fallthrough */
    case ANNIHILATION_LASER_STOP_EMITTER:
        if (laser->state >= ANNIHILATION_LASER_STOP_EMITTER && laser->part.remaining <= 0) {
            laser->emitter.active = 0;
            laser->state++;
        }
        /* fallthrough */
    case ANNIHILATION_LASER_ADD_SPRITES:
        fadeTimer = laser->fadeTimer;
        if (fadeTimer <= 0) {
            if (laser->timer <= 0) {
                laser->timer = 2;
                laser->beam.spriteCount += 3;
            }
            if (laser->beam.spriteCount >= 0x30) {
                laser->timer = 10;
                laser->state++;
            }
        }
        break;

    case ANNIHILATION_LASER_WAIT_END:
        if (laser->timer <= 0) {
            laser->state = ANNIHILATION_LASER_END;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;

    case ANNIHILATION_LASER_END:
        if ((laser->arc.state & ANNIHILATION_EFFECT_FINISHED) && (laser->part.flags & 4)) {
            ego_std_mat_detach(&laser->mat);
            ego_std_mat_free(&laser->mat);
            ego_vec_detach(&laser->scale);
            ego_vec_free(&laser->scale);
            ego_line_pos_detach(&laser->hit);
            ego_line_pos_free(&laser->hit);
            ego_lzr_detach(&laser->beam);
            ego_lzr_free(&laser->beam);
            ego_lzr_mv_detach(&laser->emitter);
            ego_lzr_mv_free(&laser->emitter);
            ego_task_unlink(call->task);
            ego_task_free(call->task);
            laser->state = ANNIHILATION_EFFECT_FINISHED;
            fadeTimer = laser->fadeTimer; /* DEBT(FAKE): the value is not used; without the read 28 off */
        }
        break;
    }
    laser->timer--;
    laser->fadeTimer--;
}
