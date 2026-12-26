#ifndef OVL_09394_SCENE_H
#define OVL_09394_SCENE_H

#include "common.h"
#include "light_mgr.h"
#include "p8_effects.h"
#include "p8_types.h"
#include "particle_shake.h"

typedef struct {
    P8PObj parts[8];         /* 0x000 */
    int w980;                /* 0x980 */
    float casterYaw;         /* 0x984 */
    int w988;                /* 0x988 */
    int w98C;                /* 0x98C */
    P8Vec casterPos;         /* 0x990 */
    u8 pad9A0[0x178];
    ParticleShake shakes[3]; /* 0xB18 */
    u8 padBA8[0x8];
    P8Fade fades[2];         /* 0xBB0 */
    LightMgr lightMgr;       /* 0xC30 */
    float uvScroll;          /* 0xEA0 */
    s32 fadeInFrames;        /* 0xEA4 */
    s32 fadeInDuration;      /* 0xEA8 */
    s32 fadeOutFrames;       /* 0xEAC */
    s32 fadeOutDuration;     /* 0xEB0 */
    s32 moteTimer;           /* 0xEB4 */
    s32 moteMaxTimer;        /* 0xEB8 */
    s32 done;                /* 0xEBC */
} Metamorphosis2Work;


#endif /* OVL_09394_SCENE_H */
