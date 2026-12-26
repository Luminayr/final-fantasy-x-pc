#ifndef FFX_09044_ORBIT_PARTICLES_H
#define FFX_09044_ORBIT_PARTICLES_H

#include "common.h"

/* OVL_PUT_ORBIT_POINT reads the offset, radius and angle relative to the centre at +0x20. */
typedef struct OpusOrbitParticle {
    u16 frames;
    u8 b02;                     /* alpha fades out over the last 32 frames */
    u8 pad03[5];
    float f08;                  /* radius */
    float radiusStep;
    float f10;                  /* X offset */
    float velocityX;
    float accelerationX;
    s16 h1C;                    /* angle in the YZ plane */
    s16 angleStep;
    u_long128 v20;              /* centre */
} OpusOrbitParticle;

typedef struct OpusOrbitPool {
    u32 count;
    u32 head;
    u8 pad08[8];
    OpusOrbitParticle particles[0];
} OpusOrbitPool;


#endif
