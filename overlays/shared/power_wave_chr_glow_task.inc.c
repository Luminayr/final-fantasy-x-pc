/* Shared: the glow round a character: it rises, stays and fades. */
#include "p6_fade_model.h"
#include "power_wave_steps.h"

void power_wave_chr_glow_task(EgoTaskCall *call)
{
    EgoFadeModel *w = call->context;

loop:
    switch (w->state) {
    case POWER_WAVE_GLOW_START:
        w->speed0 = -40000;
        w->speed1 = 80000;
        w->accel0 = 0;
        w->accel1 = 0;
        ego_chr_set_shade_color(w->target, 3.0f, 3.0f, 3.0f, 60);
        w->state++;
        /* fallthrough */
    case POWER_WAVE_GLOW_APPEARS:
        w->draw.alpha += 4;
        if (w->draw.alpha == 64) {
            w->timer = 40;
            w->state++;
        }
        break;
    case POWER_WAVE_GLOW_HOLDS:
        if (w->timer <= 0) {
            ego_chr_set_shade_color(w->target, 1.0f, 1.0f, 1.0f, 40);
            w->state++;
        }
        break;
    case POWER_WAVE_GLOW_FADES:
        w->draw.alpha -= 4;
        if (w->draw.alpha == 0) {
            w->state = POWER_WAVE_GLOW_DONE;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case POWER_WAVE_GLOW_DONE:
        ego_chr_ovr_mark_done(&w->draw);
        w->timer = 2;
        w->state++;
        /* fallthrough */
    case POWER_WAVE_GLOW_END:
        if (w->timer <= 0) {
            ego_task_unlink(call->task);
            w->state = POWER_WAVE_FINISHED;
        }
        break;
    }

    w->draw.offset0 += w->speed0;
    w->draw.offset1 += w->speed1;
    w->speed0 += w->accel0;
    w->speed1 += w->accel1;
    w->timer--;
}
