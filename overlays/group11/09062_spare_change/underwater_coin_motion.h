#ifndef FFX_09063_SCENE_H
#define FFX_09063_SCENE_H

#include "shared/particle/particle_projectile.h"

typedef struct {
    float spin[4];               /* 0x00 */
    float velocity[4];           /* 0x10 */
    ParticleProjectile *flight;  /* 0x20 */
    float driftY;                /* 0x24 added to the vertical velocity each frame */
    float drag;
    int fadeFrames;              /* 0x2C zero marks a free slot */
    int holdFrames;              /* 0x30 frames at full opacity */
    u8 pad34[0x0C];
} DriftingCoin;

/* The hit callback uses the flight index to select the corresponding slot. */
typedef struct {
    u8 particleHeap[0x40000];
    u8 packets[0x100000];        /* 0x40000 */
    CoinEffect coins[24];        /* 0x140000 */
    DriftingCoin drifting[24];  /* 0x147680 */
} SpareChangeUwScene;

extern CoinEffect *g_coins;
extern DriftingCoin *g_drifting_coins;
extern P8PppMgr g_particle_mgr;


#endif
