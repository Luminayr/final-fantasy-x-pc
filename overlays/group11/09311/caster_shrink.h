#ifndef FFX_09311_CASTER_SHRINK_H
#define FFX_09311_CASTER_SHRINK_H

#include "common.h"

/* The caster shrinks and disappears: its matrix is made from rot, pos and scale each frame. */
typedef struct {
    float mtx[4][4];            /* 0x00 */
    float rot[4];               /* 0x40 */
    float pos[4];               /* 0x50 */
    float spinStep;             /* 0x60 */
    float scale;                /* 0x64 */
    float scaleStep;            /* 0x68 */
    s32 delay;                  /* 0x6C */
} CasterShrink_09311;


extern CasterShrink_09311 g_caster_shrink;

#endif
