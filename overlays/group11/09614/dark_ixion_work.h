#ifndef OVL_09614_DARK_IXION_WORK_H
#define OVL_09614_DARK_IXION_WORK_H

#include "ego_init.h"

/* The work of the task that directs the scene (ovl_09614_d248.c) */
typedef struct SceneWork {
    EgoTask task;
    u32 state;                  /* 0x18 */
    float speedZ;               /* 0x1C of Dark Ixion */
    float speedY;               /* 0x20 of Dark Ixion */
    u8 pad24[4];
    s32 totalFrames;            /* 0x28 */
    s32 stateFrames;            /* 0x2C */
} SceneWork;

/* The work of dark_ixion_summon_camera_task (ovl_09614_b6f8.c) */
typedef struct CameraWork {
    EgoTask task;
    u32 state;                  /* 0x18 */
    float speed;                /* 0x1C */
    u8 pad20[0x14];
    s32 totalFrames;            /* 0x34 */
    s32 stateFrames;            /* 0x38 */
    s32 angularStep;            /* 0x3C */
} CameraWork;

#endif
