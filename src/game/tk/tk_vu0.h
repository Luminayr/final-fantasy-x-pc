#ifndef FFX_TK_VU0_H
#define FFX_TK_VU0_H

/* VU0 helpers of the spline and segment functions in tk_2D41A8.c. The general ones are in vu0.h. */
#include "vu0.h"

/* out = p[0] * w.x + p[1] * w.y + p[2] * w.z (+ p[3] * w.w), all four lanes: a point of a spline from its control points
 * and their weights. The _tangent forms scale xyz of the result to length 1 and set its w to 1. */
static inline Vu0Vec vu0m_tk_spline(const void *w, const void *p, int count)
{
    Vu0Vec row[4], t = vu0m_load(w);

    row[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);
    __builtin_memcpy(row, p, count * sizeof(row[0]));
    return vu0m_xform(row, t.f[0], t.f[1], t.f[2], count == 4 ? t.f[3] : 0.0f);
}

static inline void vu0m_tk_store_unit(void *out, Vu0Vec v)
{
    v = vu0m_normalizev(v);
    v.f[3] = 1.0f;
    vu0m_store(out, v);
}

static inline void tk_spline3_point(void *out, const void *w, const void *p)
{
    vu0m_store(out, vu0m_tk_spline(w, p, 3));
}

static inline void tk_spline3_tangent(void *out, const void *w, const void *p)
{
    vu0m_tk_store_unit(out, vu0m_tk_spline(w, p, 3));
}

static inline void tk_spline4_point(void *out, const void *w, const void *p)
{
    vu0m_store(out, vu0m_tk_spline(w, p, 4));
}

static inline void tk_spline4_tangent(void *out, const void *w, const void *p)
{
    vu0m_tk_store_unit(out, vu0m_tk_spline(w, p, 4));
}

/* The point of the segment a..b nearest to p, as a parameter from 0 (a) to 1 (b). $vf4 = p, $vf5 = a, $vf6 = b.
 * tk_segment_measure: $vf7 = b - a, $vf8 = a - p, $vf9x = |b - a|^2. tk_segment_begin loads the points, does the same and
 * stores $vf9 to out.
 * tk_segment_parameter: out.x = -dot($vf7, $vf8) / |b - a|^2, limited to 0..1. The other lanes of out are not used. */
static inline void tk_segment_measure(void)
{
    Vu0Vec *vf = vu0_regs.vf;

    vf[7] = vu0m_subv(vf[6], vf[5], 3);
    vf[8] = vu0m_subv(vf[5], vf[4], 3);
    vf[9] = vu0m_mulv(vf[7], vf[7], 3);
    vf[9].f[0] = vu0m_dot3v(vf[7], vf[7]);
}

static inline void tk_segment_begin(const void *p, const void *a, const void *b, void *out)
{
    vu0_regs.vf[4] = vu0m_load(p);
    vu0_regs.vf[5] = vu0m_load(a);
    vu0_regs.vf[6] = vu0m_load(b);
    tk_segment_measure();
    vu0m_store(out, vu0_regs.vf[9]);
}

static inline void tk_segment_parameter(void *out)
{
    Vu0Vec v = vu0m_mulv(vu0_regs.vf[7], vu0_regs.vf[8], 3);

    v.f[0] = -vu0m_clamp(vu0m_dot3v(vu0_regs.vf[7], vu0_regs.vf[8]) * vu0m_div(1.0f, vu0_regs.vf[9].f[0]));
    vu0m_store(out, vu0m_clampv(v, 0.0f, 1.0f, 1));
}

#endif /* FFX_TK_VU0_H */
