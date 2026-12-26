#ifndef FFX_ENERGY_RAIN_TARGET_H
#define FFX_ENERGY_RAIN_TARGET_H

#include "p8_types.h"

/* 09436, 09493 (under water): one target that the explosion throws up. */
typedef struct {
    P8Mtx start;                /* 0x00: its matrix before the explosion; the last row moves with the jump */
    P8Mtx matrix;               /* 0x40 */
    P8Vec angle;                /* 0x80 */
    P8Vec spin;                 /* 0x90: angle at the end */
    P8Vec ground;               /* 0xA0: position before the explosion */
    P8Vec velocity;             /* 0xB0 */
    P8Vec acceleration;         /* 0xC0 */
    int frames;                 /* 0xD0 */
    int duration;               /* 0xD4 */
    int turns;                  /* 0xD8: small enough to turn over */
    int jumps;                  /* 0xDC */
} EnergyRainTarget;             /* 0xE0 */

#endif
