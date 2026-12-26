#ifndef OVL_QWORD_H
#define OVL_QWORD_H

#include "common.h"
#include "ffx/int64.h"

typedef union {
    u_long128 q;
    u64 d[2];
    u32 w[4];
    float f[4];
} Qword;

#endif /* OVL_QWORD_H */
