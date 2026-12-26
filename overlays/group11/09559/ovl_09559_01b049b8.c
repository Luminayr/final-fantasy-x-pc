/* Effect 09559 (Delta Attack): scales the three axes of a matrix; the position stays as it is. */
#include "common.h"
#include "ovl_resident.h"

void mtx_scale_3x3(float (*dst)[4], float (*src)[4], float scale) {
    sceVu0ScaleVector(dst[0], src[0], scale);
    sceVu0ScaleVector(dst[1], src[1], scale);
    sceVu0ScaleVector(dst[2], src[2], scale);
}
