#ifndef OVL_09635_SCENE_H
#define OVL_09635_SCENE_H

#include "p8_effects.h"
#include "p8_api.h"

typedef struct {
    u8 pad0000[0x1A60];
    P8Fade fade;                /* 0x1A60 */
} HellbiterWork;

extern HellbiterWork *g_scene_work;

#endif
