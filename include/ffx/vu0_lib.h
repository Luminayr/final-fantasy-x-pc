#ifndef FFX_VU0_LIB_H
#define FFX_VU0_LIB_H

/* The bodies of the libvu0 functions (src/game/platform/ffx_2DCE38.c, sceVu0ApplyMatrix in ffx_2DC7D8.c): one helper per
 * function, because the original library functions are asm as a whole (docs/ASM_POLICY.md section 5).
 * In the order of the file: matrix products, cross and dot product, normalising, transposing, inverse of a rotation and
 * translation, quotient, blend, sums and products, copies, float <-> integer, unit matrix, limits, projection to the screen,
 * screen and clip tests.
 * A matrix is four rows of four floats and m * v is m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3] * v.w. */

#include "vu0.h"
#include "ffx/int64.h"

/* dst = m * v */
static inline void libvu0_apply_matrix(void *dst, const void *matrix, const void *src)
{
    vu0m_apply(dst, matrix, src);
}

/* dst = left * right, a loop over the rows of right */
static inline void libvu0_mul_matrix(void *dst, const void *left, const void *right)
{
    vu0m_mul_matrix(dst, left, right);
}

/* dst.xyz = lhs x rhs, dst.w = 0 */
static inline void libvu0_cross(void *dst, const void *lhs, const void *rhs)
{
    vu0m_store(dst, vu0m_crossv(vu0m_load(lhs), vu0m_load(rhs)));
}

/* dot product of the xyz, one statement per instruction */
static inline float libvu0_dot(const void *lhs, const void *rhs)
{
    return vu0m_dot3(lhs, rhs);
}

/* dst.xyz = src.xyz / |src.xyz|, dst.w = 0 */
static inline void libvu0_normalize(void *dst, const void *src)
{
    Vu0Vec v = vu0m_load(src);

    v = vu0m_scalev(v, vu0m_div(1.0f, vu0m_len3v(v)), 3);
    v.f[3] = 0.0f;
    vu0m_store(dst, v);
}

/* dst = transposed src */
static inline void libvu0_transpose(void *dst, const void *src)
{
    Vu0Vec in[4], out[4];
    int i, j;

    vu0m_load4(in, src);
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            out[i].u[j] = in[j].u[i];
        }
    }
    __builtin_memcpy(dst, out, sizeof(out));
}

/* inverse of a rotation and translation: the 3x3 part transposed, w of the first three rows 0,
 * dst[3] = (-(transposed * src[3].xyz), src[3].w) */
static inline void libvu0_inverse_rigid(void *dst, const void *src)
{
    Vu0Vec in[4], out[4], t;
    int i, j;

    vu0m_load4(in, src);
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            out[i].u[j] = in[j].u[i];
        }
        out[i].f[3] = 0.0f;
    }
    out[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);
    t = vu0m_vec(0.0f, 0.0f, 0.0f, in[3].f[3]);
    out[3] = vu0m_subv(t, vu0m_xform(out, in[3].f[0], in[3].f[1], in[3].f[2], 0.0f), 3);
    __builtin_memcpy(dst, out, sizeof(out));
}

/* dst = src / divisor on four lanes, and on xyz */
static inline void libvu0_div(void *dst, const void *src, float divisor)
{
    vu0m_scale(dst, src, vu0m_div(1.0f, divisor), 4);
}

static inline void libvu0_div_xyz(void *dst, const void *src, float divisor)
{
    vu0m_scale(dst, src, vu0m_div(1.0f, divisor), 3);
}

/* dst = lhs * weight + rhs * (1 - weight) on four lanes, and on xyz with dst.w = lhs.w */
static inline void libvu0_lerp(void *dst, const void *lhs, const void *rhs, float weight)
{
    Vu0Vec a = vu0m_load(lhs), b = vu0m_load(rhs);

    vu0m_store(dst, vu0m_addv(vu0m_scalev(a, weight, 4), vu0m_scalev(b, 1.0f - weight, 4), 4));
}

