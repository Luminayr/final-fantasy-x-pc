/* Effect 09473 (Death): makes a vector one unit long and returns the length it had. */
#include "common.h"
#include "ovl_resident.h"

float vec3_normalize_len(float *v)
{
    double root = sqrt((double)(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
    float len = (float)root;
    if (len != 0.0f) {
        float inverse = 1.0f / len;
        v[0] *= inverse;
        v[1] *= inverse;
        v[2] *= inverse;
    }
    return len;
}
