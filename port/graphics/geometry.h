#ifndef FFX_GEOMETRY_H
#define FFX_GEOMETRY_H

#include "vu1.h"

static inline F4 direction(const F4 *m, F4 p)
{
    p = vuFinite(p);
    F4 v = vuFinite(m[0]) * p[0];

    v += vuFinite(m[1]) * p[1];
    return v + vuFinite(m[2]) * p[2];
}

static inline F4 transform(const F4 *m, F4 p)
{
    return direction(m, p) + vuFinite(m[3]) * finite1(p[3]);
}

#endif
