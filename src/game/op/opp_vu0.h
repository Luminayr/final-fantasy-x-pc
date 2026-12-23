#ifndef FFX_OPP_VU0_H
#define FFX_OPP_VU0_H

/* VU0/MMI helpers of the opp_* drawing callbacks: script animations (opp_anmm), particle trails, lights and colours.
 * The asm names the fields of ScriptSub (sub), ScriptThread (th), AnimWork (e) and OpFifoPoint by their EE offset; the
 * macros of the C version pass pointers to the same fields. VU0_CHECK_OFFSET next to the callers ties the two together. */

#include "vu0.h"

/* ---- random numbers ---- */

/* OPP_RANDOM_SCALED: out = (int)((2 * r - 3) * scale) with r the next random number in [1, 2), so -scale..scale.
 * The generator is reseeded from r. */
#define OPP_RANDOM_SCALED(out, scale) ((out) = vu0m_ftoi((vu0m_rand_reseed() * 2.0f - 3.0f) * (float)(s32)(scale)))

/* A random integer from 0 to count - 1, as (int)((r - 1) * count) with r as above:
 *   OPP_RANDOM_COUNT(count)       keeps the count in $vf30
 *   OPP_RANDOM_BELOW(out, one)    out = the number; one holds the bits of 1.0f
 *   OPP_RANDOM_BELOW_SPLIT(...)   both, in single statements; one and offset are the caller's variables for the constants */
#define OPP_RANDOM_COUNT(count) (vu0_regs.vf[30].i[0] = (count))
#define OPP_RANDOM_BELOW(out, one) ((out) = vu0m_ftoi((vu0m_rand_reseed() - 1.0f) * (float)vu0_regs.vf[30].i[0]))
#define OPP_RANDOM_BELOW_SPLIT(out, count, one, offset) (OPP_RANDOM_COUNT(count), OPP_RANDOM_BELOW(out, one))

/* ---- copies ---- */

/* OPP_COPY_MATRIX: 4x4 matrix copy through $v0, $v1, $a0, $a1. OPP_ZERO_TWO_MATRICES: a = b = 0 (64 bytes each).
 * OPP_COPY_SUB_POS(dst, sub): dst = sub->pos ($vf30), OPP_COPY_SUB_POS_TO_M40(th, sub): th->m40[0] = sub->pos ($v0) */
static inline void OPP_COPY_MATRIX(void *dst, const void *src)
{
    Vu0Vec row[4];

    vu0m_load4(row, src);
    __builtin_memcpy(dst, row, sizeof(row));
}
#define OPP_ZERO_TWO_MATRICES(a, b) (vu0m_zero(a, 64), vu0m_zero(b, 64))
#define OPP_COPY_SUB_POS(dst, sub) vu0m_copy(dst, (sub)->pos)
#define OPP_COPY_SUB_POS_TO_M40(th, sub) vu0m_copy((th)->m40[0], (sub)->pos)

/* ---- colours ---- */

/* OPP_PACK_COLOR(rgba, sub): rgba = the four floats of sub->params[1], limited to 0..255, as bytes */
#define OPP_PACK_COLOR(rgba, sub) ((rgba) = vu0m_pack_color(vu0m_load(&(sub)->params[1])))

/* OPP_CLAMP_ALPHA(sub, index, draw, scratch): alpha byte of draw->color = sub->params[index].w limited to 0..255.
 * A plain block, not do/while(0): a loop end would get an 8-byte label alignment. */
static inline u8 vu0m_clamp_byte(float f)
{
    f = f < 255.0f ? f : 255.0f;
    return (u8)vu0m_ftoi(f > 0.0f ? f : 0.0f);
}
#define OPP_CLAMP_ALPHA(sub, index, draw, scratch) { (draw)->color.channel[3] = vu0m_clamp_byte((sub)->params[index].w); }

/* OPP_UNPACK_COLOR(dst, src, scratch): dst = the four bytes at src as floats */
#define OPP_UNPACK_COLOR(dst, src, scratch) vu0m_store(dst, vu0m_itofv(vu0m_unpack_u8x4(*(const u32 *)(src)), 0, 4))

/* n = (int)f, where n is an integer variable that comes in with the bits of the float f (two statements, $vf31) */
#define OPP_FTOI0_INPLACE(n) ((n) = vu0m_ftoi(VU0M_RAW(n)))

/* ---- lights: a light is a slot, its colour a packed word and its strength in params ---- */

