#ifndef FFX_EGO_SCREEN_SHAKE_H
#define FFX_EGO_SCREEN_SHAKE_H

#include "ego_init.h"

/* Shake of the screen, the version of EgoShake with a strength at the start and one at the end. */
typedef struct {
    EgoNode node;
    float x, xRange;            /* 0x1C */
    float y, yRange;            /* 0x24 */
    float timer, frames;        /* 0x2C */
    float level;                /* 0x34 strength of the last frame, see EgoShake_visit */
    float endStrength, strengthRange; /* 0x38 */
    u8 flags;                   /* 0x40 */
} ScreenShake;

extern void EgoShake_start(void *);

/* Shakes the screen between the given limits; the strength goes from `strength` to `endStrength`. */
static __inline__ void screen_shake_start(ScreenShake *shake, float x, float xEnd, float y, float yEnd,
                                          float strength, float endStrength, float frames, int detach)
{
    struct { ScreenShake *shake; float x, xEnd, y, yEnd, strength, endStrength, frames; int detach; } args;
    args.shake = shake;
    args.x = x;
    args.xEnd = xEnd;
    args.y = y;
    args.yEnd = yEnd;
    args.strength = strength;
    args.endStrength = endStrength;
    args.frames = frames;
    args.detach = detach;
    EgoShake_start(&args);
}

#endif
