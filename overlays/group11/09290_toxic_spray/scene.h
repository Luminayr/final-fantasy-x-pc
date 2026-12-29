#ifndef OVL_09290_SCENE_H
#define OVL_09290_SCENE_H

#include "shared/battle/effect_types.h"

typedef struct {
    float targetPos[4]; /* 0x00 */
    float startPos[4];  /* 0x10 */
    float progress;     /* 0x20 */
    int splashTimer;    /* 0x24 */
    int delay;          /* 0x28 */
} ToxicSprayArc;


#endif /* OVL_09290_SCENE_H */