/* Directional light: pos.xyz = (light->pos - source->pos), pos.w = light->params[0].w / 256 * light->params[1].w / distance
 * (without the last factor if params[1].w is 0), color = light colour / 64. The rgb and alpha bytes are scaled alike. */
static inline void vu0m_parallel_light(const void *source, const void *light, float level, float falloff, u32 rgba, void *pos, void *color)
{
    Vu0Vec d = vu0m_subv(vu0m_load(light), vu0m_load(source), 4);
    float k = falloff == 0.0f ? 1.0f : vu0m_div(falloff, vu0m_len3v(d));

    d.f[3] = k * (1.0f / 256.0f) * level;
    vu0m_store(pos, d);
    vu0m_store(color, vu0m_scalev(vu0m_itofv(vu0m_unpack_u8x4(rgba), 0, 4), 1.0f / 64.0f, 4));
}
#define OPP_PARALLEL_LIGHT(source, light, position, color_) \
    vu0m_parallel_light((source)->pos, (light)->pos, (light)->params[0].w, (light)->params[1].w, \
                        (light)->data.draw.color.word, position, color_)

/* Point light. OPP_SCALE_BITS(v, k): v = (float)v * k, all three as raw bits in integers; v also carries k on the way.
 * OPP_COLOR_SCALED(dst, words, v, k): dst = the bytes of v as floats * k.
 * OPP_POINT_LIGHT_COLOR(light, k, dst): dst.xyz = colour bytes * light->params[0].w / 32768, dst.w = alpha / 256;
 * k is a variable for the last constant. */
#define OPP_SCALE_BITS(v, k) ((v) = (__typeof__(v))vu0m_bits(VU0M_RAW(v) * VU0M_RAW(k)))
#define OPP_COLOR_SCALED(dst, words, v, k) \
    vu0m_store(dst, vu0m_scalev(vu0m_itofv(vu0m_unpack_u8x4(v), 0, 4), vu0m_float((s32)(k)), 4))
static inline void vu0m_point_light_color(u32 rgba, float level, void *dst)
{
    Vu0Vec v = vu0m_itofv(vu0m_unpack_u8x4(rgba), 0, 4);

    v = vu0m_scalev(vu0m_scalev(v, level, 3), 1.0f / 32768.0f, 3);
    v.f[3] *= 1.0f / 256.0f;
    vu0m_store(dst, v);
}
#define OPP_POINT_LIGHT_COLOR(light, k, dst) \
    vu0m_point_light_color((light)->data.draw.color.word, (light)->params[0].w, dst)

/* ---- trails: rings of OpFifoPoint, (x, y, z, distance from the newest point) ---- */

/* Point at distance t between two neighbours: th->mC0[3].xyz = a + (b - a) * (t - a.distance) / |b - a|, just a if both are at the
 * same place. w is 1 there and left over from earlier code otherwise; the C version always sets 1.
 *   OPP_TRAIL_LERP(th, a, b, t, scratch)                 one block
 *   OPP_TRAIL_LOAD_A(a), _LOAD_B(b), _LOAD_T(t), _LERP_LOADED(th)   the same in four */
static inline void vu0m_trail_lerp(void *out, Vu0Vec a, Vu0Vec b, float t)
{
    Vu0Vec d = vu0m_subv(b, a, 3);
    float len = vu0m_len3v(d);

    d = vu0m_addv(a, vu0m_scalev(d, len == 0.0f ? 0.0f : vu0m_div(t - a.f[3], len), 3), 3);
    d.f[3] = 1.0f;
    vu0m_store(out, d);
}
#define OPP_TRAIL_LERP(th, a, b, t, scratch) \
    vu0m_trail_lerp((th)->mC0[3], vu0m_load((const void *)(uptr)(a)), vu0m_load((const void *)(uptr)(b)), t)
#define OPP_TRAIL_LOAD_A(a) (vu0_regs.vf[31] = vu0m_load(a))
#define OPP_TRAIL_LOAD_B(b) (vu0_regs.vf[30] = vu0m_load(b))
#define OPP_TRAIL_LOAD_T(t) (vu0_regs.vf[28].f[0] = (t))
#define OPP_TRAIL_LERP_LOADED(th) \
    vu0m_trail_lerp((th)->mC0[3], vu0_regs.vf[31], vu0_regs.vf[30], vu0_regs.vf[28].f[0])

