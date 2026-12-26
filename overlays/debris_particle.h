#ifndef FFX_DEBRIS_PARTICLE_H
#define FFX_DEBRIS_PARTICLE_H

#include "common.h"

enum DebrisStep {
    DEBRIS_SET_MODEL = 0,
    DEBRIS_LAUNCH = 1,          /* velocity and spin at random */
    DEBRIS_WAITS = 2,
    DEBRIS_FLIES = 3
};

/* The state that random_particle_update.inc.c keeps for each piece of debris */
typedef struct {
    float velocity[4];
    float acceleration[4];
    u16 age;
    u8 state;                   /* 0x22: */
    u8 pad;
    int spin[3];
} DebrisParticle;

#endif
