#ifndef FFX_MS_VU0_H
#define FFX_MS_VU0_H

/* VU0 helpers of the battle vector library (ms_1AC0B8.c): the asm that matches the original and the same operation in C.
 * The general ones are in vu0.h. Several operations are split, because the original has C code or other statements between
 * the parts. The registers carry the values:
 *   $vf4-$vf7   the rows of a matrix, or $vf4 a vector that is measured or normalised
 *   $vf6x       a factor for ms_store_scaled
 *   $vf8-$vf15  vectors before and after the matrix product */
#include "vu0.h"

/* $vf4-$vf7 = the rows of m */
static inline void ms_load_matrix(const void *m)
{
    vu0m_load4(&vu0_regs.vf[4], m);
}

/* $vf<out> = matrix * $vf<in> */
#define MS_TRANSFORM(out, in) \
    (vu0_regs.vf[out] = vu0m_xform(&vu0_regs.vf[4], vu0_regs.vf[in].f[0], vu0_regs.vf[in].f[1], vu0_regs.vf[in].f[2], \
                                   vu0_regs.vf[in].f[3]))

/* $vf4.xyz /= its length */
static inline void ms_normalize(void)
{
    vu0_regs.vf[4] = vu0m_normalizev(vu0_regs.vf[4]);
}

/* $vf4 = (a.xyz - b.xyz, a.w), $vf6x = scale */
static inline void ms_load_direction(const void *a, const void *b, float scale)
{
    vu0_regs.vf[4] = vu0m_subv(vu0m_load(a), vu0m_load(b), 3);
    vu0_regs.vf[6].f[0] = scale;
}

/* dst = ($vf4.xyz * $vf6x, $vf4.w) */
static inline void ms_store_scaled(void *dst)
{
    vu0m_store(dst, vu0m_scalev(vu0_regs.vf[4], vu0_regs.vf[6].f[0], 3));
}

/* $vf4 = a - b on xyz, or on x and z */
#define MS_LOAD_DELTA_XYZ(a, b) (vu0_regs.vf[4] = vu0m_subv(vu0m_load(a), vu0m_load(b), 3))
#define MS_LOAD_DELTA_XZ(a, b) MS_LOAD_DELTA_XYZ(a, b) /* y is not used */

/* length of $vf4.xyz, and of its x and z */
static inline float ms_length_xyz(void)
{
    return vu0m_len3v(vu0_regs.vf[4]);
}

static inline float ms_length_xz(void)
{
    Vu0Vec v = vu0_regs.vf[4];

    return vu0m_sqrt(v.f[0] * v.f[0] + v.f[2] * v.f[2]);
}

/* $vf8-$vf11 = a unit matrix with t + (0, 0, 0, 1) as its fourth row, and the store of these registers */
static inline void ms_load_translation(const void *t)
{
    vu0m_diagonal(&vu0_regs.vf[8], 1.0f, 1.0f, 1.0f);
    vu0_regs.vf[11] = vu0m_addv(vu0_regs.vf[11], vu0m_load(t), 4);
}

static inline void ms_store_translation(void *dst)
{
    __builtin_memcpy(dst, &vu0_regs.vf[8], 4 * sizeof(Vu0Vec));
}

/* p = m * v, out = (p.xyz / p.w, p.w) */
static inline void ms_project_point(void *out, const void *m, const void *v)
{
    Vu0Vec p;

    vu0m_apply(&p, m, v);
    vu0m_store(out, vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3));
}

/* Turn the four rows of a matrix about one axis. s and t hold the coefficients in the lanes of the other two axes a and b:
 *   dst[i].a = s.a * src[i].a + t.a * src[i].b
 *   dst[i].b = s.b * src[i].a + t.b * src[i].b
 * The remaining lanes are copied. */
static inline void vu0m_ms_rotate_matrix(void *dst, const void *src, const float *s, const float *t, int a, int b)
{
    Vu0Vec row[4];
    int i;

    vu0m_load4(row, src);
    for (i = 0; i < 4; i++) {
        float x = row[i].f[a], y = row[i].f[b];

        row[i].f[a] = s[a] * x + t[a] * y;
        row[i].f[b] = s[b] * x + t[b] * y;
    }
    __builtin_memcpy(dst, row, sizeof(row));
}
#define MS_ROTATE_MATRIX_X(dst, src, s, t) vu0m_ms_rotate_matrix(dst, src, (const float *)(s), (const float *)(t), 1, 2)
#define MS_ROTATE_MATRIX_Y(dst, src, s, t) vu0m_ms_rotate_matrix(dst, src, (const float *)(s), (const float *)(t), 0, 2)
#define MS_ROTATE_MATRIX_Z(dst, src, s, t) vu0m_ms_rotate_matrix(dst, src, (const float *)(s), (const float *)(t), 0, 1)

/* $vf7 = (yaw.x * pitch.x, pitch.y, yaw.z * pitch.x, 0) * r: polar coordinates to a vector.
 * pitch = (cos, sin, -, -), yaw = (cos, -, sin, -). ms_add_origin then adds o.xyz. */
static inline void ms_polar_to_vector(const void *pitch, const void *yaw, float r)
{
    Vu0Vec p = vu0m_load(pitch), y = vu0m_load(yaw);

    vu0_regs.vf[7] = vu0m_scalev(vu0m_vec(y.f[0] * p.f[0], p.f[1], y.f[2] * p.f[0], 0.0f), r, 4);
}

