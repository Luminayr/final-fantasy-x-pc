#ifndef OVL_09525_DEBRIS_H
#define OVL_09525_DEBRIS_H

#include "common.h"

/* A small shape that flies off a model, here off the body of Tidus. The slot is free when `life` is 0. */
typedef struct SalvageDebris {
    float pos[4];
    float vel[4];               /* 0x10 per frame */
    float scale;                /* 0x20 */
    u16 frame;                  /* 0x24 */
    u16 shapeFrame;             /* 0x26 entry of the animation */
    s16 life;                   /* 0x28 frames left */
    u8 pad2A[6];
} SalvageDebris;

extern SalvageDebris g_debris_particles[128];

extern SalvageDebris *salvage_sin_particle_alloc(void);
extern void salvage_sin_debris_clear(void);
struct Chr;
extern void salvage_sin_debris_emit(struct Chr *model, int count, float bias, float scale);
extern void salvage_sin_debris_update_draw(void);

#endif
