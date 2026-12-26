/* Effect 09478 (Zanmato): scales a matrix, and moves an angle by a full turn so that it lies next to another one. */
#include "common.h"
#include "p8_math.h"

extern void sceVu0ScaleVectorXYZ(void *, void *, float);

void mtx_scale_xyz(u8 *mtx, float scale) {
    sceVu0ScaleVectorXYZ(mtx, mtx, scale);
    sceVu0ScaleVectorXYZ(mtx + 16, mtx + 16, scale);
    sceVu0ScaleVectorXYZ(mtx + 32, mtx + 32, scale);
}

float angle_unwrap_signed(float reference, float angle) {
    if (reference < 0.0f) {
        if (angle > 0.0f && angle - reference > PI) {
            angle = -PI - (PI - angle);
        }
    } else if (angle < 0.0f) {
        if (reference - angle > PI) {
            angle = (angle + PI) + PI;
        }
    }
    return angle;
}

float angle_unwrap_near(float reference, float angle) {
    if (angle < reference) {
        reference -= angle;
        if (reference > PI) {
            reference = angle + TWO_PI;
        } else {
            reference = angle;
        }
    } else {
        reference = angle - reference;
        if (reference > PI) {
            reference = angle - TWO_PI;
        } else {
            reference = angle;
        }
    }
    return reference;
}
