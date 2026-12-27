#ifndef FFX_INTERP_H
#define FFX_INTERP_H

#include <stdint.h>

/* Sub-frame camera & character transform history with automatic scene-cut detection.
 * Used when high-refresh presentation & interpolation are enabled; inert when off. */
void ffxInterpRecordCamera(const float cam[4][4], unsigned int frame);
void ffxInterpRecordCharacter(uintptr_t key, const float screen[4][4], const float clip[4][4], unsigned int frame);
int ffxInterpGetCamera(float out[4][4], float alpha);
int ffxInterpGetCharacter(uintptr_t key, float outScreen[4][4], float outClip[4][4], float alpha);
void ffxInterpFrameMotion(float *flowX, float *flowY, int *cut);
void ffxInterpReset(void);

#endif
