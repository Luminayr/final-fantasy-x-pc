#ifndef FFX_FIRE_BURST_SCENE_H
#define FFX_FIRE_BURST_SCENE_H

#include "shared/ego/effect_scheduler.h"

/* Four bursts share the starting position sampled from the target. */
typedef struct {
    EgoTask task;              /* 0x000 */
    u8 pad18[8];
    EgoNdPart particles[4];    /* 0x020 */
    EgoVec positions[4];       /* 0x420 */
    EgoVec basePos;            /* 0x4E0 */
    EgoVec scales[4];          /* 0x510 */
    EgoStdMat transforms[4];   /* 0x5D0 */
    float elapsed;             /* 0xB10, seconds */
    int nextBurst;             /* 0xB14 */
} FireBurstScene;


void fire_burst_task(EgoTaskCall *task);
void fire_burst_start(FireBurstScene *eff);

#endif
