#ifndef FFX_ANIMA_EVENT_CAMERA_H
#define FFX_ANIMA_EVENT_CAMERA_H

#include "shared/ego/math/cam_mat.h"
#include "shared/ego/camera/screen_blur.h"
#include "shared/draw/blur/blur_node.h"
#include "shared/light/model_light_fade.h"

typedef struct AnimaEventCamera {
    EgoTask task;
    float elapsed, phaseTime;
    u32 frames;                   /* 0x020 */
    float shakeScale;
    float weight;
    u8 pad2C[4];
    EgoStdMat target;             /* 0x030 */
    EgoStdMat eye;                /* 0x180 */
    EgoIVec rotation;             /* 0x2D0 */
    EgoIVec rotationStep;
    EgoVec eyeOffset;             /* 0x330 */
    EgoVec targetOffset;          /* 0x360 */
    EgdBlur blur;                 /* 0x390 */
} AnimaEventCamera;

extern EgoCamMat g_camera_mat;
extern ModelLight g_bg_light;
extern BlurNode g_screen_blur;


#endif
