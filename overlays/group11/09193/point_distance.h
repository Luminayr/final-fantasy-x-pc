#ifndef FFX_09193_POINT_DISTANCE_H
#define FFX_09193_POINT_DISTANCE_H

#include "vu0.h"

/* The caller passes two aligned vectors. The planar variant omits the Y lane. */
static __inline__ float pointDistance(void *a, void *b, int includeY)
{
    Vu0Vec d = vu0m_subv(vu0m_load(a), vu0m_load(b), 4);
    float result = vu0m_fmul(d.f[0], d.f[0]);

    if (includeY) {
        result = vu0m_fadd(result, vu0m_fmul(d.f[1], d.f[1]));
    }
    result = vu0m_sqrt(vu0m_fadd(result, vu0m_fmul(d.f[2], d.f[2])));
    return result;
}

#endif
