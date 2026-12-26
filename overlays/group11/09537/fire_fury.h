#ifndef OVL_09537_FIRE_FURY_H
#define OVL_09537_FIRE_FURY_H

#include "ego_init.h"
#include "multi_hit_steps.h"

/* Steps of FireFuryBurst; STRIKE_FREE when its slot is free. */
enum FireFuryBurstStep {
    FIRE_FURY_BURST_EXPLODES = 0,   /* starts the explosions */
    FIRE_FURY_BURST_WAIT_END = 1
};

/* Fire Fury: four explosions around the target, one after the other. */
typedef struct FireFuryBurst {
    EgoTask task;
    u8 pad018[8];
    EgoNdPart parts[4];         /* 0x020 */
    EgoVec positions[4];        /* 0x420 */
    EgoVec scales[4];           /* 0x4E0 */
    EgoVec center;              /* 0x5A0 */
    EgoStdMat transforms[4];    /* 0x5D0 */
    float time;                 /* 0xB10 seconds */
    float size;                 /* 0xB14 */
    int index;                  /* 0xB18 next explosion */
    int state;                  /* 0xB1C */
    EgoChr *target;             /* 0xB20 */
    EgoSe se;                   /* 0xB24 */
} FireFuryBurst;

extern int g_caster_id;
extern EgoStdMat g_root_mat;         /* world */
extern EgoNode g_scene_root;           /* parent of the transforms */

extern void fire_fury_burst_task(EgoTaskCall *call);

#endif
