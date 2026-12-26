#ifndef OVL_09629_DRAWS_SWORD_SCENE_H
#define OVL_09629_DRAWS_SWORD_SCENE_H

#include "draws_sword_tasks.h"
#include "light_pulse.h"

/* The work of draws_sword_scene_task (ovl_09629_3bf8.c) */
typedef struct SceneWork {
    EgoTask task;
    u32 state;                  /* 0x18 */
    s32 totalFrames;            /* 0x1C */
    s32 frames;                 /* 0x20 left in this state */
    u8 pad24[0xC];
    EgoChr caster;              /* 0x30 */
    EgoVec position;            /* 0xD0 */
    EgoVec scale;               /* 0x100 */
    EgoVec partOffset;          /* 0x130 */
    EgoVec partScale;           /* 0x160 */
    EgoIVec angles;             /* 0x190 */
    EgoIVec partAngles;         /* 0x1C0 */
    EgoStdMat casterMat;        /* 0x1F0 */
    EgoStdMat partMat;          /* 0x340 */
    EgoNdPart part;             /* 0x490 */
    EgoSe se[2];                /* 0x590 */
    TrailWork trail;            /* 0x600 */
    u8 glow[0x100];             /* 0x1480 draws_sword_chr_glow_task */
    LightPulse light;           /* 0x1580 */
    u8 pad165C[4];
    FpEnableWork fpEnable[8];   /* 0x1660 */
    AuraFpWork aura;            /* 0x1880 */
} SceneWork;

#endif
