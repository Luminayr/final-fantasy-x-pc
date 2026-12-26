#ifndef FFX_COLOR_AND_SCALAR_FADE_H
#define FFX_COLOR_AND_SCALAR_FADE_H

#include "common.h"

/* Fade of a color and a scalar; the blur renderer uses the scalar as its zoom factor. Started with mode 0 it adds
 * a fixed step every frame. With another mode it goes a fraction of the remaining difference every frame. The mode
 * is kept in `flags`: in 09197 the whole word, in the other overlays bit 1, and there bit 0 says that the blur is
 * drawn. */
typedef struct {
    float currentColor[4];
    float targetColor[4];
    float colorDelta[4];
    float colorRate;
    float colorPhase;
    float scalarRate;
    float scalarPhase;
    float currentScalar;
    float targetScalar;
    float scalarDelta;
    u32 flags;
} ColorAndScalarChannels;

typedef struct {
    u8 pad00[0x20];
    ColorAndScalarChannels channels;
} ColorAndScalarTarget;

typedef struct {
    void *object;
    s32 mode;
    float colorRate;
    float scalarRate;
} ColorAndScalarFade;

#endif
