#ifndef FFX_CAMERA_COMMANDS_H
#define FFX_CAMERA_COMMANDS_H

#include "common.h"

typedef struct {
    void *object;
    void *parent;
    float distance;
} CameraInit;

typedef struct {
    void *object;
    s32 angle;
} CameraAngle;

typedef struct {
    void *object;
    const float *position;
} CameraPosition;

/* The two sources of an EgoCam (ego_cam_type.h): EgoCam_visit copies the vectors of these nodes to eyeGoal (0x30) and
 * targetGoal (0x50) every frame. */
typedef struct {
    u8 pad00[0x128];
    void *vector30Source;
    void *vector50Source;
    u32 flags;
} CameraTargetState;

typedef struct {
    void *object;
    void *target;
} CameraTarget;

typedef struct {
    void *object;
    const float *vector;
} CameraVectorCommand;

typedef struct {
    void *object;
    float value;
} CameraValue;

typedef struct {
    void *object;
    float *vector;
    float rate;
} CameraVectorBlend;

typedef struct {
    void *object;
    float distance;
    float rate;
    u32 mode;
} CameraRange;

typedef struct {
    void *object;
    u32 shift;
    u32 set;
} CameraFlag;

/* How the camera turns to the angles (angleMode of EgoCam). 0: the rest is multiplied by the rate every frame, 1: the
 * rate is taken off it. An enum, as its store is not kept in order with those of the s32 angles. */
enum CameraOrbitMode {
    CAMERA_ORBIT_DAMPED = 0,
    CAMERA_ORBIT_STEADY = 1
};

typedef struct {
    void *object;
    const s32 *angles;
    const float *rates;
    enum CameraOrbitMode mode;
} CameraAngularAxes;

typedef struct {
    void *object;
    const float *values;
    const float *rates;
    s32 mode;
} CameraLinearAxes;

#endif
