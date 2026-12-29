#ifndef FFX_OPF_VU0_H
#define FFX_OPF_VU0_H

/* VU0 and MMI helpers of the position commands (opf_2B0FC0.c) */
#include "vu0.h"
#include "ffx/op_trail.h"

/* sub->pos = sub->params[1] / 16, four lanes, and ret = pc. The copy is part of the original block. */
#define OPF_POS_FROM_PARAM(ret, sub, pc) (vu0m_scale((sub)->pos, (sub)->params[1].xyz, 1.0f / 16.0f, 4), (ret) = (pc))

/* OPF_LOAD_FTOI0(i, f)  i = (int)f for a float f in memory. As in OPP_LOAD_FTOI0 (opp_vu0.h) the block of the original loads f itself:
 *                       the address of eff_sin_t follows it, and with a separate load the compiler puts that address in front.
 * OPF_SQRT(r, x)        r = sqrt(x), float variables, the bits go through $2.
 *                       DEBT(REG): r is only a result, but "+f" makes it an input too, so that it lives from the start of the
 *                       function. This explains why the original keeps it in a saved register ($f20) although no call follows. */
#define OPF_LOAD_FTOI0(i, f) ((i) = vu0m_ftoi(f))
#define OPF_SQRT(r, x) ((r) = vu0m_sqrt(x))

/* The x, y and z of a vector q in a 128-bit variable: OPF_STORE_XY stores the first two at base + offset (a constant),
 * OPF_GET_Z gives the bits of the third (_APART: in another register than q). The compiler cannot take a part of such a variable in C. */
#define OPF_STORE_XY(base, offset, q) __builtin_memcpy((u8 *)(base) + (offset), &(q), 8)
#define OPF_GET_Z(z, q) __builtin_memcpy(&(z), (const u8 *)&(q) + 8, 4)
#define OPF_GET_Z_APART(z, q) OPF_GET_Z(z, q)

#endif /* FFX_OPF_VU0_H */
