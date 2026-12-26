#ifndef FFX_OPF_VU0_H
#define FFX_OPF_VU0_H

/* VU0 and MMI helpers of the position commands (opf_2B0FC0.c) */
#include "vu0.h"
#include "ffx/op_trail.h"

/* sub->pos = sub->params[1] / 16, four lanes, and ret = pc. The copy is part of the original block.
 * In: sub, pc. Out: the position of the slot, ret.
 * Offsets from params[0], which is at 0x30: ScriptSub 0x10 params[1], 0x60 pos.
 * DEBT(REG): an early clobber the text does not need (opf_normal, 4 instructions off without it) */
#define OPF_POS_FROM_PARAM(ret, sub, pc) (vu0m_scale((sub)->pos, (sub)->params[1].xyz, 1.0f / 16.0f, 4), (ret) = (pc))

/* OPF_LOAD_FTOI0(result, value)  result = (int)value for a float in memory. As in OPP_LOAD_FTOI0 (opp_vu0.h) the block of the original
 *                       loads it itself: the address of eff_sin_t follows it, and with a separate load the compiler puts that
 *                       address in front.
 *                       In: value, a float in memory. Out: result, an integer variable.
 * OPF_SQRT(r, value)    r = sqrt(value), float variables, the bits go through $2.
 *                       DEBT(REG): r is only a result, but "+f" makes it an input too, so that it lives from the start of the
 *                       function. This explains why the original keeps it in a saved register ($f20) although no call follows.
 *                       In: value. Out: r. The .word is vsqrt Q, $vf31x.
 * No structure offsets. */
#define OPF_LOAD_FTOI0(result, value) ((result) = vu0m_ftoi(value))
#define OPF_SQRT(r, value) ((r) = vu0m_sqrt(value))

/* The x, y and z of a vector in a 128-bit variable: OPF_STORE_XY stores the first two at base + offset (a constant),
 * OPF_GET_Z gives the bits of the third (_APART: in another register than vector). The compiler cannot take a part of such a variable in C.
 * In: vector, a u_long128; base, offset. Out: eight bytes in memory, or z, a u32. No structure offsets: the caller gives them.
 * DEBT(REG): OPF_GET_Z_APART has an early clobber that the text does not need (opf_sph, 2 instructions off without it) */
#define OPF_STORE_XY(base, offset, vector) __builtin_memcpy((u8 *)(base) + (offset), &(vector), 8)
#define OPF_GET_Z(z, vector) __builtin_memcpy(&(z), (const u8 *)&(vector) + 8, 4)
#define OPF_GET_Z_APART(z, vector) OPF_GET_Z(z, vector)

#endif /* FFX_OPF_VU0_H */
