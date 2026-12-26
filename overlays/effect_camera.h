#ifndef FFX_EFFECT_CAMERA_H
#define FFX_EFFECT_CAMERA_H

#include "common.h"
#include "effect_motion_types.h"

/* Interpolator of a vector (effect_camera_track_... functions). */
typedef struct EffectTrack {
    EffectVec from;     /* 0x00 */
    EffectVec to;       /* 0x10 */
    float *src;     /* 0x20 key table */
    struct EffectVec *ref; /* 0x24 orbit: the other point of the camera */
    float *arg;     /* 0x28 five values of the time curve, for curve_blend_5pt */
    float pos;      /* 0x2C */
    float step;     /* 0x30 */
    int total;      /* 0x34 frames left */
    int count;      /* 0x38 */
    int type;       /* 0x3C */
} EffectTrack;

typedef struct EffectRamp {
    float *table;   /* 0x00 key table */
    float a;        /* 0x04 roll: end angle, unwrapped from the start; depth: start value; table position */
    float b;        /* 0x08 roll: start angle; depth: step; position step */
    float end;      /* 0x0C final value */
    int left;       /* 0x10 ticks left */
    int len;        /* 0x14 ticks total / table length */
    int type;       /* 0x18 roll: enum CameraRollMode; depth: 0 still, 1 table */
} EffectRamp;

typedef struct {
    float amplitude1, amplitude0;   /* for the position and for the target */
    int samples1, samples0;
} EffectCameraShake;

/* Each of the three slots holds both MsCameraSetRect vectors (1 then 0).
 * The two vector tracks are followed by the roll and screen depth ramps. */
typedef struct EffectCamera {
    union {
        float m[4][4];
        EffectVec row[4];
        u_long128 q[4];
    } transform;
    float unk40, unk44, roll;
    u32 pad4C;
    EffectVec position, target;   /* 0x50, 0x60: where the camera is and what it looks at */
    EffectTrack track[2];         /* 0x70 */
    EffectRamp ramp[2];           /* 0xF0 */
    EffectCameraShake shake;      /* 0x128 */
    u32 pad138;
    float screenDepth;        /* 0x13C */
    int active;
    u8 shakeMode, unk145;
    s8 useTransform;
    u8 pad147[9];
} EffectCamera;

#endif
