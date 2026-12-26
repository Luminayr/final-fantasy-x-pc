#ifndef OVL_09609_REELS_SLOT_H
#define OVL_09609_REELS_SLOT_H

#include "common.h"

/* The slot machine of Wakka's overdrives. One group of three reels runs after the other, up to four groups. */

/* A reel on the screen, in points */
#define REEL_WIDTH 55
#define REEL_HEIGHT 105
#define REEL_SYMBOL_HEIGHT 35

/* Symbols on a reel, from top to bottom. */
typedef struct {
    s32 count;
    u8 *symbols;
} ReelStrip;

enum ReelState {
    REEL_STOPPED = 0,
    REEL_STARTS = 1,
    REEL_TURNS = 2,
    REEL_STOPS = 3,             /* at the next symbol */
    REEL_BOUNCES = 4
};

typedef struct {
    ReelStrip *strip;
    s32 pos;                    /* 0x04; 16.16, the integer part is the symbol at the top */
    s32 speed;                  /* 0x08 */
    s32 timer;                  /* 0x0C; frames left of the start or of the bounce after the stop */
    s32 target;                 /* 0x10; position where the reel stops */
    s32 pulse_phase;            /* 0x14; counts from -3 to 3, brightness of symbol 10 */
    s32 state;                  /* 0x18; enum ReelState */
} Reel;

enum ReelGroupState {
    REEL_GROUP_MOVES_IN = 0,
    REEL_GROUP_TURNS = 1,       /* until all three reels stand still */
    REEL_GROUP_SHOWS_RESULT = 2,
    REEL_GROUP_MOVES_OUT = 3,
    REEL_GROUP_FINISHED = 4
};

typedef struct {
    Reel reels[3];
    s32 spin_speed;             /* 0x54 */
    s32 reels_x, reels_y;       /* 0x58; of the first reel on the screen */
    s32 timer;                  /* 0x60; frames left in the state */
    s32 cur_reel;               /* 0x64; reel that the button stops next */
    s32 state;                  /* 0x68; enum ReelGroupState */
    s32 strip_fade_timer;       /* 0x6C; frames until the small strip with the result is opaque */
    s32 is_match;               /* 0x70; 1: three equal symbols */
    s32 visible;                /* 0x74 */
    float time_left;            /* 0x78; time left when the last reel stopped, of 20 */
} ReelGroup;

enum ReelsSlotState {
    REELS_SLOT_PREPARE_GROUP = 0,
    REELS_SLOT_RUN_GROUP = 1,
    REELS_SLOT_FINISHED = 2
};

typedef struct {
    ReelGroup groups[4];
    s32 reel_sets[4];           /* 0x1F0; strips that each group uses, also the row of its result */
    s32 cur_idx;                /* 0x200 */
    s32 count;                  /* 0x204; groups in this turn */
    s32 state;                  /* 0x208; enum ReelsSlotState */
} ReelsSlot;

#endif