static inline void libvu0_lerp_xyz(void *dst, const void *lhs, const void *rhs, float weight)
{
    Vu0Vec a = vu0m_load(lhs), b = vu0m_load(rhs);

    vu0m_store(dst, vu0m_addv(vu0m_scalev(a, weight, 3), vu0m_scalev(b, 1.0f - weight, 3), 3));
}

/* dst = lhs + rhs, lhs - rhs, lhs * rhs, src * scale on four lanes */
static inline void libvu0_add(void *dst, const void *lhs, const void *rhs)
{
    vu0m_add(dst, lhs, rhs, 4);
}

static inline void libvu0_sub(void *dst, const void *lhs, const void *rhs)
{
    vu0m_sub(dst, lhs, rhs, 4);
}

static inline void libvu0_mul(void *dst, const void *lhs, const void *rhs)
{
    vu0m_mul(dst, lhs, rhs, 4);
}

static inline void libvu0_scale(void *dst, const void *src, float scale)
{
    vu0m_scale(dst, src, scale, 4);
}

/* dst.xyz = src.xyz * scale, dst.w = src.w */
static inline void libvu0_scale_xyz(void *dst, const void *src, float scale)
{
    vu0m_scale(dst, src, scale, 3);
}

/* dst = src with offset.xyz added to its last row */
static inline void libvu0_translate(void *dst, const void *src, const void *offset)
{
    Vu0Vec row[4];

    vu0m_load4(row, src);
    row[3] = vu0m_addv(row[3], vu0m_load(offset), 3);
    __builtin_memcpy(dst, row, sizeof(row));
}

/* copies one vector, four vectors (lq/sq) */
static inline void libvu0_copy_vector(void *pa, const void *pb)
{
    vu0m_copy(pa, pb);
}

static inline void libvu0_copy_matrix(void *pa, const void *pb)
{
    Vu0Vec row[4];

    vu0m_load4(row, pb);
    __builtin_memcpy(pa, row, sizeof(row));
}

/* float -> integer with 4 or 0 fraction bits, and back */
static inline void libvu0_ftoi4(void *dst, const void *src)
{
    vu0m_store_ftoi(dst, src, 4);
}

static inline void libvu0_ftoi0(void *dst, const void *src)
{
    vu0m_store_ftoi(dst, src, 0);
}

static inline void libvu0_itof4(void *dst, const void *src)
{
    vu0m_store(dst, vu0m_itofv(vu0m_load(src), 4, 4));
}

static inline void libvu0_itof0(void *dst, const void *src)
{
    vu0m_store(dst, vu0m_itofv(vu0m_load(src), 0, 4));
}

/* dst = unit matrix */
static inline void libvu0_unit_matrix(void *dst)
{
    float *m = dst;
    int i;

    for (i = 0; i < 16; i++) {
        m[i] = i % 5 == 0 ? 1.0f : 0.0f;
    }
}

/* dst = min(max(src, lower), upper) */
static inline void libvu0_clamp(void *dst, const void *src, float lower, float upper)
{
    Vu0Vec v = vu0m_load(src);
    int i;

    for (i = 0; i < 4; i++) {
        v.f[i] = v.f[i] > lower ? v.f[i] : lower;
        v.f[i] = v.f[i] < upper ? v.f[i] : upper;
    }
    vu0m_store(dst, v);
}

/* c = m * v, c.xyz / c.w and c.w as integers with 4 fraction bits, or z and w without fraction bits */
static inline void libvu0_m_project(void *dst, const Vu0Vec *m, const void *src, int integerDepth)
{
    Vu0Vec v = vu0m_load(src), whole;

    v = vu0m_xform(m, v.f[0], v.f[1], v.f[2], v.f[3]);
    v = vu0m_scalev(v, vu0m_div(1.0f, v.f[3]), 3);
    whole = vu0m_ftoiv(v, 0, 4);
    v = vu0m_ftoiv(v, 4, 4);
    if (integerDepth) {
        v.i[2] = whole.i[2];
        v.i[3] = whole.i[3];
    }
    vu0m_store(dst, v);
}

