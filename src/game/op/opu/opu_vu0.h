#ifndef FFX_OPU_VU0_H
#define FFX_OPU_VU0_H

/* VU0/MMI helpers of the opu_* script commands. The asm names the fields of ScriptSub (sub), ScriptThread (th), MdcBreakPiece
 * and MdcBreakWork by their EE offset, the C versions use the fields themselves; VU0_CHECK_OFFSET next to the callers ties
 * the two together. */

#include "vu0.h"
#include "ffx/model_draw.h"

/* ---- units of the script data ---- */

#define OPU_POS_UNITS 16.0f    /* params[1] counts sixteenths of a unit of length, pos counts whole ones */
#define OPU_FACTOR_ONE 256.0f  /* a factor of 256 is 1.0 */
#define OPU_FULL_TURN 4096.0f  /* angles */
#define OPU_HALF_TURN 2048.0f
#define OPU_ANGLE_MASK 0xFFF   /* the same for an index in eff_sin_t */
#define OPU_QUARTER_TURN 0x400
#define OPU_BONE_POINT 0x8000  /* with a bone number: one of the named points of the character, see opus_get_bone_matrix */
#define OPU_ALPHA_ADD 0x48     /* ALPHA register: the colour times its alpha, added to the picture */

/* ---- positions ---- */

/*   OPU_POS_DELTA(dst, a, b)              dst.xyz = b->pos - a->pos, dst.w = 1
 *                                         DEBT(REG): clobbers beyond the text: $3 (opu_local_etc, 2 instructions off without it)
 *   OPU_SET_TRANSLATION(m, sub)           fourth row of m = (sub->pos.xyz, 1)
 *   OPU_LERP_BONES(sub, th, t, tmp)       sub->params[1].xyz = (th->drawMatrix[0] + (th->drawMatrix[1] - th->drawMatrix[0]) * t) * 16;
 *                                         params[1].w is left over on the PS2, the C version keeps it
 *   OPU_VELOCITY_FROM_POINT(sub, p)       sub->velocity[1].xyz = (sub->pos - p) * 16
 *   OPU_LENGTH_XYZ(th)                    result vector 1 .x = length of result vector 0 .xyz; y, z, w hold no useful value
 *   OPU_NORMALIZE_BASIS(m)                the xyz of rows 0-2 of m are divided by their length; their w is left over
 *   OPU_COPY_RESULT_TO_POS(sub, th)       sub->pos.xyz = result vector 0 of th; stores 12 bytes
 *   OPU_LERP_POS(dst, a, b, t, h)         dst.xyz = a + (b - a) * t / 4096, dst.y += h (floats). Stores 12 bytes
 *   OPU_ADD_PARAM_XYZ(dst, sub, th)       dst->params[1].xyz = sub->params[1].xyz + result vector 0 of th; stores 12 bytes itself */
static inline void vu0m_lerp_scaled(void *dst, const void *a, const void *b, float t, float k)
{
    Vu0Vec from = vu0m_load(a), d = vu0m_scalev(vu0m_subv(vu0m_load(b), from, 3), t, 3);

    vu0m_store3(dst, vu0m_scalev(vu0m_addv(d, from, 3), k, 3));
}
static inline void vu0m_lerp_pos(void *dst, const void *a, const void *b, float t, float height, float k)
{
    Vu0Vec from = vu0m_load(a), d = vu0m_scalev(vu0m_scalev(vu0m_subv(vu0m_load(b), from, 3), t, 3), k, 3);

    d = vu0m_addv(d, from, 3);
    d.f[1] += height;
    vu0m_store3(dst, d);
}
static inline void vu0m_normalize_basis(void *m)
{
    Vu0Vec *row = m;
    int i;

    for (i = 0; i < 3; i++) {
        vu0m_store3(row + i, vu0m_normalizev(vu0m_load(row + i)));
    }
}
#define OPU_POS_DELTA(dst, a, b) (vu0m_sub(dst, (b)->pos, (a)->pos, 3), ((float *)(dst))[3] = 1.0f)
#define OPU_SET_TRANSLATION(m, sub) (vu0m_copy((u8 *)(m) + 0x30, (sub)->pos), ((float *)(m))[15] = 1.0f)
#define OPU_LERP_BONES(sub, th, t, tmp) vu0m_lerp_scaled((sub)->params[1].xyz, (th)->drawMatrix[0], (th)->drawMatrix[1], t, 16.0f)
#define OPU_VELOCITY_FROM_POINT(sub, p) \
    vu0m_store3((sub)->velocity[1].xyz, vu0m_scalev(vu0m_subv(vu0m_load((sub)->pos), vu0m_load(p), 3), 16.0f, 3))
