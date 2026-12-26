#ifndef OVL_09423_BANISH_SCENE_H
#define OVL_09423_BANISH_SCENE_H

#include "ego_init.h"

/* The work of the task that runs the scene (ovl_09423_1e38.c) */
typedef struct BanishScene {
    EgoTask task;
    u32 state;                  /* 0x18 */
    u8 pad1c[16];
    int frame;
} BanishScene;

#endif
