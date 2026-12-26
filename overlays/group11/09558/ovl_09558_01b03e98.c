/* Effect 09558 (Passado): the light on the copy of Mindy. She gets darker, flashes 16 times, 6 frames apart, and
 * gets bright again. */
#include "scene.h"
#include "passado_steps.h"

static inline void passado_chr_glow_step(EgoTaskCall *call, CharacterEffect *glow)
{
    switch (glow->state) {
    case PASSADO_GLOW_DIM:
        glow->draw.baseLevel -= 2;
        if (glow->draw.baseLevel == 0x60) {
            glow->timer = 26;
            glow->state++;
        }
        break;
    case PASSADO_GLOW_DIM_WAITS:
        if (glow->timer > 0) {
            break;
        }
        glow->state = PASSADO_GLOW_BEFORE_PULSES;
        passado_chr_glow_step(call, glow);
        return;
    case PASSADO_GLOW_BEFORE_PULSES:
        glow->timer = 40;
        glow->state++;
        /* fallthrough */
    case PASSADO_GLOW_BEFORE_PULSES_WAITS:
        if (glow->timer > 0) {
            break;
        }
        glow->pulses = 16;
        glow->timer = 0;
        glow->state++;
        passado_chr_glow_step(call, glow);
        return;
    case PASSADO_GLOW_PULSES:
        if (glow->draw.lightLevel != 0) {
            glow->draw.lightLevel -= 0x20;
        }
        if (glow->timer > 0) {
            break;
        }
        glow->draw.lightLevel = 0x80;
        if (--glow->pulses != 0) {
            glow->timer = 6;
        } else {
            glow->state++;
        }
        break;
    case PASSADO_GLOW_LAST_PULSE_FADES:
        glow->draw.lightLevel -= 0x20;
        if (glow->draw.lightLevel != 0) {
            break;
        }
        glow->state = PASSADO_GLOW_AFTER_PULSES;
        passado_chr_glow_step(call, glow);
        return;
    case PASSADO_GLOW_AFTER_PULSES:
        glow->timer = 20;
        glow->state++;
        /* fallthrough */
    case PASSADO_GLOW_AFTER_PULSES_WAITS:
        if (glow->timer > 0) {
            break;
        }
        glow->state++;
        break;
    case PASSADO_GLOW_BRIGHTEN:
        glow->draw.baseLevel += 2;
        if (glow->draw.baseLevel == 0x80) {
            ego_chr_ovr_restore_chr(&glow->draw);
            glow->timer = 2;
            glow->state++;
        }
        break;
    case PASSADO_GLOW_END:
        if (glow->timer > 0) {
            break;
        }
        ego_task_unlink(call->task);
        glow->state = PASSADO_DONE;
        break;
    }
    glow->timer--;
}

void passado_chr_glow_task(EgoTaskCall *call)
{
    passado_chr_glow_step(call, call->context);
}
