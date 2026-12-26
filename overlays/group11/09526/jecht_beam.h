#ifndef FFX_09526_JECHT_BEAM_H
#define FFX_09526_JECHT_BEAM_H

#include "ego_init.h"

/* Matrix that stands at one point and is turned towards another, see EgoMovMat_visit. */
typedef struct BeamSpan {
    EgoStdMat base;             /* 0x000 */
    float blend;                /* 0x150 */
    EgoVec *end;                /* 0x154 */
    u8 pad158[8];
} BeamSpan;

typedef struct BeamSpanInit {
    BeamSpan *span;
    EgoNode *parent;
    EgoVec *start;
    EgoVec *scale;
    EgoVec *end;
} BeamSpanInit;

/* Steps of BeamMotion. */
enum BeamMotionStep {
    BEAM_MOTION_START = 0,
    BEAM_MOTION_WAITS = 1,
    BEAM_MOTION_PLAY = 10,
    BEAM_MOTION_WAIT_END = 11,
    BEAM_MOTION_FINISHED = 20000
};

/* Plays the motion of the caster. */
typedef struct BeamMotion {
    EgoTask task;
    u32 state;                  /* 0x18 */
    u8 pad1C[0x14];
    int frames;                 /* 0x30 */
    int timer;                  /* 0x34 */
    u8 pad38[4];
    EgoChr *caster;             /* 0x3C */
} BeamMotion;

extern void EgoMovMat_init(BeamSpanInit *);
extern void jecht_beam_motion_start(BeamMotion *, EgoChr *);

#endif
