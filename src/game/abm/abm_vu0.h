#ifndef FFX_ABM_VU0_H
#define FFX_ABM_VU0_H

/* VU0/MMI helpers of the sphere grid drawing (abmap, abmap_data, abmap_main). More of them, used by overlays as well, are in vu0.h. */

#include "ffx/types.h"
#include "vu0.h"

/* EE quadword copies of vectors and colours. Use 1-byte alignment so x86-64 emits
 * movups/movdqu rather than faulting movaps/movdqa on LP64-shifted struct fields. */
typedef unsigned int AbmUnalignedQword __attribute__((mode(TI), aligned(1)));
#define ABM_QUAD(ptr) (*(AbmUnalignedQword *)(ptr))

/* ---- projection ---- */

/*   VU0_ABM_LOAD_PRODUCT(m, a)             $vf28-$vf31 = m * a, the matrix of VU0_ABM_XFORM_XY4
 *   VU0_ABM_MUL_MATRIX_SPLIT(dst, m, a)    dst = m * a, VU0_ABM_MUL_MATRIX in seven blocks: both loads, four rows, the store
 *   VU0_ABM_MUL_MATRIX_PAIRED_XY(dst,m,a) same product with the first two rows in one block for early Sphere Grid labels
 *   VU0_ABM_PERSP_DIV_TO(dst, src, w)      dst = (src.xyz / w, src.w), w a float or its raw bits
 *   VU0_ABM_PERSP_DIV_Q(p, w, q)           p.xyzw /= w and q = 1 / w, each a float or its raw bits
 *   VU0_ABM_FTOI4_XY(dst, src), _SRC_FIRST dst.xy = 28.4 fixed point of src.xy; dst.zw is left over and nobody reads it
 *   VU0_ABM_SCALE_ST(dst, src, k)          dst.xyz = src.xyz * k, dst.w = src.w, k a float or its raw bits */
#define VU0_ABM_MUL_MATRIX_SPLIT(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define VU0_ABM_MUL_MATRIX_PAIRED_XY(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define VU0_ABM_LOAD_PRODUCT(m, a) vu0m_mul_matrix(&vu0_regs.vf[28], m, a)
#define VU0_ABM_PERSP_DIV_TO(dst, src, w) vu0m_scale(dst, src, vu0m_div(1.0f, VU0M_RAW(w)), 3)
#define VU0_ABM_PERSP_DIV_Q(p, w, q) (VU0M_SET_RAW(q, vu0m_div(1.0f, VU0M_RAW(w))), vu0m_scale(p, p, VU0M_RAW(q), 4))
#define VU0_ABM_FTOI4_XY(dst, src) vu0m_store(dst, vu0m_ftoiv(vu0m_load(src), 4, 2))
#define VU0_ABM_FTOI4_XY_SRC_FIRST(dst, src) VU0_ABM_FTOI4_XY(dst, src)
#define VU0_ABM_SCALE_ST(dst, src, k) vu0m_scale(dst, src, VU0M_RAW(k), 3)

/* ---- lengths ---- */

/*   VU0_ABM_LENGTH_XYZ(len, v)             len = |v.xyz|, a float ($vf10)
 *   VU0_ABM_NORMALIZE_XYZ(len, v)          len = |v.xyz|, a float (or its bits in a u32), v.xyz /= len; v.w is left over
 *                                          ($vf8-$vf10). v is one operand for the load and one for the store: the registers
 *                                          that gcc takes behind the block depend on it
 *   VU0_ABM_SQRT_SPLIT(out, in)            out = square root of in, both floats, in two statements ($vf2) */
#define VU0_ABM_LENGTH_XYZ(len, v) VU0M_SET_RAW(len, vu0m_len3v(vu0m_load(v)))
#define VU0_ABM_NORMALIZE_XYZ(len, v) (VU0_ABM_LENGTH_XYZ(len, v), vu0m_store(v, vu0m_normalizev(vu0m_load(v))))
#define VU0_ABM_SQRT_SPLIT(out, in) ((out) = vu0m_sqrt(in))

/* ---- visibility: flag & 0xC0 is not 0 when a point is at or beyond a limit (0x40: a difference is 0, 0x80: one is negative) ---- */

