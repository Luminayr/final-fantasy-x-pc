/* Group 11 effect 09629: the model of Auron drawn a second time over him, with a moving texture. */
#include "p6_fade_model.h"

/* Steps of the glow. */
enum GlowStep {
    GLOW_START = 0,
    GLOW_APPEARS = 1,
    GLOW_SLOWS = 2,             /* the texture moves slower, then faster in the next step */
    GLOW_SPEEDS_UP = 3,
    GLOW_HOLDS = 4,
    GLOW_FADES = 5,
    GLOW_DONE = 10,
    GLOW_END = 11,
    GLOW_FINISHED = 20000
};

/* A step that goes on at once calls the function again; the compiler makes a jump of it. */
static inline void draws_sword_chr_glow_step(EgoTaskCall *call, EgoFadeModel *work)
{
    switch (work->state) {
        case GLOW_START:
            work->speed0 = 200000;
            work->accel0 = 20000;
            work->accel1 = 2000;
            work->state++;
            work->speed1 = 0;
            /* fallthrough */
        case GLOW_APPEARS:
            work->draw.alpha += 4;
            if (work->draw.alpha == 80) {
                work->accel0 = -5000;
                work->accel1 = -500;
                work->timer = 60;
                work->state++;
            }
            break;
        case GLOW_SLOWS:
            if (work->timer <= 0) {
                work->accel0 = 10000;
                work->accel1 = 1000;
                work->timer = 30;
                work->state++;
            }
            break;
        case GLOW_SPEEDS_UP:
            if (work->timer <= 0) {
                work->timer = 240;
                work->state++;
                work->accel0 = 0;
                work->accel1 = 0;
            }
            break;
        case GLOW_HOLDS:
            if (work->timer <= 0) {
                work->state++;
            }
            break;
        case GLOW_FADES:
            work->draw.alpha -= 4;
            if (work->draw.alpha == 0) {
                work->state = GLOW_DONE;
                draws_sword_chr_glow_step(call, work);
                return;
            }
            break;
        case GLOW_DONE:
            ego_chr_ovr_mark_done(&work->draw);
            work->timer = 2;
            work->state++;
            /* fallthrough */
        case GLOW_END:
            if (work->timer <= 0) {
                ego_task_unlink(call->task);
                work->state = GLOW_FINISHED;
            }
            break;
    }

    work->draw.offset0 -= work->speed0;
    work->draw.offset1 -= work->speed1;
    work->speed0 += work->accel0;
    work->speed1 += work->accel1;
    work->timer--;
}

void draws_sword_chr_glow_task(EgoTaskCall *call)
{
    EgoFadeModel *work = call->context;
    draws_sword_chr_glow_step(call, work);
}
