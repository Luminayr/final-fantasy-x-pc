#ifndef FFX_ATEL_VU0_H
#define FFX_ATEL_VU0_H

/* VU0 helpers of the 3D sound position code (Snd3dFootRequest). The registers carry the values between them:
 *   $vf16-$vf19   the camera matrix, which stays loaded from one sound to the next (g_AtelSndVu0MatrixKind)
 *   $vf24, $vf25  start and end of the sound source in camera space
 *   $vf26, Q      the distance */
#include "vu0.h"

static inline void atel_snd_load_camera(const void *m)
{
    vu0m_load4(&vu0_regs.vf[16], m);
}

/* start = camera * v */
static inline void atel_snd_transform_start(const void *v)
{
    vu0m_apply(&vu0_regs.vf[24], &vu0_regs.vf[16], v);
}

/* *b = end = camera * *b, *a = start */
static inline void atel_snd_transform_end(void *a, void *b)
{
    vu0m_apply(&vu0_regs.vf[25], &vu0_regs.vf[16], b);
    vu0m_store(a, vu0_regs.vf[24]);
    vu0m_store(b, vu0_regs.vf[25]);
}

/* end = start */
static inline void atel_snd_end_is_start(void)
{
    vu0_regs.vf[25] = vu0_regs.vf[24];
}

/* start.xyz = start.xyz * weights.x + end.xyz * weights.y, *out = start */
static inline void atel_snd_blend(const void *weights, void *out)
{
    Vu0Vec w = vu0m_load(weights);

    vu0_regs.vf[24] = vu0m_addv(vu0m_scalev(vu0_regs.vf[24], w.f[0], 3), vu0m_scalev(vu0_regs.vf[25], w.f[1], 3), 3);
    vu0m_store(out, vu0_regs.vf[24]);
}

/* Start the square root for the distance to start: on x and z, or on x, y and z.
 * atel_snd_store_distance: out.x = the distance, the other lanes are squares that nobody reads */
static inline void atel_snd_distance_xz(void)
{
    vu0_regs.vf[26] = vu0m_mulv(vu0_regs.vf[24], vu0_regs.vf[24], 4);
    vu0_regs.q = vu0m_sqrt(vu0_regs.vf[26].f[0] + vu0_regs.vf[26].f[2]);
}

static inline void atel_snd_distance_xyz(void)
{
    vu0_regs.vf[26] = vu0m_mulv(vu0_regs.vf[24], vu0_regs.vf[24], 4);
    vu0_regs.q = vu0m_len3v(vu0_regs.vf[24]);
}

static inline void atel_snd_store_distance(void *out)
{
    vu0_regs.vf[26].f[0] = vu0_regs.q;
    vu0m_store(out, vu0_regs.vf[26]);
}

#endif /* FFX_ATEL_VU0_H */
