#include "common.h"

float ratio_clamped_inv(int value, int max)
{
    if (value <= 0) {
        return 1.0f;
    }
    if (value >= max) {
        return 0.0f;
    }
    return (float)(max - value) / (float)max;
}