/* INLINE_ASM: projects `count` (> 0) points: with c = matrix * src[i], dst[i] = (c.xyz / c.w, c.w) as integers with 4 fraction
 * bits; z and w without fraction bits if integerDepth is set. Evidence: trapping addi, loop inside the block */
static inline void libvu0_project_points(void *dst, const void *matrix, const void *src, int count, int integerDepth)
{
    Vu0Vec row[4];

    vu0m_load4(row, matrix);
    do {
        libvu0_m_project(dst, row, src, integerDepth);
        dst = (Vu0Vec *)dst + 1;
        src = (const Vu0Vec *)src + 1;
    } while (--count != 0);
}

/* the same for one point */
static inline void libvu0_project_point(void *dst, const void *matrix, const void *src, int integerDepth)
{
    Vu0Vec row[4];

    vu0m_load4(row, matrix);
    libvu0_m_project(dst, row, src, integerDepth);
}

/* the sticky zero (0x40) and sign (0x80) flags of a value */
static inline int libvu0_m_sticky(float f)
{
    return f == 0.0f ? 0x40 : f < 0.0f ? 0x80 : 0;
}
/* flags of x, y, w and of 4096 - x, 4096 - y */
static inline int libvu0_m_screen_flags(const void *p)
{
    Vu0Vec v = vu0m_load(p);

    return libvu0_m_sticky(v.f[0]) | libvu0_m_sticky(v.f[1]) | libvu0_m_sticky(v.f[3]) |
           libvu0_m_sticky(4096.0f - v.f[0]) | libvu0_m_sticky(4096.0f - v.f[1]);
}

/* Screen test: 0 if 0 < x < 4096, 0 < y < 4096 and w > 0, otherwise bit 6 (one of x, y, w, 4096 - x,
 * 4096 - y is 0), bit 7 (one is negative) or both */
static inline int libvu0_clip_screen(const void *a)
{
    return libvu0_m_screen_flags(a);
}

/* the same for three points together */
static inline int libvu0_clip_screen3(const void *a, const void *b, const void *c)
{
    return libvu0_m_screen_flags(a) | libvu0_m_screen_flags(b) | libvu0_m_screen_flags(c);
}

/* INLINE_ASM: LIBVU0_ALL_OUTSIDE(flags, lower, upper, matrix, vertices, count): flags = 1 if all `count` (> 0) points are
 * outside of the clip box, 0 as soon as one is inside: with c = m * v that is
 * lower.x * c.w < c.x < upper.x * c.w, the same for y, and lower.w < c.w < upper.w. The asm also reads the vector after the
 * last one. Evidence: vnop padding for the flag pipeline, trapping addi.
 * A macro, because the compiler runs out of registers for it in an inline function. */
static inline int libvu0_m_all_outside(const void *lower, const void *upper, const void *matrix, const void *vertices, int count)
{
    Vu0Vec lo = vu0m_load(lower), hi = vu0m_load(upper), row[4];

    vu0m_load4(row, matrix);
    do {
        Vu0Vec v = vu0m_load(vertices), c = vu0m_xform(row, v.f[0], v.f[1], v.f[2], v.f[3]);
        float w = c.f[3];

        if (c.f[0] > lo.f[0] * w && c.f[1] > lo.f[1] * w && w > lo.f[3] &&
            c.f[0] < hi.f[0] * w && c.f[1] < hi.f[1] * w && w < hi.f[3]) {
            return 0;
        }
        vertices = (const Vu0Vec *)vertices + 1;
    } while (--count != 0);
    return 1;
}
#define LIBVU0_ALL_OUTSIDE(flags, lower, upper, matrix, vertices, count) \
    ((flags) = libvu0_m_all_outside(lower, upper, matrix, vertices, count))

#endif /* FFX_VU0_LIB_H */
