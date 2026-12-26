#ifndef OVL_09476_WAKIZASHI_H
#define OVL_09476_WAKIZASHI_H

#include "particle_projectile.h"
#include "p8_hit_effect.h"
#include "ribbon.h"

/* Work memory of the scene: a glint on the sword, one slash and a wave that flies to every target. */
typedef struct WakizashiScene {
    P8PObj swordGlint;              /* 0x0000 */
    u8 pad0130[0x260];
    P8PObj slash;                   /* 0x0390 */
    u8 pad04C0[0x130];
    P8PObj hits[8];                 /* 0x05F0 one per target */
    P8Vec casterPosition;           /* 0x0F70 */
    Ribbon bladeRibbon;             /* 0x0F80 */
    ParticleProjectile waves[8];    /* 0x10B0 one per target */
    u8 pad2DB0[0x3D0];
    P8HitSound hitSounds[8]; /* 0x3180 */
    float casterYaw;                /* 0x3380 */
    int multipleTargets;            /* 0x3384 */
    int scriptDone;                 /* 0x3388 */
} WakizashiScene;

extern WakizashiScene *g_scene;

/* The particles of the effect, named after the functions that start them. */
enum WakizashiParticle {
    WAKIZASHI_PARTICLE_SWORD_GLINT = 0,
    WAKIZASHI_PARTICLE_HIT_FLYING = 1,
    WAKIZASHI_PARTICLE_HIT = 2,          /* the target stands on the ground */
    WAKIZASHI_PARTICLE_SLASH = 3,
    WAKIZASHI_PARTICLE_WAVE_TRAIL = 4
};

#endif
