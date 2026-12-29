#ifndef OVL_09286_SCENE_H
#define OVL_09286_SCENE_H

#include "shared/battle/effect_types.h"

typedef struct {
    P8Vec targetPos;    /* 0x00 */
    P8Vec startPos;     /* 0x10 */
    float progress;     /* 0x20 */
    int delay;          /* 0x24 */
    int casterId;       /* 0x28 */
} ThrownItemArc;


#endif /* OVL_09286_SCENE_H */