/* One step of a rope hanging from its newest point: p follows p[1] at a distance of len after moving by th->m40[0], gets its
 * trail distance t, and stops at the height ground (y grows downwards). hits counts the points that did. */
static inline void vu0m_trail_follow(void *p, const void *move, float len, float t, float ground, s32 *hits)
{
    Vu0Vec *point = p, next = vu0m_load(point + 1);
    Vu0Vec d = vu0m_normalizev(vu0m_subv(vu0m_addv(vu0m_load(point), vu0m_load(move), 3), next, 3));

    d = vu0m_addv(vu0m_scalev(d, len, 3), next, 3);
    d.f[3] = t;
    if (ground <= d.f[1]) {
        d.f[1] = ground;
        ++*hits;
    }
    vu0m_store(point, d);
}
#define OPP_TRAIL_FOLLOW(p, th, len, t, ground, hits) \
    vu0m_trail_follow(p, (th)->m40[0], len, t, ground, (s32 *)&(hits))

/* Loop bookkeeping that the original wrote as asm next to that block: i++, p-- (a point is 16 bytes), v = hits */
#define OPP_TRAIL_NEXT_INDEX(i) ((i)++)
#define OPP_TRAIL_NEXT_POINT(p) ((p)--)
#define OPP_TRAIL_GET_HITS(v, th, hits) ((v) = (hits))

/* Colour of a trail drawn in `count` segments (w is an OppTrailDrawState: color at 0x10, step at 0x20, four floats each).
 *   OPP_TRAIL_COLOR_RAMP(w, from, to, count, first)   step = (to - from) / count, color = from + step * first; from and to
 *                                                     are packed colours in variables that the block overwrites
 *   OPP_TRAIL_COLOR_NEXT(w, draw, regDraw, extra, c)  draw->color = the bytes of (int)color, then color += step; c is a
 *                                                     scratch variable, regDraw the register that holds draw */
static inline void vu0m_trail_color_ramp(void *color, void *step, u32 from, u32 to, s32 count, s32 first)
{
    Vu0Vec a = vu0m_itofv(vu0m_unpack_u8x4(from), 0, 4), b = vu0m_itofv(vu0m_unpack_u8x4(to), 0, 4);
    Vu0Vec d = vu0m_scalev(vu0m_subv(b, a, 4), vu0m_div(1.0f, (float)count), 4);

    vu0m_store(step, d);
    vu0m_store(color, vu0m_addv(a, vu0m_scalev(d, (float)first, 4), 4));
}
static inline u32 vu0m_trail_color_next(void *color, const void *step)
{
    Vu0Vec c = vu0m_load(color);

    vu0m_add(color, color, step, 4);
    return vu0m_pack_u8x4(vu0m_ftoiv(c, 0, 4));
}
#define OPP_TRAIL_COLOR_RAMP(w, from, to, count, first) \
    vu0m_trail_color_ramp((w)->color.channels, (w)->colorStep, from, (u32)(to), (s32)(count), (s32)(first))
#define OPP_TRAIL_COLOR_NEXT(w, draw, regDraw, extra, c) \
    ((c) = vu0m_trail_color_next((w)->color.channels, (w)->colorStep), \
     ((ShapeDrawParams *)(void *)(draw))->color.word = (c))

/* ---- script animations: $vf16 = position, $vf17 = velocity, $vf18 = acceleration of the entry e ---- */

/* OPP_ANM_LOAD(vf, e, field): $vf = the quadword e->field.
 * OPP_ANM_INTEGRATE(e, th): velocity += acceleration, position += velocity (xyz), and likewise scale and angle (16 bits)
 * and the four bytes of the colour, which is also stored in th->result.shape. */
#define OPP_ANM_LOAD(reg, e, field) (vu0_regs.vf[reg] = vu0m_load(&(e)->field))
static inline void vu0m_anm_move(void *position, void *velocity)
{
    Vu0Vec *vf = vu0_regs.vf;

    vf[17] = vu0m_addv(vf[17], vf[18], 3);
    vf[16] = vu0m_addv(vf[16], vf[17], 3);
    vu0m_store3(velocity, vf[17]);
    vu0m_store3(position, vf[16]);
}
static inline u32 vu0m_add_u8x4(u32 a, u32 b)
{
    return ((a & 0x7F7F7F7F) + (b & 0x7F7F7F7F)) ^ ((a ^ b) & 0x80808080);
}
#define OPP_ANM_INTEGRATE(e, th) \
    (vu0m_anm_move((e)->position.parts.xyz, (e)->velocity.parts.xyz), \
     (e)->scale.parts.value += (e)->scale.parts.step, \
     (e)->acceleration.parts.angle.parts.value += (e)->acceleration.parts.angle.parts.step, \
     (e)->position.parts.color.word = \
         vu0m_add_u8x4((e)->position.parts.color.word, (e)->velocity.parts.colorStep.word), \
     (th)->result.shape.color.word = (e)->position.parts.color.word)

