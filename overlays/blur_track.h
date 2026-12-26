#ifndef FFX_BLUR_TRACK_H
#define FFX_BLUR_TRACK_H

#include "common.h"

/* Blur of the screen: Sg_Blur gets a value that goes in a straight line from `start` to `end`. After the last frame
 * onFinish runs first, then bit 0 of `flags` is tested, so the callback can keep the task alive. */
typedef struct BlurTrack BlurTrack;
typedef void (*BlurFinish)(BlurTrack *);
struct BlurTrack {
    BlurFinish onFinish;
    int start, end;
    int delay;
    int remaining, duration;
    u16 flags;
};


static inline void ClearBlurCallback(BlurTrack *blur)
{
    __builtin_memset(&blur->onFinish, 0, sizeof(blur->onFinish));
}

#endif