#define OPU_LENGTH_XYZ(th) ((th)->result.vectors[1].x = vu0m_len3v(vu0m_load(&(th)->result)))
#define OPU_NORMALIZE_BASIS(m) vu0m_normalize_basis(m)
#define OPU_LERP_POS(dst, a, b, t, h) vu0m_lerp_pos(dst, a, b, t, h, 1.0f / 4096.0f)
#define OPU_COPY_RESULT_TO_POS(sub, th) vu0m_store3((sub)->pos, vu0m_load(&(th)->result))
#define OPU_ADD_PARAM_XYZ(dst, sub, th) \
    vu0m_store3((dst)->params[1].xyz, vu0m_addv(vu0m_load(&(th)->result), vu0m_load(&(sub)->params[1]), 3))

/* ---- plain copies ---- */

/*   OPU_LOAD_TEX0(value, p)               value = the u64 at p, which is only aligned to 2 bytes
 *                                         DEBT(REG): value is an in/out operand ("+r") although it is written first; this false
 *                                         dependence gives retail's register
 *   OPU_ZERO_PARAMS(sub)                  both parameter vectors of sub = 0
 *   OPU_ZERO_MOTION(sub)                  both velocities and both accelerations of sub = 0
 *   OPU_COPY_PARAM_TO_PART(part, sub, q)  part->pos = sub->params[0], q is a 128-bit variable
 *   OPU_STORE_TRAIL_PAIR(pair, a, b)      the two vectors of a trail sample = *a, *b
 *   OPU_COPY_TRAIL_POINT(dst, src, off)   dst = the vector at src + off. Two statements: $v0 goes from the lq to the sq, which
 *                                         cannot say so; nothing may be put between them. As one statement op_2point_shadow is
 *                                         58 instructions off, 29 without the "memory" clobber
 *   OPU_CLEAR_ANIM_HEAD(e), _TAIL(e)      the fields of an AnimWork before position = 0, and those from finishArgs on = 0
 *   MMI_ZERO_3Q(a, b, c)                  three vectors = 0
 *   MIPS_FILL_4W(p, v)                    p[0..3] = the low word of v; no "memory" clobber, because
 *                                         the original moves loads over it: do not read p[] back
 *   MIPS_COPY_REG(d, s)                   d = s in a register of its own */
static inline void vu0m_fill_4w(void *p, u32 v)
{
    Vu0Vec w;

    w.u[0] = w.u[1] = w.u[2] = w.u[3] = v;
    vu0m_store(p, w);
}
#define OPU_LOAD_TEX0(value, p) ((value) = ({ __typeof__(value) _v; __builtin_memcpy(&_v, p, 8); _v; }))
#define OPU_ZERO_PARAMS(sub) vu0m_zero((sub)->params, sizeof((sub)->params))
#define OPU_ZERO_MOTION(sub) \
    (vu0m_zero((sub)->velocity, sizeof((sub)->velocity)), vu0m_zero((sub)->acceleration, sizeof((sub)->acceleration)))