/* A limit pair is a u64 of two floats, x in the low half.
 *   VU0_ABM_SET_LOW(pair), _CLEAR_LOW()    lower limit in $vf4 = pair, or 0
 *   VU0_ABM_LOAD_LIMITS(lo, hi)            both limits from memory ($vf4, $vf5)
 *   VU0_ABM_CLIP_XY(flag, p, hi)           p.xy against $vf4 and hi, and p.w against $vf4 (use with 0)
 *   VU0_ABM_RANGE_XY(flag, p, hi)          p.xy against $vf4 and hi
 *   VU0_ABM_RANGE_XY4(flag, a, b, c, d, hi)  the same for four points at once
 *   VU0_ABM_ON_SCREEN(flag, p, c)          p.xy against the visible part of the screen; c is a u64 variable */
#define ABM_SCREEN_LOW 0x44E0000044D80000ULL  /* 1728, 1792 */
#define ABM_SCREEN_HIGH 0x4510000045140000ULL /* 2368, 2304 */
static inline Vu0Vec vu0m_pair(u64 pair)
{
    Vu0Vec v = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);

    __builtin_memcpy(&v, &pair, 8);
    return v;
}
static inline u32 vu0m_sign_flags(float f)
{
    return f == 0.0f ? 0x40 : f < 0.0f ? 0x80 : 0;
}
static inline u32 vu0m_range_xy(const void *p, u64 high)
{
    Vu0Vec v = vu0m_load(p), lo = vu0_regs.vf[4], hi = vu0m_pair(high);

    return vu0m_sign_flags(v.f[0] - lo.f[0]) | vu0m_sign_flags(v.f[1] - lo.f[1]) |
           vu0m_sign_flags(hi.f[0] - v.f[0]) | vu0m_sign_flags(hi.f[1] - v.f[1]);
}
#define VU0_ABM_SET_LOW(pair) (vu0_regs.vf[4] = vu0m_pair(pair))
#define VU0_ABM_CLEAR_LOW() VU0_ABM_SET_LOW(0)
#define VU0_ABM_LOAD_LIMITS(lo, hi) (vu0_regs.vf[4] = vu0m_load(lo), vu0_regs.vf[5] = vu0m_load(hi))
#define VU0_ABM_CLIP_XY(flag, p, hi) \
    ((flag) = vu0m_range_xy(p, hi) | vu0m_sign_flags(vu0m_load(p).f[3] - vu0_regs.vf[4].f[3]))
#define VU0_ABM_RANGE_XY(flag, p, hi) ((flag) = vu0m_range_xy(p, hi))
#define VU0_ABM_RANGE_XY4(flag, a, b, c, d, hi) \
    ((flag) = vu0m_range_xy(a, hi) | vu0m_range_xy(b, hi) | vu0m_range_xy(c, hi) | vu0m_range_xy(d, hi))
#define VU0_ABM_ON_SCREEN(flag, p, c) (VU0_ABM_SET_LOW(ABM_SCREEN_LOW), VU0_ABM_RANGE_XY(flag, p, ABM_SCREEN_HIGH))

/* ---- colours: a weight is a number 0..128, repeated in the four words of a 128-bit value ---- */

/*   MMI_ABM_SPLAT(w4, tmp, v)          w4 = v in four words, by way of tmp
 *   MMI_ABM_SPLAT_V(w4, v)             the same in one block, which keeps its place
 *   MMI_ABM_COLOR_SCALE_BY(k, c)       k = the four bytes of the word c, each (byte * k) >> 7; k comes in as the weight
 *                                      and leaves as the colour
 * DEBT(FAKE): the block unpacks c in its own register but declares it as an input only. No honest form can give the original
 * registers: C itself has to load c (the original addu takes its operands in the order of a C array access, a load inside the
 * block swaps them, 1 off), and the block may name k only twice, while c as a second output makes gcc count k twice (23 to
 * 29 off; separate blocks 9). The only user does not read c again. */
static inline Vu0Vec vu0m_splat_word(u32 v)
{
    Vu0Vec w;

    w.u[0] = w.u[1] = w.u[2] = w.u[3] = v;
    return w;
}
static inline u32 vu0m_scale_u8x4(u32 bytes, s16 k)
{
    Vu0Vec v = vu0m_unpack_u8x4(bytes);
    int i;

    for (i = 0; i < 4; i++) {
        v.u[i] = v.u[i] * (u32)(s32)k >> 7;
    }
    return vu0m_pack_u8x4(v);
}
#define MMI_ABM_SPLAT(w4, tmp, v) VU0M_SET_VEC(w4, vu0m_splat_word(v))
#define MMI_ABM_SPLAT_V(w4, v) VU0M_SET_VEC(w4, vu0m_splat_word(v))
#define MMI_ABM_COLOR_SCALE_BY(k, c) ((k) = vu0m_scale_u8x4(c, (s16)(k)))

#endif /* FFX_ABM_VU0_H */
