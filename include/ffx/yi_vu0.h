#ifndef FFX_YI_VU0_H
#define FFX_YI_VU0_H

/* VU0 blocks of the yi map code: colour conversion of palettes (yi_18B680.c) and transforms of vertex lists (yi_180B70.c).
 * The colour blocks work on pixels unpacked to one integer per channel, r g b a. They are macros, because the buffers are
 * volatile in some callers. */

#include "vu0.h"

#define YI_VEC(p) ((void *)(uptr)(p)) /* also drops volatile */

/* Set-up of the colour blocks: $vf4-$vf6 = the three rows of `first`, $vf8-$vf10 those of `second`, $vf12 = `limits`,
 * $vf13 = `mul`, $vf14 = `add`. One statement each, as in the original.
 * YI_COLOR_LOAD_MATRICES is the form that loads both matrices and the limits in one block. */
#define YI_COLOR_LOAD_ROWS(reg0, reg1, reg2, m) \
    VU0_LQC2(reg0, 0, m); \
    VU0_LQC2(reg1, 0x10, m); \
    VU0_LQC2(reg2, 0x20, m)
#define YI_COLOR_LOAD_MUL_ADD(first, second, limits, mul, add) \
    { \
        YI_COLOR_LOAD_ROWS(4, 5, 6, first); \
        YI_COLOR_LOAD_ROWS(8, 9, 10, second); \
        VU0_LQC2(12, 0, limits); \
        VU0_LQC2(13, 0, YI_VEC(mul)); \
        VU0_LQC2(14, 0, YI_VEC(add)); \
    }
#define YI_COLOR_LOAD_MATRICES(first, second, limits) \
    do { \
        YI_COLOR_LOAD_ROWS(4, 5, 6, first); \
        YI_COLOR_LOAD_ROWS(8, 9, 10, second); \
        VU0_LQC2(12, 0, limits); \
    } while (0)

/* On the rgb of one pixel, or of four pixels, in place. A matrix M stands for M[0] * r + M[1] * g + M[2] * b, and every result
 * is clamped to 0 .. limits.y and cut to an integer.
 *   YI_COLOR_MUL_ADD(px), YI_COLOR_MUL_ADD_X4(px)   rgb = second * (first * rgb * mul + add)
 *   YI_COLOR_LUT(px)                                 rgb = second * (table[(int)y], y, z) with (y, y, z) = first * rgb: the first
 *                                                    channel goes through the table in VU0 data memory
 *   YI_COLOR_CONTRAST_X4(px)                         rgb = (rgb - limits.z) * limits.x + limits.z
 * The one-pixel forms also convert the fourth integer, whose bits the asm reads as a float; the callers keep 0 there. */
/* row[0] * v.x + row[1] * v.y + row[2] * v.z in xyz, w of v */
static inline Vu0Vec yi_vu0m_mul3(const Vu0Vec *row, Vu0Vec v)
{
    int i;
    Vu0Vec r = v;

    for (i = 0; i < 3; i++) {
        r.f[i] = (row[0].f[i] * v.f[0] + row[1].f[i] * v.f[1]) + row[2].f[i] * v.f[2];
    }
    return r;
}
static inline Vu0Vec yi_vu0m_clamp_ftoi(Vu0Vec v)
{
    float limit = vu0_regs.vf[12].f[1];
    int i;

    for (i = 0; i < 3; i++) {
        v.f[i] = v.f[i] > 0.0f ? v.f[i] : 0.0f;
        v.f[i] = v.f[i] < limit ? v.f[i] : limit;
    }
    return vu0m_ftoiv(v, 0, 3);
}
static inline void yi_vu0m_mul_add(void *px, int n)
{
    const Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec *p = px;
    int i;

    for (i = 0; i < n; i++) {
        Vu0Vec v = yi_vu0m_mul3(&vf[4], vu0m_itofv(vu0m_load(&p[i]), 0, 3));

        v = vu0m_addv(vu0m_mulv(v, vf[13], 3), vf[14], 3);
        vu0m_store(&p[i], yi_vu0m_clamp_ftoi(yi_vu0m_mul3(&vf[8], v)));
    }
}
static inline void yi_vu0m_convert_w(void *px)
{
    s32 *w = (s32 *)px + 3;

    *w = vu0m_ftoi(vu0m_float(*w));
}
static inline void yi_vu0m_lut(void *px)
{
    Vu0Vec v = yi_vu0m_mul3(&vu0_regs.vf[4], vu0m_itofv(vu0m_load(px), 0, 3));

    v.f[0] = VU0_DATA_MEM[vu0m_ftoi(v.f[0]) & 0xFF].f[0];
    vu0m_store(px, yi_vu0m_clamp_ftoi(yi_vu0m_mul3(&vu0_regs.vf[8], v)));
}
static inline void yi_vu0m_contrast_x4(void *px)
{
    Vu0Vec k = vu0_regs.vf[12], *p = px;
    int i, j;

    for (i = 0; i < 4; i++) {
        Vu0Vec v = vu0m_itofv(vu0m_load(&p[i]), 0, 3);

        for (j = 0; j < 3; j++) {
            v.f[j] = (v.f[j] - k.f[2]) * k.f[0] + k.f[2];
        }
        vu0m_store(&p[i], yi_vu0m_clamp_ftoi(v));
    }
}
#define YI_COLOR_MUL_ADD(px) (yi_vu0m_mul_add(YI_VEC(px), 1), yi_vu0m_convert_w(YI_VEC(px)))
#define YI_COLOR_MUL_ADD_X4(px) yi_vu0m_mul_add(YI_VEC(px), 4)
#define YI_COLOR_LUT(px) (yi_vu0m_lut(YI_VEC(px)), yi_vu0m_convert_w(YI_VEC(px)))
#define YI_COLOR_CONTRAST_X4(px) yi_vu0m_contrast_x4(YI_VEC(px))

