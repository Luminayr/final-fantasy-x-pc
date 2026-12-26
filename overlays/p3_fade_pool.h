#ifndef FFX_P3_FADE_POOL_H
#define FFX_P3_FADE_POOL_H

#include "common.h"

/* Fade-out slot pool (opus_tri_fade_pool_size size, opus_tri_fade_pool_init init, opus_tri_fade_pool_update tick). */
typedef struct P3FadeEnt {
    float center[3];    /* 0x00: mean of the three transformed triangle positions */
    s16 faceIndex;      /* 0x0C: index in the face map, -1 when the slot is free */
    u8 age;
    u8 pad0F[0x0D];
    s16 h1C;
    u8 pad1E[2];
    float relativeVertices[3][4]; /* 0x20: each vertex relative to the triangle center */
    u8 pad50[14];
    u16 alpha;          /* 0x5E: 12 fractional bits, starts at 4096 */
} P3FadeEnt;

typedef struct P3FadePool {
    u16 n;              /* 0x00 */
    u16 nextSlot;       /* 0x02: ring index used by the producer */
    s16 nmap;           /* 0x04 */
    u8 pad06[6];
    s16 *map;           /* 0x0C */
    float min[4];       /* 0x10 */
    float max[4];       /* 0x20 */
    P3FadeEnt ent[1];   /* 0x30 */
} P3FadePool;


#endif
