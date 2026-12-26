#ifndef FFX_PARTICLE_SHAKE_H
#define FFX_PARTICLE_SHAKE_H

#include "common.h"

/* Shake of the screen (effect_screen_shake_task): `curve` holds a quadratic Bezier curve for x and one for y, both at
 * the same phase. Bits 0 and 1 of `flags` put a random value up to the curve in place of it, for x and for y. The
 * sign changes from frame to frame. At the end onFinish runs first, then bit 2 is tested, so the callback can keep
 * the task alive for another run. */
typedef struct ParticleShake ParticleShake;
struct ParticleShake {
    void (*onFinish)(ParticleShake *);
    float curve[2][3];
    float phase, increment;
    s32 delay, remaining;
    u16 flags;
    u8 pad2E[2];
};

#endif
