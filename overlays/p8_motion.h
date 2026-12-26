#ifndef FFX_P8_MOTION_H
#define FFX_P8_MOTION_H

#include "p8_types.h"

/* A command starts motion `cmd` and waits `arg` frames; negative numbers have a meaning of their own;
 * -5, which has no name here, calls MsEffectPlayEndMotion. */
enum {
    P8_MOTION_NONE = -1,        /* only waits */
    P8_MOTION_SET_SPEED = -2,   /* to `arg`; this one and the next two go on with the next command at once */
    P8_MOTION_NO_BLEND = -3,
    P8_MOTION_RESET_CLOTH = -4
};
enum {
    P8_WAIT_END_0 = -1,         /* END_n: the list is done, MsEffectEndMotion gets n */
    P8_WAIT_MOTION = -2,        /* until the motion has ended */
    P8_WAIT_END_1 = -3,
    P8_WAIT_DONE = -4,          /* the list is done, the motion runs on */
    P8_WAIT_END_3 = -5,
    P8_WAIT_END_2 = -6,
    P8_WAIT_REPEAT = -7         /* as long as the motion takes, then the same command again */
};

typedef struct {
    int cmd, arg;
} P8MotCmd;

/* The interpreter increments pc before fetching a command. A zero wait
 * polls the motion backend selected by kind instead of counting frames. */
typedef struct {
    const P8MotCmd *cmds;
    int id, slot;
    sptr handle;                /* of the character, a number as in P8Targets.handles */
    int pc, done;
    s16 wait;
    u16 timer;
    s16 kind;
} P8Motion;

#endif
