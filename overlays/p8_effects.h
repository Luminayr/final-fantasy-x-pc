#ifndef FFX_P8_EFFECTS_H
#define FFX_P8_EFFECTS_H

#include "p8_types.h"

/* P8SeqCmd.type */
enum P8SeqCmdType {
    P8_SEQ_PLAY = 0,
    P8_SEQ_PLAY_3D = 1,
    P8_SEQ_PLAY_3D_MOVING = 2,      /* the sound follows the position of the sequence */
    P8_SEQ_WAIT = 3,                /* arg1 frames */
    P8_SEQ_NOTHING = 4,
    P8_SEQ_END = 5
};

typedef struct {
    int type;
    int arg1;
    s16 arg2;
    s16 arg3;
} P8SeqCmd;

typedef struct {
    float position[4];
    P8List list;
    void *resource;
    P8SeqCmd *commands;
    int pc;
    int wait;
    u16 flags;
} P8SoundSequence;

/* A sound that the task moves every frame. Mode 0 leaves it where it is. Mode 1 puts it at a target; if bit 0 of
 * sound.flags is set, `offset` is added, turned as the target stands. Mode 2 puts it at the center of all targets. */
typedef struct {
    float offset[4];
    P8SoundSequence sound;
    u8 pad44[0x0C];
    int mode;
    int target;
    u16 flags;
} P8SoundFollower;

/* Effect arrays reserve 0x40 bytes per interpolation. */
typedef struct {
    float start[4];             /* scale of the colors, yiSetColorScale */
    float end[4];
    u8 backgroundStart[4];      /* offset that is added to the colors, yiSetColorOffset; 0x80 = none */
    u8 backgroundEnd[4];
    int delay;
    int remaining;
    int duration;
    int changeBackground;       /* 1: the offset changes too */
    u8 pad38[8];
} P8Fade;

#endif
