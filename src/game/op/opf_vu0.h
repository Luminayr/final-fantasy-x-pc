#ifndef FFX_OPF_VU0_H
#define FFX_OPF_VU0_H

/* VU0 and MMI helpers of the position commands (opf_2B0FC0.c) */
#include "vu0.h"
#include "ffx/op_trail.h"

/* sub->pos = sub->params[1] / 16, four lanes, and ret = pc. The copy is part of the original block. */
#define OPF_POS_FROM_PARAM(ret, sub, pc) (vu0m_scale((sub)->pos, (sub)->params[1].xyz, 1.0f / 16.0f, 4), (ret) = (pc))

/* result.xyz = start.xyz + (end.xyz - start.xyz) * factor.x / 256 */
static inline u_long128 opf_lerp(const float *factor, const float *start, const float *end)
{
    u_long128 q;
    Vu0Vec from = vu0m_load(start), d = vu0m_subv(vu0m_load(end), from, 3);

    d = vu0m_addv(vu0m_scalev(vu0m_scalev(d, factor[0], 3), 1.0f / 256.0f, 3), from, 3);
    __builtin_memcpy(&q, &d, sizeof(q));
    return q;
}

/* The x, y and z of a vector q in a 128-bit variable: OPF_STORE_XY stores the first two at base + offset (a constant),
 * OPF_GET_Z gives the bits of the third (_APART: in another register than q). The compiler cannot take a part of such a variable in C. */
#define OPF_STORE_XY(base, offset, q) __builtin_memcpy((u8 *)(base) + (offset), &(q), 8)
#define OPF_GET_Z(z, q) __builtin_memcpy(&(z), (const u8 *)&(q) + 8, 4)
#define OPF_GET_Z_APART(z, q) OPF_GET_Z(z, q)

#endif /* FFX_OPF_VU0_H */
