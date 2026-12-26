#ifndef FFX_P8_MATH_H
#define FFX_P8_MATH_H

#include "vector_ops.h"

#define PI 3.1415927f
#define TWO_PI 6.2831855f
#define HALF_PI 1.5707964f

/* Turns an angle by delta and keeps it between -pi and pi. */
static inline void wrap_angle(float *angle, float delta) {
    float a = *angle + delta;
    if (a > PI) {
        a -= TWO_PI;
    } else if (a < -PI) {
        a += TWO_PI;
    }
    *angle = a;
}

/* The same angle between -pi and pi. */
static inline float wrapped_angle(float angle) {
    if (angle > PI) {
        angle -= TWO_PI;
    } else if (angle < -PI) {
        angle += TWO_PI;
    }
    return angle;
}

/* From a (t = 0) to b (t = 1), between -pi and pi. */
static inline float lerp_ang(float a, float b, float t) {
    float r = a * (1.0f - t) + b * t;
    if (r > PI) {
        r -= TWO_PI;
    } else if (r < -PI) {
        r += TWO_PI;
    }
    return r;
}

/* Level of a fade with `left` frames to go: from `from` (left = duration) to `to` (left = 0). */
static inline int fade_level(int from, int to, int left, int duration) {
    return (left * from + (duration - left) * to) / duration;
}

/* Point between two positions: t counts down from 1 (from) to 0 (to). */
static inline void lerp_vec(void *dst, float *from, float *to, float t) {
    float v[4];
    float u = 1.0f - t;
    int i;
    for (i = 0; i < 3; i++) {
        v[i] = to[i] * u + from[i] * t;
    }
    v[3] = 1.0f;
    copy_vec(dst, v);
}

#endif
