#ifndef FFX_ANIMA_SCENE_H
#define FFX_ANIMA_SCENE_H

#include "scene_translation.h"

/* The two clocks of the camera of Anima's summon, in seconds. The start sets both to 0; the shots that are timed set
 * stateTime to 0 again. */
typedef struct {
    EgoTask task;
    float time;
    float stateTime;
} AnimaCameraTask;

/* A second camera whose picture is laid over the whole screen (Sg_AccSetAlpha) for 40 frames and then fades, when
 * Anima plays motion 0xB8 (09196). Both points follow the same rotating frame. */
typedef struct {
    EgoTask task;
    int timer;                     /* 0x018 */
    int state;
    int cameraId;                  /* 0x020 */
    EgoVec *eye;
    EgoVec *target;
    EgoStdMat *parent;
    SceneTranslation eyePoint;     /* 0x030 */
    SceneTranslation targetPoint;  /* 0x080 */
    EgoVec position;               /* 0x0D0 */
    EgoVec scale;                  /* 0x100 */
    EgoIVec rotation;              /* 0x130 */
    EgoStdMat frame;               /* 0x160 */
} AnimaViewport;


#endif