#define OPU_COPY_PARAM_TO_PART(part, sub, q) vu0m_copy((part)->pos, &(sub)->params[0])
#define OPU_STORE_TRAIL_PAIR(pair, a, b) (vu0m_copy(pair, a), vu0m_copy((u8 *)(pair) + 0x10, b))
#define OPU_COPY_TRAIL_POINT(dst, src, off) vu0m_copy(dst, (const u8 *)(src) + (off))
#define OPU_CLEAR_ANIM_HEAD(e) vu0m_zero(e, (int)((u8 *)&(e)->position - (u8 *)(e)))
#define OPU_CLEAR_ANIM_TAIL(e) vu0m_zero((e)->finishArgs, 16)
#define MMI_ZERO_3Q(a, b, c) (vu0m_zero(a, 16), vu0m_zero(b, 16), vu0m_zero(c, 16))
#define MIPS_FILL_4W(p, v) vu0m_fill_4w(p, (u32)(v))
#define MIPS_COPY_REG(d, s) ((d) = (s))

/* ---- colours: four floats, 128 or 255 at full brightness, in $vf31 between the steps ---- */

/*   OPU_COLOR_LOAD_PARAM(sub, n)          $vf31 = sub->params[n]
 *   OPU_COLOR_LOAD_SHADED(sub, th)        $vf31.xyz = sub->params[1].xyz * sub->params[1].w / 128, $vf31.w = 128 (also left in
 *                                         result vector 0 .w of th). _k comes in with the bits of 1/128 and is then reused for 128
 *   OPU_COLOR_LOAD_RESULT(th)             $vf31 = result vector 0 of th
 *   OPU_COLOR_LOAD_WORDS(th)              $vf31 = the four result words of th as floats
 *   OPU_COLOR_PACK(rgba)                  rgba = $vf31 limited to 0..255 as four bytes
 *   OPU_COLOR_PACK_RESULT(th, sub)        colour of sub = result vector 0 of th limited to 0..255 as four bytes. The block loads and
 *                                         stores itself.
 *                                         DEBT(REG): clobbers beyond the text: $3 (opp_mimic, 13 instructions off without it)
 *   OPU_COLOR_PACK_IN_PLACE(v)            OPU_COLOR_PACK in two statements: v comes in with the bits of 255.0f and becomes rgba
 *   OPU_COLOR_STORE_UNIT(th)              result vector 0 of th = $vf31 / 128 limited to 0..1
 *   OPU_PACK_COLOR(rgba, sub)             rgba = sub->params[1] limited to 0..255 as four bytes, in single statements.
 *                                         DEBT(REG): rgba is an in/out operand ("+r") although it is written first; this false
 *                                         dependence gives retail's register */
static inline void vu0m_color_shade(const void *color)
{
    Vu0Vec v = vu0m_load(color);

    v = vu0m_scalev(vu0m_scalev(v, v.f[3], 3), 1.0f / 128.0f, 3);
    vu0_regs.vf[31] = v;
}
#define OPU_COLOR_LOAD_PARAM(sub, n) (vu0_regs.vf[31] = vu0m_load(&(sub)->params[n]))
#define OPU_COLOR_LOAD_SHADED(sub, th) \
    (vu0m_color_shade(&(sub)->params[1]), (th)->result.vectors[0].w = 128.0f, vu0_regs.vf[31].f[3] = 128.0f)
#define OPU_COLOR_LOAD_RESULT(th) (vu0_regs.vf[31] = vu0m_load(th))
#define OPU_COLOR_LOAD_WORDS(th) (vu0_regs.vf[31] = vu0m_itofv(vu0m_load(th), 0, 4))
#define OPU_COLOR_PACK(rgba) ((rgba) = vu0m_pack_color(vu0_regs.vf[31]))
#define OPU_COLOR_PACK_RESULT(th, sub) ((sub)->data.draw.color.word = vu0m_pack_color(vu0m_load(th)))
#define OPU_COLOR_PACK_IN_PLACE(v) OPU_COLOR_PACK(v)
#define OPU_COLOR_STORE_UNIT(th) \
    vu0m_store(th, vu0m_clampv(vu0m_scalev(vu0_regs.vf[31], 1.0f / 128.0f, 4), 0.0f, 1.0f, 4))
#define OPU_PACK_COLOR(rgba, sub) ((rgba) = vu0m_pack_color(vu0m_load(&(sub)->params[1])))

/* ---- model that breaks into its triangles (MdcBreakPiece *e) ---- */

