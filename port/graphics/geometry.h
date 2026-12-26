#ifndef FFX_GEOMETRY_H
#define FFX_GEOMETRY_H

#include "geometry_math.h"

static inline F4 direction(const F4 *m, F4 p)
{
    p = finite4(p);
    F4 v = finite4(m[0]) * p[0];

    v += finite4(m[1]) * p[1];
    return v + finite4(m[2]) * p[2];
}

static inline F4 transform(const F4 *m, F4 p)
{
    return direction(m, p) + finite4(m[3]) * finite1(p[3]);
}

#endif