static inline void ms_add_origin(const void *o)
{
    vu0_regs.vf[7] = vu0m_addv(vu0_regs.vf[7], vu0m_load(o), 3);
}

/* $vf6 -= o */
static inline void ms_sub_origin(const void *o)
{
    vu0_regs.vf[6] = vu0m_subv(vu0_regs.vf[6], vu0m_load(o), 4);
}

/* v = $vf6, len.x = length of v.xyz, len.y = length of v.x and v.z (len.zw are left over from earlier code) */
static inline void ms_store_vector_lengths(void *v, void *len)
{
    Vu0Vec a = vu0_regs.vf[6];

    vu0m_store(v, a);
    vu0m_store(len, vu0m_vec(vu0m_len3v(a), vu0m_sqrt(a.f[0] * a.f[0] + a.f[2] * a.f[2]), 0.0f, 0.0f));
}

/* Scale about a centre: $vf1 = v and $vf3 = factors, $vf1 -= centre, v = $vf1 * $vf3 + centre.
 * Without a centre the original evidently meant to use $vf0, but its vmove has the operands swapped and does nothing: the
 * centre is then what was left in $vf2. No caller does that. */
static inline void ms_scale_load(const void *v, const void *factors)
{
    vu0_regs.vf[1] = vu0m_load(v);
    vu0_regs.vf[3] = vu0m_load(factors);
}

static inline void ms_scale_sub_center(const void *center)
{
    vu0_regs.vf[2] = vu0m_load(center);
    vu0_regs.vf[1] = vu0m_subv(vu0_regs.vf[1], vu0_regs.vf[2], 4);
}

static inline void ms_scale_store(void *v)
{
    vu0m_store(v, vu0m_addv(vu0m_mulv(vu0_regs.vf[1], vu0_regs.vf[3], 4), vu0_regs.vf[2], 4));
}

/* v *= s, four lanes */
static inline void ms_scale_xyzw(void *v, float s)
{
    vu0m_scale(v, v, s, 4);
}

/* v /= s, four lanes */
static inline void ms_div_xyzw(void *v, float s)
{
    vu0m_scale(v, v, vu0m_div(1.0f, s), 4);
}

/* dst.xyz = a x b (dst.w is left over from earlier code) */
static inline void ms_cross(void *dst, const void *a, const void *b)
{
    vu0m_store(dst, vu0m_crossv(vu0m_load(a), vu0m_load(b)));
}

/* World to camera matrix of a camera at eye that looks at at:
 *   front = at - eye, side = front x up, top = front x side, each scaled to length 1
 *   dst[i] = (side[i], top[i], front[i], 0) for i = x, y, z, and dst[3] = (-eye turned by these axes, 1)
 * The result is then rolled about the view axis: MS_ROTATE_MATRIX_Z with s and t. */
static inline void ms_look_at(void *dst, const void *eye, const void *at, const void *up, const void *s, const void *t)
{
    Vu0Vec e = vu0m_load(eye), front, side, top, m[4];
    int i;

    front = vu0m_normalizev(vu0m_subv(vu0m_load(at), e, 3));
    side = vu0m_normalizev(vu0m_crossv(front, vu0m_load(up)));
    top = vu0m_normalizev(vu0m_crossv(front, side));
    for (i = 0; i < 3; i++) {
        m[i] = vu0m_vec(side.f[i], top.f[i], front.f[i], 0.0f);
    }
    m[3] = vu0m_vec(-vu0m_dot3v(side, e), -vu0m_dot3v(top, e), -vu0m_dot3v(front, e), 1.0f);
    MS_ROTATE_MATRIX_Z(dst, m, s, t);
}

/* Camera to screen matrix. sx = scale.x * scale.w * aspect.z / viewport.z, sy = scale.y * scale.w * aspect.w / viewport.w:
 *   dst[0] = (sx, 0, 0, 0)
 *   dst[1] = (0, sy, 0, 0)
 *   dst[2] = (origin.xy + center.xy + offset.xy - viewport.xy, origin.z, 1)
 *   dst[3] = (0, 0, scale.z, 0) */
static inline void ms_screen_matrix(void *dst, const void *scale, const void *origin, const void *center,
                                    const void *viewport, const void *aspect, const void *offset)
{
    Vu0Vec s = vu0m_load(scale), view = vu0m_load(viewport), a = vu0m_load(aspect), o = vu0m_load(origin), *row = dst;

    o = vu0m_subv(vu0m_addv(vu0m_addv(o, vu0m_load(center), 2), vu0m_load(offset), 2), view, 2);
    vu0m_store(&row[0], vu0m_vec(vu0m_div(s.f[0] * s.f[3] * a.f[2], view.f[2]), 0.0f, 0.0f, 0.0f));
    vu0m_store(&row[1], vu0m_vec(0.0f, vu0m_div(s.f[1] * s.f[3] * a.f[3], view.f[3]), 0.0f, 0.0f));
    vu0m_store(&row[2], vu0m_vec(o.f[0], o.f[1], o.f[2], 1.0f));
    vu0m_store(&row[3], vu0m_vec(0.0f, 0.0f, s.f[2], 0.0f));
}

#endif /* FFX_MS_VU0_H */
