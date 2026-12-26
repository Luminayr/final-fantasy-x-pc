#ifndef FFX_VU0_SG_H
#define FFX_VU0_SG_H

/* VU0/MMI loops of the Sg model library (0x1238B0) over indexed vertices. The tables are found through two globals:
 * g_SgVtexTable holds the address of the positions and g_SgNormTable that of the normals, 16 bytes per entry. */

#include "vu0.h"
#include "ffx/chr_cmd.h"

/* INLINE_ASM: for each of `count` (> 0) index pairs: dst[0] = position[indices[0]], dst[1] = normal[indices[1]], then
 * indices += 2 and dst += 3 quadwords (the third is not written). Advances all three operands. Evidence: trapping addi. */
#define VU0_SG_COPY_INDEXED(dst, indices, count) \
    do { \
        u8 *_out = (u8 *)(dst); \
        const Vu0Vec *_pos = (const Vu0Vec *)g_SgVtexTable; \
        const Vu0Vec *_nrm = (const Vu0Vec *)g_SgNormTable; \
        do { \
            vu0m_copy(_out, &_pos[(indices)[0]]); \
            vu0m_copy(_out + 0x10, &_nrm[(indices)[1]]); \
            (indices) += 2; \
            _out += 0x30; \
        } while (--(count) != 0); \
        (dst) = (void *)_out; \
    } while (0)

/* INLINE_ASM: for each of `count` (> 0) vertices: p = M * position[*(u16 *)indices] (M in $vf4-$vf7, loaded by the caller),
 * *dst++ = p / p.w as 28.4 fixed point, indices += stride bytes. Advances the first three operands.
 * Evidence: trapping addi, fixed scratch registers. */
#define VU0_SG_PERSPECTIVE_INDEXED(dst, indices, count, stride) \
    do { \
        const Vu0Vec *_pos = (const Vu0Vec *)g_SgVtexTable; \
        do { \
            Vu0Vec _v = vu0m_load(&_pos[*(const u16 *)(indices)]); \
            _v = vu0m_xform(&vu0_regs.vf[4], _v.f[0], _v.f[1], _v.f[2], _v.f[3]); \
            vu0m_store(dst, vu0m_ftoiv(vu0m_scalev(_v, vu0m_div(1.0f, _v.f[3]), 4), 4, 4)); \
            (indices) += (stride); \
            (dst) = (void *)((u8 *)(dst) + 16); \
        } while (--(count) != 0); \
    } while (0)

#endif /* FFX_VU0_SG_H */