/* Steps from script units to the position of the sprite, on $vf16. k holds the bits of a factor (1/16).
 *   OPP_ANM_SCALE(k)              $vf16 *= k, k stays in $vf31x
 *   OPP_ANM_SCALE_VF27(k)         the same with $vf27x
 *   OPP_ANM_LOAD_POLAR(k, th)     $vf16 = th->mC0[0], k goes to $vf31x
 *   OPP_ANM_SCALE_KEPT()          $vf16 *= $vf31x
 *   OPP_ANM_ADD_VF30_SCALE()      $vf16.xyz += $vf30, then $vf16 *= $vf31x
 *   OPP_ANM_ADD_LERP(th)          $vf16.xyz += th->mC0[0] + (th->mC0[1] - th->mC0[0]) * $vf29z
 *   OPP_ANM_SAVE(th), _RELOAD(th) $vf16 to and from th->mC0[0], around calls */
#define OPP_ANM_SCALE_KEPT() (vu0_regs.vf[16] = vu0m_scalev(vu0_regs.vf[16], vu0_regs.vf[31].f[0], 3))
#define OPP_ANM_SCALE(k) (vu0_regs.vf[31].u[0] = (k), OPP_ANM_SCALE_KEPT())
#define OPP_ANM_SCALE_VF27(k) (vu0_regs.vf[16] = vu0m_scalev(vu0_regs.vf[16], vu0m_float((s32)(k)), 3))
#define OPP_ANM_LOAD_POLAR(k, th) (vu0_regs.vf[31].u[0] = (k), vu0_regs.vf[16] = vu0m_load((th)->mC0[0]))
#define OPP_ANM_ADD_VF30_SCALE() (vu0_regs.vf[16] = vu0m_addv(vu0_regs.vf[16], vu0_regs.vf[30], 3), OPP_ANM_SCALE_KEPT())
static inline void vu0m_anm_add_lerp(const void *a, const void *b)
{
    Vu0Vec from = vu0m_load(a), d = vu0m_scalev(vu0m_subv(vu0m_load(b), from, 3), vu0_regs.vf[29].f[2], 3);

    vu0_regs.vf[16] = vu0m_addv(vu0_regs.vf[16], vu0m_addv(d, from, 3), 3);
}
#define OPP_ANM_ADD_LERP(th) vu0m_anm_add_lerp((th)->mC0[0], (th)->mC0[1])
#define OPP_ANM_SAVE(th) vu0m_store((th)->mC0[0], vu0_regs.vf[16])
#define OPP_ANM_RELOAD(th) (vu0_regs.vf[16] = vu0m_load((th)->mC0[0]))

/* Matrix of the sprite: th->m80 = th->m2C0 * (rotation about z by e's angle * e's scale / 4096, translation
 * th->m40 * ($vf16.xyz, 1)). sines is the table of 4096 steps for a full turn. */
static inline void vu0m_anm_matrix(void *out, const void *local, const void *projection, const float *sines, s16 angle, s16 scale)
{
    Vu0Vec row[4], base[4], p = vu0_regs.vf[16];
    float s = sines[angle & 0xFFF], c = sines[(angle + 0x400) & 0xFFF], k = (float)scale * (1.0f / 4096.0f);

    vu0m_load4(base, local);
    row[0] = vu0m_vec(c * k, s * k, 0.0f, 0.0f);
    row[1] = vu0m_vec(-s * k, c * k, 0.0f, 0.0f);
    row[2] = vu0m_vec(0.0f, 0.0f, k, 0.0f);
    row[3] = vu0m_xform(base, p.f[0], p.f[1], p.f[2], 1.0f);
    vu0m_mul_matrix(out, projection, row);
}
#define OPP_ANM_MATRIX(e, th, sines) \
    vu0m_anm_matrix((th)->m80, (th)->m40, (th)->m2C0, sines, (e)->acceleration.parts.angle.parts.value, (e)->scale.parts.value)

#endif /* FFX_OPP_VU0_H */
