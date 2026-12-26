#ifndef FFX_SCREEN_PROJECTION_H
#define FFX_SCREEN_PROJECTION_H

#include "common.h"

/* ScreenProjection.mode: the point that is projected. */
enum ScreenProjectionMode {
    PROJECTION_OFF = 0,
    PROJECTION_TARGET = 1,          /* `target`: kind of position of the actor */
    PROJECTION_BONE = 2,            /* `target`: bone of the actor */
    PROJECTION_BONE_OFFSET = 3,     /* the same with `offset` */
    PROJECTION_CAMERA_TARGET = 4,   /* the point a camera looks at; `target`: its index */
    PROJECTION_CALLBACK = 5         /* `project` does it */
};

typedef struct ScreenProjection ScreenProjection;
struct ScreenProjection {
    u8 pad00[0xE0];
    float offset[4];
    u8 rgba[4];
    void (*project)(ScreenProjection *);  /* 0xF4, mode 5 */
    float params[3];     /* zoom blur: scale at the start, on the way (quadratic Bezier curve) and at the end */
    u8 pad104[0xC];
    int w110;            /* zoom blur: frames before it starts */
    int screenX, screenY;
    int actor;
    int target;          /* camera index in mode 4 */
    s16 mode;            /* 0x124 */
    u8 pad126[0x1A];
};

#endif
