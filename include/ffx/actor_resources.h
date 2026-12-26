#ifndef FFX_ACTOR_RESOURCES_H
#define FFX_ACTOR_RESOURCES_H

/* Five functions of atel about the camera matrix, the water, the sound table and the footsteps of an actor. */

#include "common.h"

int AtelClearCameraMatrixFlag(void);
void Snd3dFootRequest(Snd3dWork *work, int b, int c);
int AtelGetInWater(void);
AtelSoundTable *AtelGetBinHdrSoundTable(ScrBlobQ *p);
void Atel_SetEventWaterFlag(int v);

#endif
