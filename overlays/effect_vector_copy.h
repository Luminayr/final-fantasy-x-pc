#ifndef FFX_EFFECT_VECTOR_COPY_H
#define FFX_EFFECT_VECTOR_COPY_H

#include "common.h"

static __inline__ void copyEffectVector(u_long128 *dst, const u_long128 *src)
{

    u_long128 value = *src;
    *dst = value;
}

#endif