/*   OPU_BREAK_SET_CENTER(center)          $vf12 = the centre of the break
 *   OPU_BREAK_SET_MATRIX(m)               $vf16-$vf19 = the matrix that places the model
 *   OPU_BREAK_UNPACK_UV(e, t)             e->uv0, uv1, uv2 = the pairs of 4.12 numbers in uv[0..2] of the MdcTriangle t; the lanes
 *                                         behind each pair become 0, or 65535 / 4096 on the PS2 if the second number has its top bit
 *                                         set (lw extends it). They are tex0, framesLeft, color, which the caller sets later, and padding
 *   OPU_BREAK_PLACE_PIECE(e)              centroid = m * (centroid, 1); vertices[0..2].xyz turned by m; direction = unit vector from the
 *                                         centre to the centroid, distance = how far that is; rotation and the last four fields = 0
 *   OPU_BREAK_SPIN(e)                     rotation.xyz += spin
 *   OPU_BREAK_MOVE(e, work)               centroid = centre + direction * distance, centroid.y += verticalOffset; centroid.w is
 *                                         left over on the PS2, the C version keeps it */
static inline void vu0m_unpack_uv(void *dst, u32 uv)
{
    vu0m_store(dst, vu0m_vec((uv & 0xFFFF) * (1.0f / 4096.0f), (uv >> 16) * (1.0f / 4096.0f), 0.0f, 0.0f));
}
static inline void vu0m_break_place_piece(MdcBreakPiece *e)
{
    const Vu0Vec *m = &vu0_regs.vf[16];
    Vu0Vec v, d;
    int i;

    for (i = 0; i < 3; i++) {
        v = vu0m_load(e->vertices[i]);
        d = vu0m_xform(m, v.f[0], v.f[1], v.f[2], 0.0f);
        d.f[3] += v.f[3];
        vu0m_store(e->vertices[i], d);
    }
    v = vu0m_load(e->centroid);
    v = vu0m_xform(m, v.f[0], v.f[1], v.f[2], 1.0f);
    vu0m_store(e->centroid, v);
    d = vu0m_subv(v, vu0_regs.vf[12], 3);
    d.f[3] = vu0m_len3v(d);
    vu0m_store(e->direction, vu0m_normalizev(d)); /* and distance */
    vu0m_zero(e->rotation, 16);
    vu0m_zero(&e->xB0, 16);
}
static inline void vu0m_break_move(MdcBreakPiece *e, const void *center)
{
    Vu0Vec v = vu0m_addv(vu0m_load(center), vu0m_scalev(vu0m_load(e->direction), e->distance, 3), 3);

    v.f[1] += e->verticalOffset;
    vu0m_store3(e->centroid, v);
}
#define OPU_BREAK_SET_CENTER(center) (vu0_regs.vf[12] = vu0m_load(center))
#define OPU_BREAK_SET_MATRIX(m) vu0m_load4(&vu0_regs.vf[16], m)
#define OPU_BREAK_UNPACK_UV(e, t) \
    (vu0m_unpack_uv((e)->uv0, (t)->uv[0]), vu0m_unpack_uv((e)->uv1, (t)->uv[1]), vu0m_unpack_uv((e)->uv2, (t)->uv[2]))
#define OPU_BREAK_PLACE_PIECE(e) vu0m_break_place_piece(e)
#define OPU_BREAK_SPIN(e) vu0m_add((e)->rotation, (e)->rotation, (e)->spin, 3)
#define OPU_BREAK_MOVE(e, work) vu0m_break_move(e, &(work)->center)

/* A square root of f that the original computes ($f5) and never uses; tmp is a u32 variable */
#define OPU_UNUSED_SQRT(f, tmp) ((void)0)

/* ---- colours ---- */

/* out = the four floats at base + off, limited to 0..255, as an RGBA word. tmp is an integer scratch variable, it may be out as well.
 * The C version needs vu0m_pack_rgba of op_vu0.h. */
#define OPU_CLAMP_RGBA(out, base, off, tmp) ((out) = vu0m_pack_rgba((const u8 *)(base) + (off)))

#endif /* FFX_OPU_VU0_H */
