#ifndef OVL_VECTOR_OPS_H
#define OVL_VECTOR_OPS_H

#include "vu0_overlay.h"

/* dst = src, a quadword through $a3 */
static __inline__ void copy_vec(void *dst, void *src) {
    MMI_COPY_VEC_A3(dst, src);
}

/* The same under a second name. */
static __inline__ void copy_vec4_a3(void *dst, void *src) {
    MMI_COPY_VEC_A3(dst, src);
}

#endif
