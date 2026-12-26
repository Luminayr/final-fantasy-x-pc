#ifndef FFX_CAMERA_KEYFRAME_H
#define FFX_CAMERA_KEYFRAME_H

#include "scene_camera.h"

/* 09559, 09655, 09711, 09712: one view of the camera script (09563 has a longer version of its own).
 * Without `curve` depth goes straight from its first value to the second. */
typedef struct CameraKeyframe {
    CameraPoint *eyePoints;
    int eyeCount;
    CameraPoint *refPoints;     /* 0x08 */
    int refCount;
    float *curve;               /* 0x10 */
    float depth[2];             /* 0x14 */
    float roll[2];              /* 0x1C */
    int endFrame;               /* 0x24 */
} CameraKeyframe;


#endif
