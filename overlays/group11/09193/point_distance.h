#ifndef FFX_09193_POINT_DISTANCE_H
#define FFX_09193_POINT_DISTANCE_H

#include "vu0.h"

/* The caller passes two aligned vectors. The planar variant omits the Y lane. */
static __inline__ float pointDistance(void *a, void *b, int includeY)
{
    Vu0Vec d = vu0m_subv(vu0m_load(a), vu0m_load(b), 4);

    if (!includeY) {
        d.f[1] = 0.0f;
    }
    return vu0m_len3v(d);
}

#endif