/* INLINE_ASM: colour of one pixel as hue, saturation and value or lightness. v holds r g b as integers with 12 fraction bits, the
 * results are the x of their vectors, the constants are in $vf1 and I (VU0_LOAD_VF1_I). Q is 1 / (max - min).
 * Evidence: vnop padding for the flag pipeline, a branch with a filled delay slot under noreorder.
 *   YI_RGB_TO_HSV(v, value, sat, hue, ...)   value = max, sat = (max - min) / max,
 *       hue = $vf1.x * ((g - b) * Q | (b - r) * Q + $vf1.z | (r - g) * Q + $vf1.w) for max = r | g | b.
 *       The last three operands are only listed: the original declares three words that the block does not use.
 *   YI_RGB_TO_HSL(v, light, sat, hue)        light = (max + min) * $vf1.y, sat = (max - min) / (max + min),
 *       c = (rgb * $vf1.x + max) * Q, hue = I * (c.b - c.g | c.r | c.g). The differences for max = g and b are lost in the original:
 *       the instruction after each subtraction writes the same register. Nothing calls the function that uses it. */
static inline float yi_vu0m_max3(Vu0Vec v)
{
    float m = v.f[0] > v.f[1] ? v.f[0] : v.f[1];

    return m > v.f[2] ? m : v.f[2];
}
static inline float yi_vu0m_min3(Vu0Vec v)
{
    float m = v.f[0] < v.f[1] ? v.f[0] : v.f[1];

    return m < v.f[2] ? m : v.f[2];
}
static inline void yi_vu0m_rgb_to_hsv(const void *v, float *value, float *sat, float *hue)
{
    Vu0Vec c = vu0m_itofv(vu0m_load(v), 12, 3), k = vu0_regs.vf[1];
    float max = yi_vu0m_max3(c), delta = max - yi_vu0m_min3(c), q = vu0m_div(1.0f, delta), h;

    if (max == c.f[0]) {
        h = vu0m_clamp((c.f[1] - c.f[2]) * q);
    } else if (max == c.f[1]) {
        h = vu0m_clamp((c.f[2] - c.f[0]) * q) + k.f[2];
    } else {
        h = vu0m_clamp((c.f[0] - c.f[1]) * q) + k.f[3];
    }
    *value = max;
    *sat = vu0m_div(delta, max);
    *hue = h * k.f[0];
}
static inline void yi_vu0m_rgb_to_hsl(const void *v, float *light, float *sat, float *hue)
{
    Vu0Vec c = vu0m_itofv(vu0m_load(v), 12, 3), k = vu0_regs.vf[1], d;
    float max = yi_vu0m_max3(c), min = yi_vu0m_min3(c), h;
    int i;

    for (i = 0; i < 3; i++) {
        d.f[i] = c.f[i] * k.f[0] + max;
    }
    d = vu0m_scalev(d, vu0m_div(1.0f, max - min), 3);
    h = max == c.f[0] ? d.f[2] - d.f[1] : max == c.f[1] ? d.f[0] : d.f[1];
    *light = (max + min) * k.f[1];
    *sat = vu0m_div(max - min, max + min);
    *hue = h * vu0_regs.i;
}
#define YI_RGB_TO_HSV(v, value, sat, hue, unused0, unused1, unused2) \
    yi_vu0m_rgb_to_hsv(YI_VEC(v), (float *)(value), (float *)(sat), (float *)(hue))
#define YI_RGB_TO_HSL(v, light, sat, hue) yi_vu0m_rgb_to_hsl(YI_VEC(v), (float *)(light), (float *)(sat), (float *)(hue))

/* Points of a vertex list in place, w replaced by 1:
 *   yi_transform_triangle(p)   p[0..2] = m * p[0..2], m loaded by VU0_LOAD_MATRIX_ROWS ($vf1-$vf7)
 *   yi_load_point_matrix(m)    loads m for yi_transform_point ($vf26-$vf29)
 *   yi_transform_point(p)      *p = m * *p ($vf30) */
static inline void yi_transform_triangle(void *p)
{
    vu0m_apply_point(p, &vu0_regs.vf[1], p);
    vu0m_apply_point((Vu0Vec *)p + 1, &vu0_regs.vf[1], (Vu0Vec *)p + 1);
    vu0m_apply_point((Vu0Vec *)p + 2, &vu0_regs.vf[1], (Vu0Vec *)p + 2);
}

static inline void yi_load_point_matrix(const void *m)
{
    vu0m_load4(&vu0_regs.vf[26], m);
}

static inline void yi_transform_point(void *p)
{
    vu0m_apply_point(p, &vu0_regs.vf[26], p);
}

#endif /* FFX_YI_VU0_H */
