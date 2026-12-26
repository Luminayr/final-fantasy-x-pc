#include "common.h"

float ratio_clamped(int value, int max)
{
    if (value <= 0) {
        return 0.0f;
    }
    if (value >= max) {
        return 1.0f;
    }
    return (float)value / (float)max;
}
