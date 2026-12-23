#ifndef FFX_ABM_VU0_H
#define FFX_ABM_VU0_H

/* VU0/MMI helpers of the sphere grid drawing (abmap, ei_258140, ei_260A70). More of them, used by overlays as well, are in vu0.h. */

#include "ffx/types.h"
#include "vu0.h"

/* ---- projection ---- */

/*   VU0_ABM_LOAD_PRODUCT(m, a)             $vf28-$vf31 = m * a, the matrix of VU0_ABM_XFORM_XY4
 *   VU0_ABM_MUL_MATRIX_SPLIT(dst, m, a)    dst = m * a, VU0_ABM_MUL_MATRIX in single statements
 *   VU0_ABM_PERSP_DIV_TO(dst, src, w)      dst = (src.xyz / w, src.w), w a float or its raw bits
 *   VU0_ABM_PERSP_DIV_V1(p, w)             p.xyz /= w, w a float that passes through $v1
 *   VU0_ABM_PERSP_DIV_TMP(p, w, tmp)       the same through the u32 variable tmp
 *   VU0_ABM_PERSP_DIV_Q(p, bits, q)        p.xyzw /= w and q = 1 / w, both as raw bits, in single statements
 *   VU0_ABM_FTOI4_XY(dst, src), _SRC_FIRST dst.xy = 28.4 fixed point of src.xy; dst.zw is left over and nobody reads it
 *   VU0_ABM_SCALE_ST(dst, src, k)          dst.xyz = src.xyz * k, dst.w = src.w, k a float or its raw bits. _DST_LAST has another
 *                                          operand order for the compiler, _SPLIT is the same in several statements */
#define VU0_ABM_MUL_MATRIX_SPLIT(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define VU0_ABM_LOAD_PRODUCT(m, a) vu0m_mul_matrix(&vu0_regs.vf[28], m, a)
#define VU0_ABM_PERSP_DIV_TO(dst, src, w) vu0m_scale(dst, src, vu0m_div(1.0f, VU0M_RAW(w)), 3)
#define VU0_ABM_PERSP_DIV_V1(p, w) VU0_ABM_PERSP_DIV_TO(p, p, w)
#define VU0_ABM_PERSP_DIV_TMP(p, w, tmp) VU0_ABM_PERSP_DIV_TO(p, p, w)
#define VU0_ABM_PERSP_DIV_Q(p, bits, q) (VU0M_SET_RAW(q, vu0m_div(1.0f, VU0M_RAW(bits))), vu0m_scale(p, p, VU0M_RAW(q), 4))
#define VU0_ABM_FTOI4_XY(dst, src) vu0m_store(dst, vu0m_ftoiv(vu0m_load(src), 4, 2))
#define VU0_ABM_FTOI4_XY_SRC_FIRST(dst, src) VU0_ABM_FTOI4_XY(dst, src)
#define VU0_ABM_SCALE_ST(dst, src, k) vu0m_scale(dst, src, VU0M_RAW(k), 3)
#define VU0_ABM_SCALE_ST_DST_LAST(dst, src, k) VU0_ABM_SCALE_ST(dst, src, k)
#define VU0_ABM_SCALE_ST_SPLIT(dst, src, k) VU0_ABM_SCALE_ST(dst, src, k)

/* ---- lengths ---- */

/*   VU0_ABM_LENGTH_XYZ(len, v)             len = |v.xyz|, a float ($vf10)
 *   VU0_ABM_NORMALIZE_XYZ(len, v), _SPLIT  len = |v.xyz| as raw bits, v.xyz /= len; v.w is left over ($vf8-$vf10). _SPLIT is the same
 *                                          in single statements
 *   VU0_ABM_SQRT_SPLIT(out, in)            out = square root of in, both floats, in two statements ($vf2) */
#define VU0_ABM_LENGTH_XYZ(len, v) VU0M_SET_RAW(len, vu0m_len3v(vu0m_load(v)))
#define VU0_ABM_NORMALIZE_XYZ(len, v) (VU0_ABM_LENGTH_XYZ(len, v), vu0m_store(v, vu0m_normalizev(vu0m_load(v))))
#define VU0_ABM_NORMALIZE_XYZ_SPLIT(len, v) VU0_ABM_NORMALIZE_XYZ(len, v)
#define VU0_ABM_SQRT_SPLIT(out, in) ((out) = vu0m_sqrt(in))

/* ---- visibility: flag & 0xC0 is not 0 when a point is at or beyond a limit (0x40: a difference is 0, 0x80: one is negative) ---- */

/* A limit pair is a u64 of two floats, x in the low half.
 *   VU0_ABM_SET_LOW(pair), _CLEAR_LOW()    lower limit in $vf4 = pair, or 0
 *   VU0_ABM_LOAD_LIMITS(lo, hi)            both limits from memory ($vf4, $vf5)
 *   VU0_ABM_CLIP_XY(flag, p, hi)           p.xy against $vf4 and hi, and p.w against $vf4 (use with 0)
 *   VU0_ABM_RANGE_XY(flag, p, hi)          p.xy against $vf4 and hi
 *   VU0_ABM_RANGE_XY4(flag, a, b, c, d, hi)  the same for four points at once
 *   VU0_ABM_ON_SCREEN(flag, p, c)          p.xy against the visible part of the screen, in single statements; c is a u64 variable */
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

/* An int on the EE, where it lives in a 128-bit register */
typedef u_long128 AbmWeight4;

/*   MMI_ABM_SPLAT(w4, tmp, v), _V          w4 = v in four words, by way of tmp; _V keeps its place
 *   MMI_ABM_COLOR_SCALE_BY(k, c)           k = the four bytes of the word c, each (byte * k) >> 7; k comes in as the weight
 *                                          and leaves as the colour, c is overwritten */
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
#define MMI_ABM_SPLAT_V(w4, tmp, v) MMI_ABM_SPLAT(w4, tmp, v)
#define MMI_ABM_COLOR_SCALE_BY(k, c) ((k) = vu0m_scale_u8x4(c, (s16)(k)))

#endif /* FFX_ABM_VU0_H */
