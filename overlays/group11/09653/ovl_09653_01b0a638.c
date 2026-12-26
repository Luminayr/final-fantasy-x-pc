#include "thors_hammer.h"
#include "thors_hammer_steps.h"

extern void EgoChr_check_motion_thunk(void *);

/* Arguments of the calls for the motion of a character. */
typedef struct {
    EgoChr *chr;
    int motion;                 /* EgoChr_check_motion returns here whether the motion is over */
    int unused[2];
} MotionCall;

void thors_hammer_short_caster_task(EgoTaskCall *call)
{
    ShortCaster *work = call->context;
    MotionCall msg0;
    MotionCall msg1;
    MotionCall msg2;
    MotionCall msg3;

loop:
    switch (work->state) {
    case THOR_CASTER_IDLE:
    case 1:
        break;
    case THOR_CASTER_PLAY_B8:
        msg0.chr = work->chr;
        msg0.motion = 0xB8;
        EgoChr_play_motion_thunk(&msg0);
        work->state++;
        break;
    case THOR_CASTER_WAIT_B8:
        msg0.chr = work->chr;
        EgoChr_check_motion_thunk(&msg0);
        if (msg0.motion != 0) {
            work->state = THOR_CASTER_PLAY_B9;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case THOR_CASTER_PLAY_B9: {
        MotionCall *play = &msg1;
        play->chr = work->chr;
        play->motion = 0xB9;
        EgoChr_play_motion_thunk(play);
        work->state++;
        break;
    }
    case THOR_CASTER_HOLDS_B9:
        break;
    case THOR_CASTER_PLAY_BA: {
        MotionCall *play = &msg1;
        play->chr = work->chr;
        play->motion = 0xBA;
        EgoChr_play_motion_thunk(play);
        work->state++;
        break;
    }
    case THOR_CASTER_WAIT_BA:
        msg1.chr = work->chr;
        EgoChr_check_motion_thunk(&msg1);
        if (msg1.motion != 0) {
            work->state = THOR_CASTER_PLAY_BB;
            goto loop; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case THOR_CASTER_PLAY_BB: {
        MotionCall *play = &msg2;
        play->chr = work->chr;
        play->motion = 0xBB;
        EgoChr_play_motion_thunk(play);
        work->state++;
        break;
    }
    case THOR_CASTER_HOLDS_BB:
        break;
    case THOR_CASTER_KEEP_MOTION:
        work->state = THOR_CASTER_HOLDS_MOTION;
        break;
    case THOR_CASTER_HOLDS_MOTION:
        break;
    case THOR_CASTER_PLAY_BD: {
        MotionCall *play = &msg2;
        play->chr = work->chr;
        play->motion = 0xBD;
        EgoChr_play_motion_thunk(play);
        work->state++;
        break;
    }
    case THOR_CASTER_WAIT_BD:
        msg2.chr = work->chr;
        EgoChr_check_motion_thunk(&msg2);
        if (msg2.motion != 0) {
            MotionCall *play = &msg3;
            play->chr = work->chr;
            play->motion = 0xBC;
            EgoChr_play_motion_thunk(play);
            work->state++;
        }
        break;
    case THOR_CASTER_HOLDS_BC:
        break;
    case THOR_CASTER_END:
        ego_task_unlink(call->task);
        break;
    }

    work->stateFrames++;
    work->frames++;
}
