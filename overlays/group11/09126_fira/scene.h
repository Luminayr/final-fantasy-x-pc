#ifndef FFX_FIRA_SCENE_H
#define FFX_FIRA_SCENE_H

#include "shared/ego/objects.h"

/* Ground targets get a second particle at t=0.25, below the aim point. */
typedef struct {
    EgoTask task;              /* 0x000 */
    u8 pad18[8];
    EgoNdPart particles[2];    /* 0x020 */
    EgoVec positions[2];       /* 0x220 */
    EgoVec scales[2];          /* 0x280 */
    EgoStdMat transforms[2];   /* 0x2E0 */
    float elapsed;             /* 0x580, seconds */
    u16 state;                 /* 0x584 */
} FiraScene;


void fira_single_task(EgoTaskCall *task);
void fira_multi_task(EgoTaskCall *task);

#endif
