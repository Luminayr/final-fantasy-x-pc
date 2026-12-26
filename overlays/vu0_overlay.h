#ifndef FFX_VU0_OVERLAY_H
#define FFX_VU0_OVERLAY_H

/* VU0 and MMI operations of the battle overlays that vu0.h has no helper for. Each is one macro, because an inline function
 * changes the code of the units built with -O0. The assembly names the registers of the original blocks; the C version is for
 * every other compiler and is checked against it by tests/test_vu0_helpers.py.
 * Where two helpers do the same, they differ in the order of the operands or in the scratch registers, which decides the
 * register allocation of the PS2 build. _SPLIT: several statements, mostly one per instruction, between which the PS2 compiler may
 * put others (not OVL_ADD_XYZ_SPLIT, an old name for one block).
 *
 * Contents, in the order of the file; each section starts with a list of its macros:
 *   vectors, also in single statements        sums, scaling, quotients
 *   lengths, quotients and random numbers
 *   transforms                                matrix products, projection, rotation, triangle centre
 *   colours, fades and the camera node
 *   quadword copies and other plain instructions, single steps
 *   vertex loops                              transform and project n points
 *   textured meshes                           corners, face normal, screen test, light and packet words; then forms of one renderer
 *   single operations
 *   effect meshes, points and arcs            whole loops of 09044, the point fan, the ray test of the model trace
 * "left over": the lane holds what its register held before; the C version puts something else there. */

#include "vu0.h"

/* ---- vectors ----
 * dst.w is the w of the first source where only xyz is computed, unless it says "w kept". s is a float or its raw bits.
 *   OVL_SUB_XYZ(dst, a, b)                 dst.xyz = a.xyz - b.xyz
 *   OVL_SUB_XYZ_SRC_FIRST(dst, a, b)       the same
 *   OVL_ADD_XYZ_NR(dst, a, b)              dst.xyz = a.xyz + b.xyz in $vf31, .set noreorder
 *   OVL_SUB_XYZW(dst, a, b)                dst = a - b
 *   OVL_SUB_XYZW_DST_SECOND(dst, a, b)     the same in $vf31
 *   OVL_VEC3_ADD(dst, a, b)                dst.xyz = a.xyz + b.xyz, w kept
 *   OVL_VEC3_ADD_SRC_FIRST(dst, a, b)      the same
 *   OVL_COPY_XYZ(dst, src)                 dst.xyz = src.xyz, w kept
 *   OVL_SCALE_XYZ_INPLACE(v, s)            v.xyz *= s
 *   OVL_SCALE_XYZW_SRC_FIRST(dst, src, s)  dst = src * s
 *   OVL_VEC4_SCALE(dst, src, s)            the same in $vf31
 *   OVL_SCALE_XYZ_F(dst, src, f, bits)     dst.xyz = src.xyz * f; the bits of the float f are left in the integer bits
 *   OVL_SCALE_XYZ_V1(dst, src, f)          dst.xyz = src.xyz * f, through $v1
 *   OVL_SCALE_XYZ_A3(dst, src, f)          dst.xyz = src.xyz * f, through $a3 and $vf31
 *   OVL_VEC3_SCALE_F(dst, src, f, bits)    as OVL_SCALE_XYZ_F in $vf31
 *   OVL_VEC3_SCALE_KEEP_F(dst, src, f, bits)  dst.xyz = src.xyz * f, w kept; bits as above
 *   OVL_VEC3_SCALE_INPLACE_F(v, f, bits)   v.xyz *= f; bits as above
 *   OVL_VEC3_SCALE_INPLACE_NR(v, s)        v.xyz *= s in $vf31, .set noreorder
 *   OVL_VEC3_SCALE_L(dst, src, s)          dst.xyz = src.xyz * s; the label behind it keeps the next instruction out of a delay slot
 *   OVL_SCALE_XYZ_VF9(v, f, bits)          v.xyz *= f in $vf9/$vf10; bits as above
 *   OVL_SCALE_ROW(v, s)                    v.xyz *= s in $vf9/$vf10
 *   OVL_DIV_XYZ(dst, src, s)               dst.xyz = src.xyz / s
 *   OVL_DIV_XYZ_F(dst, src, f, bits)       dst.xyz = src.xyz / f; bits as above
 *   OVL_VEC3_SUB(dst, a, b)                dst.xyz = a.xyz - b.xyz, w kept */
#define OVL_SUB_XYZ(dst, a, b) vu0m_sub(dst, a, b, 3)
#define OVL_SUB_XYZ_SRC_FIRST(dst, a, b) vu0m_sub(dst, a, b, 3)
#define OVL_ADD_XYZ_NR(dst, a, b) vu0m_add(dst, a, b, 3)
#define OVL_SUB_XYZW(dst, a, b) vu0m_sub(dst, a, b, 4)
#define OVL_SUB_XYZW_DST_SECOND(dst, a, b) vu0m_sub(dst, a, b, 4)
#define OVL_VEC3_ADD(dst, a, b) vu0m_store3(dst, vu0m_addv(vu0m_load(a), vu0m_load(b), 3))
#define OVL_VEC3_ADD_SRC_FIRST(dst, a, b) vu0m_store3(dst, vu0m_addv(vu0m_load(a), vu0m_load(b), 3))
#define OVL_COPY_XYZ(dst, src) vu0m_store3(dst, vu0m_load(src))
#define OVL_SCALE_XYZ_INPLACE(v, s) vu0m_scale(v, v, VU0M_RAW(s), 3)
#define OVL_SCALE_XYZW_SRC_FIRST(dst, src, s) vu0m_scale(dst, src, VU0M_RAW(s), 4)
#define OVL_VEC4_SCALE(dst, src, s) vu0m_scale(dst, src, VU0M_RAW(s), 4)
#define OVL_SCALE_XYZ_F(dst, src, f, bits) (vu0m_scale(dst, src, f, 3), VU0M_SET_RAW(bits, f))
#define OVL_SCALE_XYZ_V1(dst, src, f) vu0m_scale(dst, src, f, 3)
#define OVL_SCALE_XYZ_A3(dst, src, f) vu0m_scale(dst, src, f, 3)
#define OVL_VEC3_SCALE_F(dst, src, f, bits) (vu0m_scale(dst, src, f, 3), VU0M_SET_RAW(bits, f))
#define OVL_VEC3_SCALE_KEEP_F(dst, src, f, bits) (vu0m_store3(dst, vu0m_scalev(vu0m_load(src), f, 3)), VU0M_SET_RAW(bits, f))
#define OVL_VEC3_SCALE_INPLACE_F(v, f, bits) (vu0m_scale(v, v, f, 3), VU0M_SET_RAW(bits, f))
#define OVL_VEC3_SCALE_INPLACE_NR(v, s) vu0m_scale(v, v, VU0M_RAW(s), 3)
#define OVL_VEC3_SCALE_L(dst, src, s) vu0m_scale(dst, src, VU0M_RAW(s), 3)
#define OVL_SCALE_XYZ_VF9(v, f, bits) (vu0m_scale(v, v, f, 3), VU0M_SET_RAW(bits, f))
#define OVL_SCALE_ROW(v, s) vu0m_scale(v, v, VU0M_RAW(s), 3)
#define OVL_DIV_XYZ(dst, src, s) vu0m_scale(dst, src, vu0m_div(1.0f, VU0M_RAW(s)), 3)
#define OVL_DIV_XYZ_F(dst, src, f, bits) (vu0m_scale(dst, src, vu0m_div(1.0f, f), 3), VU0M_SET_RAW(bits, f))
#define OVL_VEC3_SUB(dst, a, b) vu0m_store3(dst, vu0m_subv(vu0m_load(a), vu0m_load(b), 3))

/* Old names, still used in the overlays 09116, 09206 and 09392 */
#define OVL_ADD_XYZ_SPLIT(dst, a, b) VU0_ADD_XYZ_SRC_FIRST(dst, a, b)
#define OVL_DIV_XYZ_INPLACE(v, s) OVL_DIV_XYZ(v, v, s)

/* ---- vectors in single statements ----
 * As above, for places where the instructions of one operation are separate statements. _IN2 and _IN3 name more pointers in the
 * first statement, which makes the PS2 compiler prepare them earlier.
 *   OVL_ADD_XYZ_SPLIT_IN2(dst, a, b)        dst.xyz = a.xyz + b.xyz
 *   OVL_ADD_XYZ_SPLIT_PAIR(dst, a, b)       the same, both loads in one statement
 *   OVL_ADD_XYZ_SPLIT_LOAD(dst, a, b)       the same, only the first load on its own
 *   OVL_DIV_XYZ_SPLIT(dst, src, s)          dst.xyz = src.xyz / s
 *   OVL_VEC3_ADD_SPLIT(dst, a, b)           dst.xyz = a.xyz + b.xyz, w kept
 *   OVL_VEC3_ADD_SPLIT_IN3(dst, a, b)       the same
 *   OVL_VEC3_SCALE_BY_X_SPLIT(dst, src, s)  dst.xyz = src.xyz * s->x
 *   OVL_VEC3_SCALE_SPLIT(dst, src, s)       dst.xyz = src.xyz * s, w kept
 *   OVL_VEC3_SCALE_SPLIT_PAIR(dst, src, s)  the same in two statements
 *   OVL_SCALE_FTOI0_REVERSED3(d0, d1, d2, base, offset, bits)
 *                                          d0, d1, d2 = (int)(*v[2], *v[1], *v[0] * factor); v = array of three pointers at `offset` in *base,
 *                                          bits = bit pattern of the factor
 *   OVL_LOAD_255_VF31X()                   $vf31.x = 255.0f, the factor of OVL_SCALE_FTOI0_PTR
 *   OVL_SCALE_FTOI0_PTR(dst, ptr, base, offset)
 *                                          ptr = the pointer at `offset` in *base, dst = (int)(*ptr * factor) */
#define OVL_ADD_XYZ_SPLIT_IN2(dst, a, b) vu0m_add(dst, a, b, 3)
#define OVL_ADD_XYZ_SPLIT_PAIR(dst, a, b) vu0m_add(dst, a, b, 3)
#define OVL_ADD_XYZ_SPLIT_LOAD(dst, a, b) vu0m_add(dst, a, b, 3)
#define OVL_DIV_XYZ_SPLIT(dst, src, s) vu0m_scale(dst, src, vu0m_div(1.0f, VU0M_RAW(s)), 3)
#define OVL_VEC3_ADD_SPLIT(dst, a, b) vu0m_store3(dst, vu0m_addv(vu0m_load(a), vu0m_load(b), 3))
#define OVL_VEC3_ADD_SPLIT_IN3(dst, a, b) vu0m_store3(dst, vu0m_addv(vu0m_load(a), vu0m_load(b), 3))
#define OVL_VEC3_SCALE_BY_X_SPLIT(dst, src, s) vu0m_scale(dst, src, vu0m_load(s).f[0], 3)
#define OVL_VEC3_SCALE_SPLIT(dst, src, s) vu0m_store3(dst, vu0m_scalev(vu0m_load(src), VU0M_RAW(s), 3))
#define OVL_VEC3_SCALE_SPLIT_PAIR(dst, src, s) vu0m_store3(dst, vu0m_scalev(vu0m_load(src), VU0M_RAW(s), 3))
#define OVL_SCALE_FTOI0_REVERSED3(d0, d1, d2, base, offset, bits) \
    { \
        void **_src = (void **)((u8 *)(base) + (offset)); \
        VU0_QMTC2(31, (u32)(bits)); \
        vu0m_store(d0, vu0m_ftoiv(vu0m_scalev(vu0m_load(_src[2]), vu0_regs.vf[31].f[0], 4), 0, 4)); \
        vu0m_store(d1, vu0m_ftoiv(vu0m_scalev(vu0m_load(_src[1]), vu0_regs.vf[31].f[0], 4), 0, 4)); \
        vu0m_store(d2, vu0m_ftoiv(vu0m_scalev(vu0m_load(_src[0]), vu0_regs.vf[31].f[0], 4), 0, 4)); \
    }
#define OVL_LOAD_255_VF31X() VU0_QMTC2(31, 0x437F0000u) /* 255.0f */
#define OVL_SCALE_FTOI0_PTR(dst, ptr, base, offset) \
    ((ptr) = *(void **)((u8 *)(base) + (offset)), \
     vu0m_store(dst, vu0m_ftoiv(vu0m_scalev(vu0m_load(ptr), vu0_regs.vf[31].f[0], 4), 0, 4)))

/* ---- lengths, quotients and random numbers ----
 *   OVL_LENGTH_XYZ_V0(out, v)              out = |v.xyz|, through $v0
 *   OVL_LENGTH_XZ(out, v)                  out = |v.xz|
 *   OVL_SQRT_Y(out, v)                     out = sqrt(v->y)
 *   OVL_SQRT_Y_BEGIN(v)                    Q = sqrt(v->y), waits for it; OVL_GET_Q(bits) reads Q
 *   OVL_SQRT_MEM(out, x, bits, mem)        out = sqrt(x) and its bits; mem is a variable that has to be stored before
 *   OVL_SQRT_ORDERED(out, x)               out = sqrt(x); the PS2 compiler moves no memory access across it.
 *                                          DEBT(REG): clobbers beyond the text: memory (delta_attack_formation_scene_update,
 *                                          swallow_update)
 *   OVL_NORMALIZE_XYZ(dst, len, src)       dst.xyz = src.xyz / |src.xyz|, w left over; the bits of |src.xyz| in the integer len
 *   OVL_SCALE_XYZ_BITS_FIRST(dst, src, s)  dst.xyz = src.xyz * s
 *   OVL_RANDOM_FLOAT(out)                  out = random number in [0, 1), as VU0_RAND_UNIT
 *   OVL_RANDOM_VELOCITY(out, dir, params)  out.xyz = dir / |dir| * (k.x * r + k.y), out.y -= k.z * r' + k.w; k = params, r and r'
 *                                          random in [0, 1), r' is drawn first; w left over */
static inline float vu0m_len_xz(Vu0Vec v)
{
    return vu0m_sqrt(v.f[0] * v.f[0] + v.f[2] * v.f[2]);
}
static inline void ovl_normalize(void *dst, void *len, const void *src)
{
    Vu0Vec v = vu0m_load(src);
    float n = vu0m_len3v(v);

    __builtin_memcpy(len, &n, 4);
    vu0m_store(dst, vu0m_scalev(v, vu0m_div(1.0f, n), 3));
}
static inline void ovl_random_velocity(void *out, const void *dir, const void *params)
{
    Vu0Vec v = vu0m_normalizev(vu0m_load(dir)), k = vu0m_load(params);
    float drop = k.f[2] * (vu0m_rand_next() - 1.0f) + k.f[3];

    v = vu0m_scalev(v, k.f[0] * (vu0m_rand_next() - 1.0f) + k.f[1], 3);
    v.f[1] -= drop;
    vu0m_store(out, v);
}
#define OVL_LENGTH_XYZ_V0(out, v) ((out) = vu0m_len3(v))
#define OVL_LENGTH_XZ(out, v) ((out) = vu0m_len_xz(vu0m_load(v)))
#define OVL_SQRT_Y(out, v) ((out) = vu0m_sqrt(vu0m_load(v).f[1]))
#define OVL_SQRT_Y_BEGIN(v) (vu0_regs.q = vu0m_sqrt(vu0m_load(v).f[1]))
#define OVL_GET_Q(bits) VU0M_SET_RAW(bits, vu0_regs.q)
#define OVL_SQRT_MEM(out, x, bits, mem) ((out) = vu0m_sqrt(x), VU0M_SET_RAW(bits, out))
#define OVL_SQRT_ORDERED(out, x) VU0M_SET_RAW(out, vu0m_sqrt(VU0M_RAW(x)))
#define OVL_NORMALIZE_XYZ(dst, len, src) ovl_normalize(dst, &(len), src)
#define OVL_SCALE_XYZ_BITS_FIRST(dst, src, s) vu0m_scale(dst, src, VU0M_RAW(s), 3)
#define OVL_RANDOM_FLOAT(out) ((out) = vu0m_rand_unit())
#define OVL_RANDOM_VELOCITY(out, dir, params) ovl_random_velocity(out, dir, params)

/* ---- transforms ----
 * m is a 4x4 matrix of row vectors, m * v = m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3] * v.w.
 *   OVL_APPLY_MATRIX(dst, m, v)                    dst = m * v
 *   OVL_PROJECT_POINT(dst, m, v)                   dst = m * v, dst.xyz /= dst.w
 *   OVL_SCREEN_OFFSET(dst, m, v, origin)           dst.xy = (m * v).xy / w - origin, origin two 28.4 fixed point words; dst.zw left
 *                                                  over
 *   OVL_SCREEN_OFFSET_SPLIT(dst, m, v, origin)     the same in single statements
 *   OVL_MUL_MATRIX(dst, m, a)                      dst = m * a
 *   OVL_MUL_MATRIX_NR(dst, m, a)                   the same, .set noreorder
 *   OVL_MUL_MATRIX_DST_LAST(dst, m, a)             the same
 *   OVL_ROTATE_XY(m, sc)                           turn the rows x, y of m: x' = x * sc.y + y * sc.x, y' = y * sc.y - x * sc.x (sc = sine, cosine)
 *   OVL_ROTATE_XY_M_FIRST(m, sc)                   the same
 *   OVL_ROTATE_XY_SPLIT(m, sc)                     the same
 *   OVL_LERP_XYZ(dst, a, b, t)                     dst = (a.xyz + (b.xyz - a.xyz) * t, b.w)
 *   OVL_PLANE_POINT(dst, origin, x, y, k)          dst = (origin + x * k.x + y * k.y, 1)
 *   OVL_ORBIT_AXES(end, start, k, x, y, origin)    x = (end - start) * k.x, origin = start + x, y = (0, -1, 0) x x with the length
 *                                                  max(k.z - y.x, k.y), y.x before that
 *   OVL_POINT_AT_DISTANCE(dst, target, origin, k)  dst = (origin + d / |d| * k.w, 1) with d = target - origin; target becomes
 *                                                  (|d|, d.y * d.y, d.z * d.z, left over)
 *   OVL_TRAIL_SIDE(side, delta, prev, next, bits)  d = next - prev, n = |d.xz|: delta = (d.x / n, n, d.z / n), side = (delta.z, 0, -delta.x) / 2
 *                                                  delta is stored, then loaded again for side. It is an operand for each of the two, because the PS2
 *                                                  compiler goes on with its reload registers behind the last operand; one operand shifts them all.
 *                                                  delta.w = prev.w, side.w left over (0 in the C version)
 *   OVL_CENTER_TRIANGLE(rec, a, b, c)              rec[0] = centre of a, b, c, rec[2..4] = a, b, c - centre, rec[5] = 0
 *   OVL_FTOI4XY_NR(dst, src)                       VU0_ABM_FTOI4XY with .set noreorder
 *   OVL_FTOI4XY(dst, src)                          the same in $vf1/$vf2 */
static inline Vu0Vec ovl_project(const void *m, const void *v)
{
    Vu0Vec row[4], p = vu0m_load(v);

    vu0m_load4(row, m);
    p = vu0m_xform(row, p.f[0], p.f[1], p.f[2], p.f[3]);
    return vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3);
}
static inline void ovl_project_point(void *dst, const void *m, const void *v)
{
    vu0m_store(dst, ovl_project(m, v));
}
static inline void ovl_screen_offset(void *dst, const void *m, const void *v, const void *origin)
{
    vu0m_store(dst, vu0m_subv(ovl_project(m, v), vu0m_itofv(vu0m_load(origin), 4, 4), 2));
}
static inline void ovl_rotate_xy(void *m, const void *sc)
{
    Vu0Vec row[2], old, k = vu0m_load(sc);

    __builtin_memcpy(row, m, sizeof(row));
    old = row[0];
    row[0] = vu0m_addv(vu0m_scalev(old, k.f[1], 4), vu0m_scalev(row[1], k.f[0], 4), 4);
    row[1] = vu0m_subv(vu0m_scalev(row[1], k.f[1], 4), vu0m_scalev(old, k.f[0], 4), 4);
    __builtin_memcpy(m, row, sizeof(row));
}
static inline void ovl_lerp_xyz(void *dst, const void *a, const void *b, float t)
{
    Vu0Vec from = vu0m_load(a);

    vu0m_store(dst, vu0m_addv(vu0m_scalev(vu0m_subv(vu0m_load(b), from, 3), t, 3), from, 3));
}
static inline void ovl_plane_point(void *dst, const void *origin, const void *x, const void *y, const void *k)
{
    Vu0Vec w = vu0m_load(k), p = vu0m_scalev(vu0m_load(x), w.f[0], 3);

    p = vu0m_addv(vu0m_addv(p, vu0m_scalev(vu0m_load(y), w.f[1], 3), 3), vu0m_load(origin), 3);
    p.f[3] = 1.0f;
    vu0m_store(dst, p);
}
static inline void ovl_orbit_axes(const void *end, const void *start, const void *params, void *x, void *y, void *origin)
{
    Vu0Vec a = vu0m_load(start), k = vu0m_load(params), d = vu0m_scalev(vu0m_subv(vu0m_load(end), a, 3), k.f[0], 3);
    Vu0Vec up = vu0m_crossv(vu0m_vec(0.0f, -1.0f, 0.0f, 0.0f), d);
    float n = vu0m_max(k.f[2] - up.f[0], k.f[1]);

    vu0m_store(x, d);
    vu0m_store(origin, vu0m_addv(a, d, 3));
    vu0m_store(y, vu0m_scalev(up, vu0m_div(n, vu0m_len3v(up)), 3));
}
static inline void ovl_point_at_distance(void *dst, void *target, const void *origin, const void *k)
{
    Vu0Vec from = vu0m_load(origin), d = vu0m_subv(vu0m_load(target), from, 3), sq = vu0m_mulv(d, d, 3);
    float n = vu0m_load(k).f[3];

    sq.f[0] = vu0m_len3v(d); /* y and z of target are left as d.y * d.y and d.z * d.z */
    vu0m_store(target, sq);
    d = vu0m_addv(vu0m_scalev(vu0m_scalev(d, vu0m_div(1.0f, sq.f[0]), 3), n, 3), from, 3);
    d.f[3] = 1.0f;
    vu0m_store(dst, d);
}
static inline void ovl_trail_side(void *side, void *delta, const void *prev, const void *next)
{
    Vu0Vec from = vu0m_load(prev), d = vu0m_subv(vu0m_load(next), from, 3);
    float n = vu0m_sqrt(d.f[0] * d.f[0] + d.f[2] * d.f[2]), k = vu0m_div(1.0f, n);

    d = vu0m_vec(vu0m_clamp(d.f[0] * k), n, vu0m_clamp(d.f[2] * k), from.f[3]);
    vu0m_store(delta, d);
    vu0m_store(side, vu0m_vec(d.f[2] * 0.5f, 0.0f, d.f[0] * -0.5f, 0.0f));
}
static inline void ovl_center_triangle(void *rec, const void *a, const void *b, const void *c)
{
    Vu0Vec *r = (Vu0Vec *)rec, p = vu0m_load(a), q = vu0m_load(b), s = vu0m_load(c);

    r[0] = vu0m_scalev(vu0m_addv(vu0m_addv(p, q, 4), s, 4), 0.33333334f, 3);
    r[2] = vu0m_subv(p, r[0], 3);
    r[3] = vu0m_subv(q, r[0], 3);
    r[4] = vu0m_subv(s, r[0], 3);
    vu0m_zero(&r[5], 16);
}
#define OVL_APPLY_MATRIX(dst, m, v) vu0m_apply(dst, m, v)
#define OVL_PROJECT_POINT(dst, m, v) ovl_project_point(dst, m, v)
#define OVL_SCREEN_OFFSET(dst, m, v, origin) ovl_screen_offset(dst, m, v, origin)
#define OVL_SCREEN_OFFSET_SPLIT(dst, m, v, origin) ovl_screen_offset(dst, m, v, origin)
#define OVL_MUL_MATRIX(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define OVL_MUL_MATRIX_NR(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define OVL_MUL_MATRIX_DST_LAST(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define OVL_ROTATE_XY(m, sc) ovl_rotate_xy(m, sc)
#define OVL_ROTATE_XY_M_FIRST(m, sc) ovl_rotate_xy(m, sc)
#define OVL_ROTATE_XY_SPLIT(m, sc) ovl_rotate_xy(m, sc)
#define OVL_LERP_XYZ(dst, a, b, t) ovl_lerp_xyz(dst, a, b, VU0M_RAW(t))
#define OVL_PLANE_POINT(dst, origin, x, y, k) ovl_plane_point(dst, origin, x, y, k)
#define OVL_ORBIT_AXES(end, start, k, x, y, origin) ovl_orbit_axes(end, start, k, x, y, origin)
#define OVL_POINT_AT_DISTANCE(dst, target, origin, k) ovl_point_at_distance(dst, target, origin, k)
#define OVL_TRAIL_SIDE(side, delta, prev, next, bits) (ovl_trail_side(side, delta, prev, next), (bits) = 0x3F000000)
#define OVL_CENTER_TRIANGLE(rec, a, b, c) ovl_center_triangle(rec, a, b, c)
#define OVL_FTOI4XY_NR(dst, src) VU0_ABM_FTOI4XY(dst, src)
#define OVL_FTOI4XY(dst, src) VU0_ABM_FTOI4XY(dst, src)

/* ---- colours, fades and the camera node ----
 * k is a vector of rates; (int) cuts every lane.
 *   OVL_APPROACH(v, target, k)                    v += (target - v) * k.x
 *   OVL_APPROACH_FTOI0(v, target, k, out)         the same, out = (int)v
 *   OVL_APPROACH_2(v, target, k, v2, target2)     the same for v2, then k.y += (1 - k.y) * k.x
 *   OVL_APPROACH_2_NR(v, target, k, v2, target2)  the same, .set noreorder
 *   OVL_STEP(v, delta, k)                         v += delta * k.x, k.y += k.x
 *   OVL_STEP_FTOI0(v, delta, k, out)              the same, out = (int)v
 *   OVL_STEP_2(v, delta, k, v2, delta2)           v += delta * k.x, v2 += delta2 * k.x
 *   OVL_STEP_Y_FTOI0(v, delta, k, out)            v += delta * k.y, k.x += k.y, out = (int)v
 *   OVL_COPY_FTOI0(dst, src, out)                 dst = src, out = (int)src
 *   OVL_MUL_FTOI0(dst, a, b)                      dst = (int)(a * b)
 *   OVL_FADE_FTOI12(v, from, to)                  v = to + (from - to) * v.x / v.y as 20.12 fixed point; v holds integers
 *   OVL_FADE_FIX12(v, from, to)                   the same number, 4096 times the value, as floats
 *   OVL_COPY_2(dst, src, dst2, src2)              dst = src, dst2 = src2 (both read first)
 *   OVL_SUB_XYZW_2(dst, a, b, dst2, a2, b2)       dst = a - b, dst2 = a2 - b2
 *   OVL_SUB_XYZW_2_NR(dst, a, b, dst2, a2, b2)    the same, the last store under .set noreorder
 *   OVL_STORE_UNIT_W_ONE(u, one, u2)              u = u2 = (0, 0, 0, 1), one = (1, 1, 1, 1)
 *   OVL_STORE_UNIT_W_ONE_SPLIT(u, one, u2)        the same
 *   OVL_FILL_FTOI0(dst, bits)                     all lanes of dst = (int)the float with these bits
 *   OVL_ONE_FTOI0(one, src, out)                  one = (1, 1, 1, 1), out = (int)src
 *   OVL_LIGHT_INIT(src, dst, zero, zero2, one, one2, one3, one4)
 *                                                 dst = (float)src (integers), zero... = 0, one... = 1 in all lanes
 *   OVL_LIGHT_INIT_ONE_FIRST(src, dst, zero, zero2, one, one2, one3, one4)
 *                                                 the same
 *   OVL_CAMERA_TRACK_X(v)                         v[0] = v[1] + (v[0] - v[1]) * v[4].x for xyz, v[0].w = v[1].w
 *   OVL_CAMERA_TRACK_Y(v)                         v[2] = v[3] + (v[2] - v[3]) * v[4].y for xyz, v[2].w = v[3].w
 *   OVL_CAMERA_SHAKE(v)                           v[12].xyz *= v[13], v[9] = v[10] + v[11] * v[12] for xyz, v[9].w = v[10].w
 *   OVL_CAMERA_BACK(v, m)                         v[3] = (v[0].xyz - m * v[8].xyz, v[8].w), m three rows
 *   OVL_CAMERA_RESET(v)                           v[0..4], v[9], v[10], v[12] = (0, 0, 0, 1) */
static inline void vu0m_fill(void *d, float f)
{
    vu0m_store(d, vu0m_vec(f, f, f, f));
}
static inline void ovl_approach(void *v, const void *target, float k)
{
    Vu0Vec a = vu0m_load(v);

    vu0m_store(v, vu0m_addv(a, vu0m_scalev(vu0m_subv(vu0m_load(target), a, 4), k, 4), 4));
}
static inline void ovl_approach_2(void *v, const void *target, void *k, void *v2, const void *target2)
{
    float *rate = (float *)k;

    ovl_approach(v, target, rate[0]);
    ovl_approach(v2, target2, rate[0]);
    rate[1] += rate[0] * (1.0f - rate[1]);
}
static inline void ovl_step_2(void *v, const void *delta, const void *k, void *v2, const void *delta2)
{
    float rate = *(const float *)k;

    vu0m_store(v, vu0m_addv(vu0m_load(v), vu0m_scalev(vu0m_load(delta), rate, 4), 4));
    vu0m_store(v2, vu0m_addv(vu0m_load(v2), vu0m_scalev(vu0m_load(delta2), rate, 4), 4));
}
static inline void ovl_step(void *v, const void *delta, void *k)
{
    float *rate = (float *)k;

    vu0m_store(v, vu0m_addv(vu0m_load(v), vu0m_scalev(vu0m_load(delta), rate[0], 4), 4));
    rate[1] += rate[0];
}
static inline void ovl_step_y(void *v, const void *delta, void *k, void *out)
{
    float *rate = (float *)k;

    vu0m_store(v, vu0m_addv(vu0m_load(v), vu0m_scalev(vu0m_load(delta), rate[1], 4), 4));
    vu0m_store_ftoi(out, v, 0);
    rate[0] += rate[1];
}
static inline Vu0Vec ovl_fade(const void *v, const void *from, const void *to)
{
    Vu0Vec n = vu0m_itofv(vu0m_load(v), 0, 4), b = vu0m_load(to);

    return vu0m_addv(b, vu0m_scalev(vu0m_subv(vu0m_load(from), b, 4), vu0m_div(n.f[0], n.f[1]), 4), 4);
}
static inline void ovl_copy_2(void *dst, const void *src, void *dst2, const void *src2)
{
    Vu0Vec a = vu0m_load(src), b = vu0m_load(src2);

    vu0m_store(dst, a);
    vu0m_store(dst2, b);
}
static inline void ovl_fill_ftoi0(void *dst, float f)
{
    vu0m_fill(dst, f);
    vu0m_store_ftoi(dst, dst, 0);
}
static inline void ovl_light_init(const void *src, void *dst, void *zero, void *zero2, void *one, void *one2, void *one3, void *one4)
{
    vu0m_store(dst, vu0m_itofv(vu0m_load(src), 0, 4));
    vu0m_zero(zero, 16);
    vu0m_zero(zero2, 16);
    vu0m_fill(one, 1.0f);
    vu0m_fill(one2, 1.0f);
    vu0m_fill(one3, 1.0f);
    vu0m_fill(one4, 1.0f);
}
/* the camera node: vectors one after another, `lane` is 0 for the first pair and 1 for the second */
static inline void ovl_track(void *v, int lane)
{
    Vu0Vec *n = (Vu0Vec *)v, *a = n + lane * 2;

    *a = vu0m_addv(a[1], vu0m_scalev(vu0m_subv(a[0], a[1], 3), n[4].f[lane], 3), 3);
}
static inline void ovl_shake(void *v)
{
    Vu0Vec *n = (Vu0Vec *)v;

    n[12] = vu0m_mulv(n[12], n[13], 3);
    n[9] = vu0m_addv(n[10], vu0m_mulv(n[11], n[12], 3), 3);
}
static inline void ovl_camera_back(void *v, const void *m)
{
    Vu0Vec *n = (Vu0Vec *)v, row[4];

    __builtin_memcpy(row, m, 48);
    row[3] = row[2];
    row[3] = vu0m_xform(row, n[8].f[0], n[8].f[1], n[8].f[2], 0.0f);
    n[3] = vu0m_subv(n[0], row[3], 3);
    n[3].f[3] = n[8].f[3];
}
static inline void ovl_camera_reset(void *v)
{
    static const u8 index[8] = { 0, 1, 2, 3, 4, 9, 10, 12 };
    int i;

    for (i = 0; i < 8; i++) {
        vu0m_unit_w((Vu0Vec *)v + index[i]);
    }
}
#define OVL_APPROACH(v, target, k) ovl_approach(v, target, ((const float *)(k))[0])
#define OVL_APPROACH_FTOI0(v, target, k, out) (ovl_approach(v, target, ((const float *)(k))[0]), vu0m_store_ftoi(out, v, 0))
#define OVL_APPROACH_2(v, target, k, v2, target2) ovl_approach_2(v, target, k, v2, target2)
#define OVL_APPROACH_2_NR(v, target, k, v2, target2) ovl_approach_2(v, target, k, v2, target2)
#define OVL_STEP(v, delta, k) ovl_step(v, delta, k)
#define OVL_STEP_FTOI0(v, delta, k, out) (ovl_step(v, delta, k), vu0m_store_ftoi(out, v, 0))
#define OVL_STEP_2(v, delta, k, v2, delta2) ovl_step_2(v, delta, k, v2, delta2)
#define OVL_STEP_Y_FTOI0(v, delta, k, out) ovl_step_y(v, delta, k, out)
#define OVL_COPY_FTOI0(dst, src, out) (vu0m_copy(dst, src), vu0m_store_ftoi(out, dst, 0))
#define OVL_MUL_FTOI0(dst, a, b) vu0m_store(dst, vu0m_ftoiv(vu0m_mulv(vu0m_load(a), vu0m_load(b), 4), 0, 4))
#define OVL_FADE_FTOI12(v, from, to) vu0m_store(v, vu0m_ftoiv(ovl_fade(v, from, to), 12, 4))
#define OVL_FADE_FIX12(v, from, to) vu0m_store(v, vu0m_itofv(vu0m_ftoiv(ovl_fade(v, from, to), 12, 4), 0, 4))
#define OVL_COPY_2(dst, src, dst2, src2) ovl_copy_2(dst, src, dst2, src2)
#define OVL_SUB_XYZW_2(dst, a, b, dst2, a2, b2) (vu0m_sub(dst, a, b, 4), vu0m_sub(dst2, a2, b2, 4))
#define OVL_SUB_XYZW_2_NR(dst, a, b, dst2, a2, b2) (vu0m_sub(dst, a, b, 4), vu0m_sub(dst2, a2, b2, 4))
#define OVL_STORE_UNIT_W_ONE(u, one, u2) (vu0m_unit_w(u), vu0m_unit_w(u2), vu0m_fill(one, 1.0f))
#define OVL_STORE_UNIT_W_ONE_SPLIT(u, one, u2) (vu0m_unit_w(u), vu0m_unit_w(u2), vu0m_fill(one, 1.0f))
#define OVL_FILL_FTOI0(dst, bits) ovl_fill_ftoi0(dst, VU0M_RAW(bits))
#define OVL_ONE_FTOI0(one, src, out) (vu0m_fill(one, 1.0f), vu0m_store_ftoi(out, src, 0))
#define OVL_LIGHT_INIT(src, dst, zero, zero2, one, one2, one3, one4) ovl_light_init(src, dst, zero, zero2, one, one2, one3, one4)
#define OVL_LIGHT_INIT_ONE_FIRST(src, dst, zero, zero2, one, one2, one3, one4) ovl_light_init(src, dst, zero, zero2, one, one2, one3, one4)
#define OVL_CAMERA_TRACK_X(v) ovl_track(v, 0)
#define OVL_CAMERA_TRACK_Y(v) ovl_track(v, 1)
#define OVL_CAMERA_SHAKE(v) ovl_shake(v)
#define OVL_CAMERA_BACK(v, m) ovl_camera_back(v, m)
#define OVL_CAMERA_RESET(v) ovl_camera_reset(v)

/* ---- quadword copies and other plain instructions ----
 * The copies named _A3 go through $a3 like MMI_COPY_VEC_A3, _VF31 and _ROW through $vf31. In the split halves the extra operand
 * only keeps its address alive.
 *   OVL_LQ_A3_IN2(dst, src)                 $a3 = src
 *   OVL_SQ_A3_IN2(dst, src)                 dst = $a3
 *   OVL_LQ_A3_M(dst, src)                   $a3 = src, the address folded into the instruction
 *   OVL_SQ_A3_M(dst)                        dst = $a3, the same
 *   OVL_LQ_A3_IN3(dst, src)                 $a3 = src
 *   OVL_SQ_A3_S2(dst)                       dst = $a3, for a dst that the PS2 compiler keeps in $s2
 *   OVL_COPY_VEC_A3_IN3(dst, src, other)    dst = src
 *   OVL_COPY_VEC2_A3(dst, src, dst2, src2)  dst = src, dst2 = src2
 *   OVL_ZERO_128(q)                         q = 0, a 128-bit variable
 *   OVL_MOVE_ZERO(i)                        i = 0 as an instruction of its own
 *   OVL_COPY_VEC_VF31_M(dst, src)           dst = src, VU0_COPY_VEC_VF31 of vu0.h that names the memory it reads and writes instead of all
 *                                           memory: the PS2 compiler keeps other values in registers across it (draw_gap_trail)
 *   OVL_COPY_ROW(v, off, src)               the vector at the offset off of v = src
 *   OVL_COPY_ROW_2(v, off, off2, src)       the same for two offsets
 *   OVL_LENGTH_XYZ_VF31(out, v)             out = |v.xyz|
 *   OVL_DISTANCE_XYZ_VF31(out, a, b)        out = |a.xyz - b.xyz| */
#define OVL_LQ_A3_IN2(dst, src) MMI_COPY_LQ_A3(src)
#define OVL_SQ_A3_IN2(dst, src) MMI_COPY_SQ_A3(dst)
#define OVL_LQ_A3_M(dst, src) MMI_COPY_LQ_A3(src)
#define OVL_SQ_A3_M(dst) MMI_COPY_SQ_A3(dst)
#define OVL_LQ_A3_IN3(dst, src) MMI_COPY_LQ_A3(src)
#define OVL_SQ_A3_S2(dst) MMI_COPY_SQ_A3(dst)
#define OVL_COPY_VEC_A3_IN3(dst, src, other) vu0m_copy(dst, src)
#define OVL_COPY_VEC2_A3(dst, src, dst2, src2) (vu0m_copy(dst, src), vu0m_copy(dst2, src2))
#define OVL_ZERO_128(q) VU0M_SET_VEC(q, vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f))
#define OVL_MOVE_ZERO(i) ((i) = 0)
#define OVL_COPY_VEC_VF31_M(dst, src) vu0m_copy(dst, src)
#define OVL_COPY_ROW(v, off, src) vu0m_copy((u8 *)(v) + (off), src)
#define OVL_COPY_ROW_2(v, off, off2, src) (vu0m_copy((u8 *)(v) + (off), src), vu0m_copy((u8 *)(v) + (off2), src))
#define OVL_LENGTH_XYZ_VF31(out, v) ((out) = vu0m_len3(v))
#define OVL_DISTANCE_XYZ_VF31(out, a, b) ((out) = vu0m_sqrt(vu0m_dist2(a, b)))

/* ---- single steps, for places where the operation is spread over other code ---- */
#define OVL_SCALE_VF29_BY_VF30X() vu0m_store3(&vu0_regs.vf[29], vu0m_scalev(vu0_regs.vf[31], vu0_regs.vf[30].f[0], 3))

/* ---- vertex loops ----
 * n > 0 points of src with the 4x4 matrix M in $vf1-$vf4 (VU0_LOAD_MATRIX_ROWS). src, dst and n are variables; the PS2 loops advance them.
 *   OVL_PROJECT_POINTS(src, dst, n)             p = M * *src++, *dst++ = (p.xyz / p.w, 1 / p.w)
 *   OVL_PROJECT_POINTS_PIPELINED(src, dst, n)   the same, reads one point too many
 *   OVL_PROJECT_POINTS_S16(src, dst, n)         the same from three s16 per point
 *   OVL_PROJECT_POINTS_BOTH(src, dst, n, dst2, m2)
 *                                               OVL_PROJECT_POINTS, and *dst2++ = m2 * *src
 *   OVL_LOAD_MATRIX_PAIR(m, m2)                 $vf1-$vf4 = m, $vf9-$vf12 = m2
 *   OVL_PROJECT_POINTS_DEPTH(limits, src, dst, n, dst2, depth)
 *                                               the same with m2 in $vf9-$vf12, and *depth++ = p.w * limits.x + I, limited to
 *                                               limits.y..I, plus $vf21.x (0 in the mesh renderers).
 *                                               limits: number of the register that holds the two factors
 *   OVL_PROJECT_POINTS_KEEP_W(m, src, dst, n)   p = m * *src++, *dst++ = (p.xyz / p.w, p.w)
 *   OVL_TRANSFORM_POINTS(m, v, n)               *v = m * *v, v++ */
/* the matrix in $vf<row>.. times v */
static inline Vu0Vec ovl_xform(int row, Vu0Vec v)
{
    return vu0m_xform(&vu0_regs.vf[row], v.f[0], v.f[1], v.f[2], v.f[3]);
}

static inline Vu0Vec ovl_perspective(Vu0Vec p)
{
    float q = vu0m_div(1.0f, p.f[3]);

    p = vu0m_scalev(p, q, 3);
    p.f[3] = q;
    return p;
}

/* three s16 with frac fraction bits; w is given as an s16 as well */
static inline Vu0Vec ovl_load_s16(const void *src, s32 w, int frac)
{
    s16 h[3];
    Vu0Vec v;

    __builtin_memcpy(h, src, sizeof(h));
    v.i[0] = h[0];
    v.i[1] = h[1];
    v.i[2] = h[2];
    v.i[3] = w;
    return vu0m_itofv(v, frac, 4);
}

static inline void ovl_project_points(const void *src, void *dst, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++) {
        vu0m_store((u8 *)dst + i * 16, ovl_perspective(ovl_xform(1, vu0m_load((const u8 *)src + i * 16))));
    }
}

static inline void ovl_project_points_s16(const void *src, void *dst, s32 n)
{
    s32 i;

    for (i = 0; i < n; i++) {
        vu0m_store((u8 *)dst + i * 16, ovl_perspective(ovl_xform(1, ovl_load_s16((const u8 *)src + i * 6, 1, 0))));
    }
}

static inline void ovl_project_points_both(const void *src, void *dst, s32 n, void *dst2)
{
    s32 i;

    for (i = 0; i < n; i++) {
        Vu0Vec v = vu0m_load((const u8 *)src + i * 16);

        vu0m_store((u8 *)dst2 + i * 16, ovl_xform(9, v));
        vu0m_store((u8 *)dst + i * 16, ovl_perspective(ovl_xform(1, v)));
    }
}

/* w * limits.x + I, limited to limits.y..I */
static inline float ovl_fog(float w, int limits)
{
    float fog = w * vu0_regs.vf[limits].f[0] + vu0_regs.i;

    fog = fog < vu0_regs.i ? fog : vu0_regs.i;
    return fog > vu0_regs.vf[limits].f[1] ? fog : vu0_regs.vf[limits].f[1];
}

static inline void ovl_project_points_depth(int limits, const void *src, void *dst, s32 n, void *dst2, void *depth)
{
    s32 i;

    for (i = 0; i < n; i++) {
        float fog = vu0_regs.vf[21].f[0] + ovl_fog(ovl_xform(1, vu0m_load((const u8 *)src + i * 16)).f[3], limits);

        __builtin_memcpy((u8 *)depth + i * 4, &fog, 4);
    }
    ovl_project_points_both(src, dst, n, dst2);
}

static inline void ovl_project_points_keep_w(const void *m, const void *src, void *dst, s32 n)
{
    s32 i;

    vu0m_load4(&vu0_regs.vf[1], m);
    for (i = 0; i < n; i++) {
        Vu0Vec p = ovl_xform(1, vu0m_load((const u8 *)src + i * 16));

        vu0m_store((u8 *)dst + i * 16, vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3));
    }
}

static inline void ovl_transform_points(const void *m, void *v, s32 n)
{
    s32 i;

    vu0m_load4(&vu0_regs.vf[1], m);
    for (i = 0; i < n; i++) {
        vu0m_store((u8 *)v + i * 16, ovl_xform(1, vu0m_load((u8 *)v + i * 16)));
    }
}
#define OVL_PROJECT_POINTS(src, dst, n) ovl_project_points(src, dst, n)
#define OVL_PROJECT_POINTS_PIPELINED(src, dst, n) ovl_project_points(src, dst, n)
#define OVL_PROJECT_POINTS_S16(src, dst, n) ovl_project_points_s16(src, dst, n)
#define OVL_PROJECT_POINTS_BOTH(src, dst, n, dst2, m2) (vu0m_load4(&vu0_regs.vf[9], m2), ovl_project_points_both(src, dst, n, dst2))
#define OVL_LOAD_MATRIX_PAIR(m, m2) (vu0m_load4(&vu0_regs.vf[1], m), vu0m_load4(&vu0_regs.vf[9], m2))
#define OVL_PROJECT_POINTS_DEPTH(limits, src, dst, n, dst2, depth) ovl_project_points_depth(limits, src, dst, n, dst2, depth)
#define OVL_PROJECT_POINTS_KEEP_W(m, src, dst, n) ovl_project_points_keep_w(m, src, dst, n)
#define OVL_TRANSFORM_POINTS(m, v, n) ovl_transform_points(m, v, n)

/* ---- textured meshes ----
 * Registers of the mesh renderers: $vf1-$vf4 vertex to screen, $vf5-$vf8 normal to texture coordinate, $vf9-$vf11 normal to light,
 * $vf13-$vf16 light to colour, $vf18 the normal, $vf19 the base colour, $vf20 the screen size (VU0_SET_GUARD_BAND), $vf21 zero,
 * $vf22-$vf24 the projected corners a, b, c, $vf25 (1, 1, 1, 0), $vf12 (0.5, 0.5, 0, 0), I = 255. vf is the register number of a corner,
 * p the place in the packet.
 *   OVL_ZERO_VF21()                          $vf21 = 0
 *   OVL_LUI_255(r)  OVL_SET_I(r)             r = the bits of 255.0f; I = the float with the bits r
 *   OVL_QMTC2_64(vf, v)                      $vf.xy = the 64 bits of v
 *   OVL_LOAD_ROWS4(r0, r1, r2, r3, m)        the registers = the rows of m
 *   OVL_LOAD_ROWS3(r0, r1, r2, m)            the first three
 *   OVL_LOAD_2(r0, p0, r1, p1)               $vf<r0> = *p0, $vf<r1> = *p1
 *   OVL_MUL_MATRIX_VF31(dst, m, a)           dst = m * a (4x4)
 *   OVL_XFORM_POINT_VF1(dst, v)              dst = ($vf1-$vf4) * v
 *   OVL_FACE_NORMAL(dst, a, b, c)            loads the corners; dst = (b - a) x (c - a), dst.w undefined. a, b, c are addresses as integers
 *   OVL_FACE_NORMAL_DST2(dst, a, b, c)       the same
 *   OVL_FACE_NORMAL_SPLIT(dst, a, b, c)      the same
 *   OVL_LOAD_CORNERS(a, b, c)                only loads the corners
 *   OVL_FACE_NORMAL_LOADED(dst)  _SPLIT      the normal of loaded corners
 *   OVL_OFF_SCREEN(flags)                    flags != 0 if a corner has x, y or w <= 0, or x, y >= the screen size
 *   OVL_OFF_SCREEN_BLOCK  _BLOCK4  _SPLIT    the same
 *   OVL_PUT_STQ(vf, p, st)                   *p = st.xyz * corner.w
 *   OVL_PUT_STQ_S16(vf, p, uv)               *p = (u, v, 1) * corner.w, two s16 with 12 fraction bits
 *   OVL_PUT_STQ_NORMAL(vf, p, normal)        $vf18 = normal, *p = ((texture * $vf18).xy + $vf25) * $vf12 and $vf25.z, times corner.w
 *   OVL_PUT_LIT_COLOR(p)                     *p = colour matrix * max(light * $vf18, 0) * base colour, xyz limited to 0..I, as
 *                                            integers. The light goes in with w = 1, so row $vf16 is the ambient colour
 *   OVL_PUT_LIT_COLOR_NORMAL(p, normal)      the same after $vf18 = normal
 *   OVL_PUT_LIT_COLOR_VF31(p, normal)        the same, normal in $vf31
 *   OVL_PUT_XYZ(vf, p)                       *p = corner.xy with 4 fraction bits, zw as integers
 *   OVL_PUT_XYZF(vf, p)                      *p = corner with 4 fraction bits
 *   OVL_PUT_XYZF_2(vf, p, q)                 the same to *p and *q */
static inline Vu0Vec ovl_zero(void) { return vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f); }

static inline void ovl_face_normal(void *dst)
{
    vu0m_store(dst, vu0m_crossv(vu0m_subv(vu0_regs.vf[23], vu0_regs.vf[22], 3), vu0m_subv(vu0_regs.vf[24], vu0_regs.vf[22], 3)));
}

static inline void ovl_load_corners(const void *a, const void *b, const void *c)
{
    vu0_regs.vf[22] = vu0m_load(a);
    vu0_regs.vf[23] = vu0m_load(b);
    vu0_regs.vf[24] = vu0m_load(c);
}

/* the PS2 status flags of d: 0x40 zero, 0x80 negative */
static inline int ovl_sign_flags(float d) { return d < 0.0f ? 0x80 : d == 0.0f ? 0x40 : 0; }

static inline int ovl_off_screen(void)
{
    const Vu0Vec *zero = &vu0_regs.vf[21], *size = &vu0_regs.vf[20];
    int i, flags = 0;

    for (i = 22; i <= 24; i++) {
        const Vu0Vec *v = &vu0_regs.vf[i];

        flags |= ovl_sign_flags(v->f[0] - zero->f[0]) | ovl_sign_flags(v->f[1] - zero->f[1]) | ovl_sign_flags(v->f[3] - zero->f[3]);
        flags |= ovl_sign_flags(size->f[0] - v->f[0]) | ovl_sign_flags(size->f[1] - v->f[1]);
    }
    return flags;
}

/* st.xyz times the w of a corner */
static inline Vu0Vec ovl_stq(int corner, Vu0Vec st) { return vu0m_scalev(st, vu0_regs.vf[corner].f[3], 3); }

static inline Vu0Vec ovl_load_uv(const void *uv)
{
    s16 h[3];

    __builtin_memcpy(h, uv, 4);
    h[2] = 4096;
    return ovl_load_s16(h, 0, 12);
}

/* ((texture matrix * v).xy + $vf25) * scale and $vf25.z */
static inline Vu0Vec ovl_normal_st(Vu0Vec v, Vu0Vec scale)
{
    v = vu0m_mulv(vu0m_addv(ovl_xform(5, v), vu0_regs.vf[25], 2), scale, 4);
    v.f[2] = vu0_regs.vf[25].f[2];
    return v;
}

static inline Vu0Vec ovl_light(Vu0Vec n)
{
    Vu0Vec *row = &vu0_regs.vf[9];
    Vu0Vec l;
    int i;

    for (i = 0; i < 3; i++) {
        l.f[i] = vu0m_max((row[0].f[i] * n.f[0] + row[1].f[i] * n.f[1]) + row[2].f[i] * n.f[2], 0.0f);
    }
    l.f[3] = 1.0f;
    return ovl_xform(13, l);
}

static inline void ovl_put_lit_color(void *p, Vu0Vec normal)
{
    vu0m_store(p, vu0m_ftoiv(vu0m_clampv(vu0m_mulv(ovl_light(normal), vu0_regs.vf[19], 4), 0.0f, vu0_regs.i, 3), 0, 4));
}

static inline void ovl_put_xyz(int corner, void *p)
{
    Vu0Vec v = vu0_regs.vf[corner];
    Vu0Vec xy = vu0m_ftoiv(v, 4, 2);

    v = vu0m_ftoiv(v, 0, 4);
    v.i[0] = xy.i[0];
    v.i[1] = xy.i[1];
    vu0m_store(p, v);
}

static inline void ovl_put_xyzf(int corner, void *p) { vu0m_store(p, vu0m_ftoiv(vu0_regs.vf[corner], 4, 4)); }

#define OVL_ZERO_VF21() ((void)(vu0_regs.vf[21] = ovl_zero()))
#define OVL_LUI_255(r) ((r) = 0x437f0000)
#define OVL_QMTC2_64(reg, v) \
    do { \
        __typeof__(v) _v = (v); \
        __builtin_memcpy(&vu0_regs.vf[reg], &_v, 8); \
    } while (0)
#define OVL_SET_I(r) ((void)(vu0_regs.i = vu0m_float((s32)(r))))
#define OVL_LOAD_ROWS4(r0, r1, r2, r3, m) (OVL_LOAD_ROWS3(r0, r1, r2, m), VU0_LQC2(r3, 48, m))
#define OVL_LOAD_ROWS3(r0, r1, r2, m) (VU0_LQC2(r0, 0, m), VU0_LQC2(r1, 16, m), VU0_LQC2(r2, 32, m))
#define OVL_LOAD_2(r0, p0, r1, p1) (VU0_LQC2(r0, 0, p0), VU0_LQC2(r1, 0, p1))
#define OVL_MUL_MATRIX_VF31(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define OVL_XFORM_POINT_VF1(dst, v) vu0m_store(dst, ovl_xform(1, vu0m_load(v)))
#define OVL_FACE_NORMAL(dst, a, b, c) (ovl_load_corners((const void *)(a), (const void *)(b), (const void *)(c)), ovl_face_normal(dst))
#define OVL_FACE_NORMAL_DST2(dst, a, b, c) OVL_FACE_NORMAL(dst, a, b, c)
#define OVL_FACE_NORMAL_SPLIT(dst, a, b, c) OVL_FACE_NORMAL(dst, a, b, c)
#define OVL_LOAD_CORNERS(a, b, c) ovl_load_corners((const void *)(a), (const void *)(b), (const void *)(c))
#define OVL_FACE_NORMAL_LOADED_SPLIT(dst) ovl_face_normal(dst)
#define OVL_FACE_NORMAL_LOADED(dst) ovl_face_normal(dst)
#define OVL_OFF_SCREEN(flags) ((flags) = ovl_off_screen())
#define OVL_OFF_SCREEN_BLOCK(flags) ((flags) = ovl_off_screen())
#define OVL_OFF_SCREEN_BLOCK4(flags) ((flags) = ovl_off_screen())
#define OVL_OFF_SCREEN_SPLIT(flags) ((flags) = ovl_off_screen())
#define OVL_PUT_STQ(corner, p, st) vu0m_store(p, ovl_stq(corner, vu0m_load(st)))
#define OVL_PUT_STQ_S16(corner, p, uv) vu0m_store(p, ovl_stq(corner, ovl_load_uv(uv)))
#define OVL_PUT_STQ_NORMAL(corner, p, normal) \
    (VU0_LQC2(18, 0, normal), vu0m_store(p, ovl_stq(corner, ovl_normal_st(vu0_regs.vf[18], vu0_regs.vf[12]))))
#define OVL_PUT_LIT_COLOR(p) ovl_put_lit_color(p, vu0_regs.vf[18])
#define OVL_PUT_LIT_COLOR_NORMAL(p, normal) (VU0_LQC2(18, 0, normal), ovl_put_lit_color(p, vu0_regs.vf[18]))
#define OVL_PUT_LIT_COLOR_VF31(p, normal) ovl_put_lit_color(p, vu0m_load(normal))
#define OVL_PUT_XYZ(corner, p) ovl_put_xyz(corner, p)
#define OVL_PUT_XYZF(corner, p) ovl_put_xyzf(corner, p)
#define OVL_PUT_XYZF_2(corner, p, q) (ovl_put_xyzf(corner, p), ovl_put_xyzf(corner, q))

/* ---- textured meshes, forms that one renderer uses ----
 * Registers as above. $vf17: scroll offset, or the fog factors.
 *   OVL_ZERO_VF21_LOAD_2(r0, p0, r1, p1)  _3 OVL_ZERO_VF21 and two or three loads
 *   OVL_LOAD_ROWS3_AND(r0, r1, r2, m, r, p)  OVL_LOAD_ROWS3 and $vf<r> = *p
 *   OVL_LOAD_ROWS_0122(r0, r1, r2, r3, m)    rows 0, 1, 2, 2 of m
 *   OVL_LOAD_ROWS4_PAIRS(r0, r1, r2, r3, m)  OVL_LOAD_ROWS4 in two statements
 *   OVL_LIT_MESH_SETUP(fog, m)               I = 255, the screen size, $vf21 = 0, $vf17 = fog, $vf1-$vf4 = m
 *   OVL_XFORM_POINT_VF26(dst, v, m)          dst = m * v
 *   OVL_XFORM_VF18(dst, v)                   dst = $vf18 = ($vf5-$vf8) * v
 *   OVL_PROJECT_CORNER(vf, v, st, p)         corner = M * v, divided by its w (w kept); p[0] = st.xyz / w, p[2] = corner with fog in w, 4
 *                                            fraction bits; fog = w * $vf17.x + I, limited to $vf17.y..I
 *   OVL_PROJECT_CORNER_S16(vf, dst, v)       dst = corner = M * v for three s16, (xyz / w, 1 / w)
 *   OVL_PROJECT_S16_VF31(vf, v)              corner = ($vf10-$vf13) * (v.xyz - $vf19.xyz, 1), v three s16; divided by its w, which
 *                                            becomes 1
 *   OVL_XYZF_VF31(vf)                        $vf31 = corner with 4 fraction bits
 *   OVL_LOAD_STQ_VF31(vf, st)                $vf31 = st.xyz * corner.w
 *   OVL_PUT_STQ_SCROLL(vf, p, normal)        as OVL_PUT_STQ_NORMAL with the scale in $vf19, plus $vf17.xy
 *   OVL_PUT_STQ_SCROLL_POSITION(vf, p, normal, v)
 *                                            the same plus (texture * v) * $vf16
 *   OVL_PUT_STQ_SCROLL_POSITION_2(vf, p, normal, v)
 *                                            the same, and p[11] with the texture matrix $vf9-$vf12 for v and the offset $vf15
 *   OVL_PUT_STQ_S16_SHIFTED(vf, p, uv)       p[11] = OVL_PUT_STQ_S16 with $vf19.xy added to uv
 *   OVL_PUT_STQ_NORMAL_S16(vf, p, normal)    p[22] = OVL_PUT_STQ_NORMAL for three s16 with 12 fraction bits
 *   OVL_PUT_STQ_NORMAL_TO(vf, dst, p, normal)
 *                                            dst = $vf5-$vf8 * (normal, three s16 with 12 fraction bits); *p as OVL_PUT_STQ_NORMAL with
 *                                            the scale in $vf19
 *   OVL_PUT_XYZF_RAISED(vf, p)  _2           corner.z += $vf17.z, then OVL_PUT_XYZF, _2: also to p[11]
 *   OVL_PUT_XYZF_AND(vf, p, off)             OVL_PUT_XYZF to p and p + off bytes
 *   OVL_PUT_XYZF_3(vf, p, unused)            OVL_PUT_XYZF to p[0], p[11] and p[22]
 *   OVL_PUT_XYZF_FOG(vf, p, f)               corner.w = f, then OVL_PUT_XYZF
 *   OVL_SET_CORNER_FOG(vf, f)                corner.w = f
 *   OVL_FOG_XYZF_VF31(vf, f)                 corner.w = f, $vf31 = corner with 4 fraction bits
 *   OVL_PUT_LIT_RGBA(p, normal, color)       $vf18 = normal, *p = color.xyz * light colour, limited to 0..I, and color.w, as integers
 *   OVL_PUT_LIT_RGBA_COLOR2(p, normal, color)
 *                                            the same
 *   OVL_LIT_RGBA_VF31(p, normal, color)      the same, left in $vf31
 *   OVL_BLEND_VF5_VF6(dst, t)                dst = $vf5 * (1 - t) + $vf6 * t
 *   OVL_PROJECT_ORIGIN(m, v)                 $vf17.xyz = (m * v).xyz / w
 *   OVL_ENV_DIRECTION(dst, v)                p = ($vf5-$vf8) * v, dst.xyz = p.xyz / p.w - $vf17.xyz
 *   OVL_NORMALIZE_VF29(v)                    v.xyz /= |v.xyz| in $vf29, v.w left over
 *   OVL_PUT_ENV_CORNER(vf, p, dir)           p[0] = (dir.xy + 1) * $vf16 and 1, times corner.w; p[1] = base colour with the alpha times
 *                                            1 - |(light * $vf18).xy|, limited to 0..I, as integers;
 *                                            p[10] = ((($vf12-$vf15) * $vf18).xy squared + 1) * $vf26 and 1, times corner.w */
static inline void ovl_project_corner(int corner, const void *v, const void *st, void *p)
{
    Vu0Vec *c = &vu0_regs.vf[corner], xyzf;
    float q;

    *c = ovl_xform(1, vu0m_load(v));
    q = vu0m_div(1.0f, c->f[3]);
    vu0m_store(p, vu0m_scalev(vu0m_load(st), q, 3));
    *c = vu0m_scalev(*c, q, 3);
    xyzf = *c;
    xyzf.f[3] = ovl_fog(c->f[3], 17);
    vu0m_store((u8 *)p + 32, vu0m_ftoiv(xyzf, 4, 4));
}

/* the texture coordinate of a normal ($vf18) and a position, two passes if p2 is not 0 */
static inline void ovl_put_stq_scroll_position(int corner, void *p, void *p2, const void *v)
{
    Vu0Vec st = ovl_normal_st(vu0_regs.vf[18], vu0_regs.vf[19]), pos = vu0m_load(v), shift;

    shift = vu0m_addv(vu0m_mulv(ovl_xform(5, pos), vu0_regs.vf[16], 2), vu0_regs.vf[17], 2);
    shift = vu0m_addv(shift, st, 2);
    shift.f[2] = vu0_regs.vf[25].f[2];
    shift.f[3] = vu0_regs.vf[0].f[3] + vu0_regs.vf[25].f[3];
    shift = ovl_stq(corner, shift);
    vu0m_store(p, shift);
    if (p2 != 0) {
        Vu0Vec second = vu0m_addv(vu0m_mulv(ovl_xform(9, pos), vu0_regs.vf[16], 2), vu0_regs.vf[15], 2);

        second = ovl_stq(corner, vu0m_addv(second, st, 2));
        shift.f[0] = second.f[0];
        shift.f[1] = second.f[1];
        vu0m_store(p2, shift);
    }
}

static inline void ovl_put_stq_scroll(int corner, void *p)
{
    vu0m_store(p, ovl_stq(corner, vu0m_addv(ovl_normal_st(vu0_regs.vf[18], vu0_regs.vf[19]), vu0_regs.vf[17], 2)));
}

static inline Vu0Vec ovl_lit_rgba(const void *normal, const void *color)
{
    vu0_regs.vf[18] = vu0m_load(normal);
    return vu0m_ftoiv(vu0m_clampv(vu0m_mulv(vu0m_load(color), ovl_light(vu0_regs.vf[18]), 3), 0.0f, vu0_regs.i, 3), 0, 4);
}

static inline void ovl_put_stq_normal_to(int corner, void *dst, void *p, const void *normal)
{
    Vu0Vec v;

    vu0_regs.vf[18] = ovl_load_s16(normal, 4096, 12);
    v = ovl_xform(5, vu0_regs.vf[18]);
    vu0m_store(dst, v);
    v = vu0m_mulv(vu0m_addv(v, vu0_regs.vf[25], 2), vu0_regs.vf[19], 2);
    v.f[2] = vu0_regs.vf[25].f[2];
    vu0m_store(p, ovl_stq(corner, v));
}

static inline void ovl_env_direction(void *dst, const void *v)
{
    Vu0Vec p = ovl_xform(5, vu0m_load(v));

    vu0m_store(dst, vu0m_subv(vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3), vu0_regs.vf[17], 3));
}

static inline void ovl_blend(void *dst, float t)
{
    vu0m_store(dst, vu0m_addv(vu0m_scalev(vu0_regs.vf[6], t, 4), vu0m_scalev(vu0_regs.vf[5], 1.0f - t, 4), 4));
}

static inline void ovl_project_vf31(int corner)
{
    Vu0Vec v = ovl_xform(10, vu0m_subv(vu0_regs.vf[31], vu0_regs.vf[19], 3));

    vu0_regs.vf[corner] = vu0m_scalev(v, vu0m_div(1.0f, v.f[3]), 4);
}

static inline void ovl_put_env_corner(int corner, void *p, const void *dir)
{
    const Vu0Vec *normal = &vu0_regs.vf[18], *one = &vu0_regs.vf[25], *light = &vu0_regs.vf[9];
    Vu0Vec v = vu0m_mulv(vu0m_addv(vu0m_load(dir), *one, 2), vu0_regs.vf[16], 4);
    float x, y, length;

    v.f[2] = one->f[2];
    vu0m_store(p, ovl_stq(corner, v));
    x = (light[0].f[0] * normal->f[0] + light[1].f[0] * normal->f[1]) + light[2].f[0] * normal->f[2];
    y = (light[0].f[1] * normal->f[0] + light[1].f[1] * normal->f[1]) + light[2].f[1] * normal->f[2];
    length = vu0_regs.vf[21].f[3] + vu0m_sqrt(x * x + y * y);
    v = vu0m_vec(one->f[0], one->f[1], one->f[2], 1.0f - length);
    vu0m_store((u8 *)p + 16, vu0m_ftoiv(vu0m_clampv(vu0m_mulv(v, vu0_regs.vf[19], 4), 0.0f, vu0_regs.i, 4), 0, 4));
    v = ovl_xform(12, *normal);
    v = vu0m_addv(vu0m_mulv(v, v, 2), *one, 2);
    v.f[3] = length;
    v = vu0m_mulv(v, vu0_regs.vf[26], 4);
    v.f[2] = one->f[2];
    vu0m_store((u8 *)p + 160, ovl_stq(corner, v));
}

#define OVL_ZERO_VF21_LOAD_2(r0, p0, r1, p1) (OVL_ZERO_VF21(), OVL_LOAD_2(r0, p0, r1, p1))
#define OVL_ZERO_VF21_LOAD_3(r0, p0, r1, p1, r2, p2) (OVL_ZERO_VF21_LOAD_2(r0, p0, r1, p1), VU0_LQC2(r2, 0, p2))
#define OVL_LOAD_ROWS3_AND(r0, r1, r2, m, r, p) (OVL_LOAD_ROWS3(r0, r1, r2, m), VU0_LQC2(r, 0, p))
#define OVL_LOAD_ROWS_0122(r0, r1, r2, r3, m) (OVL_LOAD_ROWS3(r0, r1, r2, m), VU0_LQC2(r3, 32, m))
#define OVL_LOAD_ROWS4_PAIRS(r0, r1, r2, r3, m) OVL_LOAD_ROWS4(r0, r1, r2, r3, m)
#define OVL_LIT_MESH_SETUP(fog, m) \
    (VU0_SET_I_255(), VU0_SET_GUARD_BAND(20), OVL_ZERO_VF21(), VU0_LQC2(17, 0, fog), VU0_LOAD_MATRIX_ROWS(m))
#define OVL_XFORM_POINT_VF26(dst, v, m) vu0m_apply(dst, m, v)
#define OVL_XFORM_VF18(dst, v) (vu0_regs.vf[18] = ovl_xform(5, vu0m_load(v)), VU0_SQC2(18, 0, dst))
#define OVL_PROJECT_CORNER(corner, v, st, p) ovl_project_corner(corner, v, st, p)
#define OVL_PROJECT_CORNER_S16(corner, dst, v) \
    (vu0_regs.vf[corner] = ovl_perspective(ovl_xform(1, ovl_load_s16(v, 1, 0))), VU0_SQC2(corner, 0, dst))
#define OVL_PROJECT_S16_VF31(corner, v) ((void)(vu0_regs.vf[31] = ovl_load_s16((v), 1, 0)), ovl_project_vf31(corner))
#define OVL_XYZF_VF31(corner) ((void)(vu0_regs.vf[31] = vu0m_ftoiv(vu0_regs.vf[corner], 4, 4)))
#define OVL_LOAD_STQ_VF31(corner, st) ((void)(vu0_regs.vf[31] = ovl_stq(corner, vu0m_load(st))))
#define OVL_PUT_STQ_SCROLL(corner, p, normal) (VU0_LQC2(18, 0, normal), ovl_put_stq_scroll(corner, p))
#define OVL_PUT_STQ_SCROLL_POSITION(corner, p, normal, v) (VU0_LQC2(18, 0, normal), ovl_put_stq_scroll_position(corner, p, 0, v))
#define OVL_PUT_STQ_SCROLL_POSITION_2(corner, p, normal, v) \
    (VU0_LQC2(18, 0, normal), ovl_put_stq_scroll_position(corner, p, (u8 *)(p) + 176, v))
#define OVL_PUT_STQ_S16_SHIFTED(corner, p, uv) \
    vu0m_store((u8 *)(p) + 176, ovl_stq(corner, vu0m_addv(ovl_load_uv(uv), vu0_regs.vf[19], 2)))
#define OVL_PUT_STQ_NORMAL_S16(corner, p, normal) \
    (vu0_regs.vf[18] = ovl_load_s16(normal, 4096, 12), \
     vu0m_store((u8 *)(p) + 352, ovl_stq(corner, ovl_normal_st(vu0_regs.vf[18], vu0_regs.vf[12]))))
#define OVL_PUT_STQ_NORMAL_TO(corner, dst, p, normal) ovl_put_stq_normal_to(corner, dst, p, normal)
#define OVL_PUT_XYZF_RAISED(corner, p) (vu0_regs.vf[corner].f[2] += vu0_regs.vf[17].f[2], ovl_put_xyzf(corner, p))
#define OVL_PUT_XYZF_RAISED_2(corner, p) (OVL_PUT_XYZF_RAISED(corner, p), ovl_put_xyzf(corner, (u8 *)(p) + 176))
#define OVL_PUT_XYZF_AND(corner, p, off) (ovl_put_xyzf(corner, p), ovl_put_xyzf(corner, (u8 *)(p) + (off)))
#define OVL_PUT_XYZF_3(corner, p, unused) (OVL_PUT_XYZF_AND(corner, p, 176), ovl_put_xyzf(corner, (u8 *)(p) + 352))
#define OVL_PUT_XYZF_FOG(corner, p, fog) (OVL_SET_CORNER_FOG(corner, fog), ovl_put_xyzf(corner, p))
#define OVL_SET_CORNER_FOG(corner, fog) ((void)(vu0_regs.vf[corner].f[3] = vu0_regs.vf[21].f[3] + VU0M_RAW(fog)))
#define OVL_FOG_XYZF_VF31(corner, fog) (OVL_SET_CORNER_FOG(corner, fog), OVL_XYZF_VF31(corner))
#define OVL_PUT_LIT_RGBA(p, normal, color) vu0m_store(p, ovl_lit_rgba(normal, color))
#define OVL_PUT_LIT_RGBA_COLOR2(p, normal, color) OVL_PUT_LIT_RGBA(p, normal, color)
#define OVL_LIT_RGBA_VF31(p, normal, color) ((void)(vu0_regs.vf[31] = ovl_lit_rgba(normal, color)))
#define OVL_BLEND_VF5_VF6(dst, t) ovl_blend(dst, VU0M_RAW(t))
#define OVL_PROJECT_ORIGIN(m, v) (vu0m_apply(&vu0_regs.vf[17], m, v), (void)(vu0_regs.vf[17] = ovl_perspective(vu0_regs.vf[17])))
#define OVL_ENV_DIRECTION(dst, v) ovl_env_direction(dst, v)
#define OVL_NORMALIZE_VF29(v) vu0m_store3(v, vu0m_normalizev(vu0m_load(v)))
#define OVL_PUT_ENV_CORNER(corner, p, dir) ovl_put_env_corner(corner, p, dir)

/* ---- single operations ----
 *   OVL_COPY_VEC_NR(dst, src)              dst = src, .set noreorder
 *   OVL_COPY_VEC_2_NR(dst, src, dst2, src2)
 *                                          dst = src, dst2 = src2
 *   OVL_MUL_FTOI0_DST_FIRST(dst, a, b)     dst = a * b as integers
 *   OVL_SCALE_XYZ_INPLACE_V0_A1(v, s)      OVL_SCALE_XYZ_INPLACE; the PS2 compiler keeps $v0 and $a1 free
 *   OVL_FACE_NORMAL_VF6(dst, a, b, c)      dst.xyz = (b - a) x (c - a), w left over
 *   OVL_SET_128(a, b, i)                   a = b = (128, 128, 128, 128), i = the same as integers
 *   OVL_STACK_ADDRESS(d, off, object)      d = object, computed again from $sp, where the object is at the offset off
 *   OVL_OR(v, x)                           v |= x as an instruction of its own
 *   OVL_MTC1(f, v)                         MIPS_MTC1 that the PS2 compiler may move
 *   OVL_LD_CONST_A1(d, sym)                d = the 64 bits at sym. The text loads them into $a1, so d has to be a variable in $a1
 *   OVL_HI_IN2(hi, sym, x, f)              MIPS_HI after the values x and f are ready
 *   OVL_NO_DELAY_SLOT()                    the PS2 assembler leaves the next branch delay slot empty */
static inline void ovl_set_128(void *a, void *b, void *i)
{
    Vu0Vec v = vu0m_vec(128.0f, 128.0f, 128.0f, 128.0f);

    vu0m_store(a, v);
    vu0m_store(b, v);
    vu0m_store(i, vu0m_ftoiv(v, 0, 4));
}
#define OVL_COPY_VEC_NR(dst, src) vu0m_copy(dst, src)
#define OVL_COPY_VEC_2_NR(dst, src, dst2, src2) (vu0m_copy(dst, src), vu0m_copy(dst2, src2))
#define OVL_MUL_FTOI0_DST_FIRST(dst, a, b) vu0m_store(dst, vu0m_ftoiv(vu0m_mulv(vu0m_load(a), vu0m_load(b), 4), 0, 4))
#define OVL_SCALE_XYZ_INPLACE_V0_A1(v, s) OVL_SCALE_XYZ_INPLACE(v, s)
#define OVL_FACE_NORMAL_VF6(dst, a, b, c) \
    vu0m_store3(dst, vu0m_crossv(vu0m_subv(vu0m_load(b), vu0m_load(a), 3), vu0m_subv(vu0m_load(c), vu0m_load(a), 3)))
#define OVL_SET_128(a, b, i) ovl_set_128(a, b, i)
#define OVL_STACK_ADDRESS(d, off, object) ((d) = (__typeof__(d))(object))
#define OVL_OR(v, x) ((v) |= (x))
#define OVL_MTC1(f, v) VU0M_SET_RAW(f, v)
#define OVL_LD_CONST_A1(d, sym) ((d) = (sym))
#define OVL_HI_IN2(d, sym, x, f) MIPS_HI(d, sym)
#define OVL_NO_DELAY_SLOT() ((void)0)

/* ---- effect meshes, points and arcs of 09044, the point fan and the model trace ----
 *   OVL_SCALE_MATRIX(m, s)                 m = scale by the float s in all three directions
 *   OVL_ZERO_2(p, off, off2)               clears the quadwords at p + off and p + off2
 *   OVL_LOAD_ROWS4_2(r0, r1, r2, r3, off, s0, s1, s2, s3, off2, p, m, m2)
 *                                          loads the matrices m = p + off and m2 = p + off2
 *   OVL_REPEAT_2(p, off, off2)            copies the quadword at p to p + off, the one behind it to p + off2
 *   OVL_GIF_DMA_KICK(tag)                  starts the GIF DMA chain at the scratchpad address tag. Needs ffx/dma_channel.h.
 *   OVL_GIF_DMA_KICK_AT(tag, scratchpad)   the same, scratchpad is the DMA address bit 0x80000000
 *   OVL_LOAD_MATRICES(world, projection, point)
 *                                          $vf12.. = world, $vf16.. = projection, $vf21 = point
 *   OVL_LOAD_MATRICES_LIMITS(world, projection, point, limits)
 *                                          and $vf20 = limits, which lies 0x1200 bytes behind projection
 *   OVL_LOAD_2_OFF(r0, off0, r1, off1, p)  loads p + off0 and p + off1
 *   OVL_CORNER_DISTANCES_YZ(tri, buf)      buf->d0, d1, d2 = distance of the corners tri->v0, v1, v2 from the point $vf21 in the yz
 *                                          plane, in x; y and z get other values
 *   OVL_PUT_FADED_TRIANGLE(pkt, tri, buf)  writes the GIF tag, state and three projected corners of tri at buf->pkt_cur, which
 *                                          becomes buf->last_giftag; pkt = behind the tag
 *   OVL_PUT_ORBIT_POINT(pkt, pt, buf, sine)
 *                                          the same for one point that circles around pt->v20
 *   OVL_TRANSFORM_MESH(m, mesh, src, dst)  dst[i] = m * src[i] for the mesh->vtx_cnt points of the mesh
 *   OVL_FADE_BY_HEIGHT(mesh, part, state)  for each point of the mesh, with y = its height after part->matrix (the points are not
 *                                          stored):
 *                                          *output = (y > center ? 1 : f, f * 256), f = 1 - |y - center| * slope, at least 0
 *   OVL_SPLIT_TRIANGLE_6(p0, p1, p2, face, dst, tex0)
 *                                          transforms a triangle with $vf8-$vf11 and writes the six around its centre (128 bytes
 *                                          each: tex0, three texture coordinates, three corners, their mean)
 *   OVL_PUT_ARC(arc, buf, sine, count)     writes an arc at buf->cur as a line strip, or as a point if it has no segments
 *   OVL_PUT_ARC_SINE_A0(arc, buf, sine, count)
 *                                          the PS2 code expects the sine table in $a0: OVL_ADDRESS_A0(sine)
 *   OVL_FAN_SETUP(view, proj, p)           scales the spokes of a fan of eight triangles
 *   OVL_FAN_PROJECT(p)                     projects its centre p->position and leaves Q = 1 / w for OVL_PUT_FAN; bit 0x80 of
 *                                          OVL_GET_STATUS = not all of the fan lies in the 4096 x 4096 area of the GS, or w < 1
 *   OVL_PUT_FAN(p, fan, depth)             writes the colour, the centre and the eight corners, the first one again at the end;
 *                                          depth = the projected centre. The spokes and the texture offsets are scaled by the Q of
 *                                          OVL_FAN_PROJECT. The two change $vf15-$vf17 and $vf11, so each fan starts with OVL_FAN_SETUP
 *   OVL_CLEAR(v), OVL_AND(v, mask)         v = 0 and v &= mask as instructions of their own
 *   OVL_LOAD_RAY(direction, origin, m)     the ray for OVL_TRACE_TRIANGLE, m takes it from the mesh to the world
 *   OVL_TRACE_TRIANGLE(v0, v1, v2, trace, out)
 *                                          if the ray meets the triangle nearer (trace->select_minimum) or farther than before:
 *                                          trace->selected_parameter = t, trace->hit = 1, out = the point origin - direction * t
 *                                          in the world */
/* v * the matrix in $vf16.., divided by w; w = 1/w */
static inline Vu0Vec ovl_screen_point(Vu0Vec v)
{
    v.f[3] = 1.0f;
    return ovl_perspective(ovl_xform(16, v));
}

/* the vertex position as the GS wants it, w = 0 */
static inline void ovl_put_screen_point(void *p, Vu0Vec screen)
{
    screen = vu0m_ftoiv(screen, 4, 3);
    screen.i[3] = 0;
    vu0m_store(p, screen);
}

/* the bytes of rgb as words, and an alpha of its own */
static inline void ovl_put_rgb_alpha(void *p, u32 rgb, int alpha)
{
    Vu0Vec v;

    v.i[0] = rgb & 0xFF;
    v.i[1] = rgb >> 8 & 0xFF;
    v.i[2] = rgb >> 16 & 0xFF;
    v.i[3] = alpha & 0xFF;
    vu0m_store(p, v);
}

static inline void ovl_corner_distances_yz(const void *corners, void *distances)
{
    int i;

    for (i = 0; i < 3; i++) {
        Vu0Vec d = vu0m_subv(vu0m_load((const u8 *)corners + 16 * i), vu0_regs.vf[21], 3);

        d = vu0m_mulv(d, d, 3);
        d.f[2] += d.f[1];
        d.f[0] = vu0m_sqrt(d.f[2]);
        vu0m_store((u8 *)distances + 16 * i, d);
    }
}

/* tri: TEX0, then from 0x10 three texture coordinates with an alpha byte in w, then three positions */
static inline void ovl_put_faded_triangle(u8 *p, const u8 *tri, const void *test)
{
    static const u32 reg[2] = { 6, 0 };
    int i;

    __builtin_memcpy(p, tri, 8);
    __builtin_memcpy(p + 8, reg, 8);
    vu0m_copy(p + 16, test);
    for (i = 0; i < 3; i++) {
        const u8 *st = tri + 16 + 16 * i;
        Vu0Vec screen = ovl_screen_point(vu0m_load(tri + 64 + 16 * i));

        p += 32;
        vu0m_store(p, vu0m_scalev(vu0m_load(st), screen.f[3], 3));
        ovl_put_rgb_alpha(p + 16, 0x808080, st[12]);
        ovl_put_screen_point(p + 32, screen);
        p += 16;
    }
}

static inline void ovl_put_orbit_point(u8 *p, const void *center, float x, float radius, int angle, int alpha, const float *sine)
{
    Vu0Vec v = vu0m_load(center);

    v.f[0] = x + v.f[0];
    v.f[1] = sine[angle & 0xFFF] * radius + v.f[1];
    v.f[2] = sine[(angle + 1024) & 0xFFF] * radius + v.f[2];
    ovl_put_rgb_alpha(p, 0x808080, alpha);
    ovl_put_screen_point(p + 16, ovl_screen_point(v));
}

static inline void ovl_transform_mesh(const void *m, const void *src, void *dst, int n)
{
    int i = 0;

    do {
        vu0m_apply_point((u8 *)dst + 16 * i, m, (const u8 *)src + 16 * i);
    } while (++i < n);
}

static inline void ovl_fade_by_height(const void *m, const void *src, void *out, int n, float center, float slope)
{
    int i;

    for (i = 0; i < n; i++) {
        float *fade = (float *)((u8 *)out + 16 * i);
        Vu0Vec v;
        float f;

        vu0m_apply_point(&v, m, (const u8 *)src + 16 * i);
        f = 1.0f + (v.f[1] <= center ? v.f[1] - center : center - v.f[1]) * slope;
        if (f <= 0.0f) {
            f = 0.0f;
        }
        fade[0] = v.f[1] <= center ? f : 1.0f;
        fade[1] = f * 256.0f;
    }
}

static inline Vu0Vec ovl_mean_3(Vu0Vec a, Vu0Vec b, Vu0Vec c, int n)
{
    return vu0m_scalev(vu0m_addv(vu0m_addv(a, b, n), c, n), 1.0f / 3.0f, n);
}

static inline void ovl_split_triangle_6(const void *p0, const void *p1, const void *p2, const u8 *face, u8 *dst, const void *tex0)
{
    Vu0Vec point[7], uv[7]; /* around the triangle: corner, middle of the side, corner, ..., the first corner again */
    Vu0Vec center, center_uv;
    const void *corner[3];
    int i;

    corner[0] = p0;
    corner[1] = p1;
    corner[2] = p2;
    for (i = 0; i < 3; i++) {
        s16 texel[2];

        point[2 * i] = vu0m_load(corner[i]);
        point[2 * i].f[3] = 1.0f;
        point[2 * i] = ovl_xform(8, point[2 * i]);
        __builtin_memcpy(texel, face + 8 + 4 * i, sizeof(texel));
        uv[2 * i] = vu0m_vec(texel[0] / 4096.0f, texel[1] / 4096.0f, 1.0f, 0.0f);
    }
    point[6] = point[0];
    uv[6] = uv[0];
    for (i = 1; i < 6; i += 2) {
        point[i] = vu0m_scalev(vu0m_addv(point[i - 1], point[i + 1], 3), 0.5f, 3);
        uv[i] = vu0m_scalev(vu0m_addv(uv[i - 1], uv[i + 1], 2), 0.5f, 2);
    }
    center = ovl_mean_3(point[0], point[2], point[4], 3);
    center_uv = ovl_mean_3(uv[0], uv[2], uv[4], 2);
    for (i = 0; i < 6; i++, dst += 128) {
        __builtin_memcpy(dst, tex0, 8);
        __builtin_memset(dst + 8, 0, 4);
        vu0m_store(dst + 0x10, center_uv);
        vu0m_store(dst + 0x20, uv[i]);
        vu0m_store(dst + 0x30, uv[i + 1]);
        vu0m_store(dst + 0x40, center);
        vu0m_store(dst + 0x50, point[i]);
        vu0m_store(dst + 0x60, point[i + 1]);
        vu0m_store(dst + 0x70, ovl_mean_3(center, point[i], point[i + 1], 3));
    }
}

/* vector: the axes x and z and the height y, w is the radius */
static inline u8 *ovl_put_arc_point(u8 *p, const void *vector, const float *sine, int phase, u32 color, int alpha)
{
    Vu0Vec v = vu0m_load(vector);

    v.f[0] = sine[phase & 0xFFF] * v.f[0] * v.f[3];
    v.f[2] = sine[(phase + 1024) & 0xFFF] * v.f[2] * v.f[3];
    ovl_put_rgb_alpha(p, color, alpha);
    ovl_put_screen_point(p + 16, ovl_screen_point(v));
    return p + 32;
}

#define OVL_SCALE_MATRIX(m, s) vu0m_diagonal(m, VU0M_RAW(s), VU0M_RAW(s), VU0M_RAW(s))
#define OVL_ZERO_2(p, off, off2) (MMI_SQ_ZERO(off, p), MMI_SQ_ZERO(off2, p))
#define OVL_LOAD_ROWS4_2(r0, r1, r2, r3, off, s0, s1, s2, s3, off2, p, m, m2) \
    (OVL_LOAD_ROWS4(r0, r1, r2, r3, m), OVL_LOAD_ROWS4(s0, s1, s2, s3, m2))
#define OVL_REPEAT_2(p, off, off2) (vu0m_copy((u8 *)(p) + (off), p), vu0m_copy((u8 *)(p) + (off2), (const u8 *)(p) + 16))
#define OVL_GIF_DMA_KICK(tag) \
    (DMA_GIF_CHANNEL->qwc = 0, DMA_GIF_CHANNEL->tadr = DMA_SCRATCHPAD_ADDR(tag), DMA_GIF_CHANNEL->chcr.word = 0x105)
#define OVL_GIF_DMA_KICK_AT(tag, scratchpad) OVL_GIF_DMA_KICK(tag)
#define OVL_LOAD_MATRICES(world, projection, point) \
    (OVL_LOAD_ROWS4(12, 13, 14, 15, world), OVL_LOAD_ROWS4(16, 17, 18, 19, projection), VU0_LQC2(21, 0, point))
#define OVL_LOAD_MATRICES_LIMITS(world, projection, point, limits) \
    (OVL_LOAD_MATRICES(world, projection, point), VU0_LQC2(20, 0, limits))
#define OVL_LOAD_2_OFF(r0, off0, r1, off1, p) (VU0_LQC2(r0, off0, p), VU0_LQC2(r1, off1, p))
#define OVL_CORNER_DISTANCES_YZ(tri, buf) ovl_corner_distances_yz(&(tri)->v0, (buf)->d0)
#define OVL_PUT_FADED_TRIANGLE(pkt, tri, buf) \
    ((buf)->last_giftag = (buf)->pkt_cur, vu0m_copy((void *)(buf)->pkt_cur, &(buf)->tags.tag0), (pkt) = (u8 *)(buf)->pkt_cur + 16, \
     ovl_put_faded_triangle((pkt), (const u8 *)(tri), &(buf)->tags.tag2))
#define OVL_PUT_ORBIT_POINT(pkt, pt, buf, sine) \
    ((buf)->last_giftag = (buf)->pkt_cur, vu0m_copy((void *)(buf)->pkt_cur, &(buf)->tags.tag0), (pkt) = (u8 *)(buf)->pkt_cur + 16, \
     ovl_put_orbit_point(pkt, &(pt)->v20, (pt)->f10, (pt)->f08, (pt)->h1C, (pt)->b02, sine))
#define OVL_TRANSFORM_MESH(m, mesh, src, dst) ovl_transform_mesh(m, src, dst, (mesh)->vtx_cnt)
#define OVL_FADE_BY_HEIGHT(mesh, part, state) \
    ((part)->activeSource = (part)->source, \
     ovl_fade_by_height((part)->matrix, (part)->vertices, (state)->output, (mesh)->vertexCount, (state)->center, (state)->slope))
#define OVL_SPLIT_TRIANGLE_6(p0, p1, p2, face, dst, tex0) ovl_split_triangle_6(p0, p1, p2, face, dst, tex0)
#define OVL_PUT_ARC(arc, buf, sine, count) \
    do { \
        u8 *_p = (u8 *)(buf)->cur; \
        int _phase = (arc)->phase, _n = (buf)->segments; \
        (buf)->last = (uptr)_p; \
        vu0m_copy(_p, _n ? &(buf)->strip_tag : &(buf)->point_tag); \
        if (_n) { \
            *_p = _n; \
        } \
        _p += 16; \
        do { \
            _p = ovl_put_arc_point(_p, (arc)->vector, sine, _phase, (arc)->color, (buf)->alpha); \
            (count)++; \
            if (_n) { \
                _phase += (buf)->angle_step; \
                (buf)->alpha += (buf)->alpha_step; \
                if ((buf)->alpha < 0) { \
                    (buf)->alpha = 0; \
                } \
                _n--; \
            } \
        } while (_n); \
        (buf)->cur = (uptr)_p; \
    } while (0)
#define OVL_PUT_ARC_SINE_A0(arc, buf, sine, count) OVL_PUT_ARC(arc, buf, sine, count)
#define OVL_ADDRESS_A0(sym) ((void)0)

/* $vf15.y, $vf16.xy, $vf17.x: the spokes down, diagonal and right; $vf18, $vf19: how far the texture is moved along them;
 * $vf1, $vf11: the same at the centre and the middle of the screen; $vf24: 1 / size of the texture; $vf28: size of the GS screen */
static inline void ovl_fan_setup(const void *view, const void *proj, const void *size, const void *offset, const void *center)
{
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec scale = vu0m_load(view), diagonal, move = vu0m_load(offset);

    scale.f[1] = vu0m_load((const u8 *)view + 16).f[1];
    vu0m_load4(&vf[4], proj);
    vf[24] = vu0m_vec(vu0m_div(1.0f, ((const float *)size)[0]), vu0m_div(1.0f, ((const float *)size)[1]), 0.0f, 0.0f);
    vf[11] = vu0m_load(center);
    diagonal = vu0m_scalev(scale, 0.70710677f, 2);
    vf[1] = vu0m_mulv(scale, move, 2);
    vf[1].f[2] = move.f[2];
    vf[18] = vu0m_scalev(scale, move.f[2], 2);
    vf[19] = vu0m_scalev(diagonal, move.f[2], 2);
    vf[15] = vu0m_vec(0.0f, vf[11].f[3] * scale.f[1], 0.0f, 0.0f);
    vf[16] = vu0m_vec(diagonal.f[0] * vf[11].f[2], diagonal.f[1] * vf[11].f[3], 0.0f, 0.0f);
    vf[17] = vu0m_vec(vf[11].f[2] * scale.f[0], 0.0f, 0.0f, 0.0f);
    vf[28] = vu0m_vec(4096.0f, 4096.0f, 0.0f, 0.0f);
}

static inline void ovl_fan_project(const void *position)
{
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec p = ovl_xform(4, vu0m_load(position));
    float q = vu0m_div(1.0f, p.f[3]), left, top;

    vu0_regs.q = q;
    vf[12] = vu0m_scalev(p, q, 3);
    vf[15].f[1] *= q;
    vf[16] = vu0m_scalev(vf[16], q, 2);
    vf[17].f[0] *= q;
    left = vf[12].f[0] - vf[17].f[0];
    top = vf[12].f[1] - vf[15].f[1];
    vu0_regs.status = left < 0.0f || top < 0.0f || p.f[3] < 1.0f
        || vf[28].f[0] - (vf[17].f[0] + vf[17].f[0]) < left || vf[28].f[1] - (vf[15].f[1] + vf[15].f[1]) < top ? 0x80 : 0;
}

/* one vertex of the fan: texture coordinates at p, position behind them */
static inline void ovl_put_fan_corner(u8 *p, Vu0Vec spoke, Vu0Vec move)
{
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec v = vu0m_addv(vf[12], spoke, 2);
    Vu0Vec st = vu0m_mulv(vu0m_addv(vu0m_subv(v, vf[11], 2), move, 2), vf[24], 2);

    st.f[2] = 1.0f;
    st.f[3] = 0.0f;
    vu0m_store(p, st);
    vu0m_store(p + 16, vu0m_ftoiv(v, 4, 4));
}

static inline void ovl_put_fan(const void *color, u8 *fan, void *depth)
{
    static const s8 side[9][2] = {
        { 0, 1 }, { 1, 1 }, { 1, 0 }, { 1, -1 }, { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1, 1 }, { 0, 1 },
    };
    Vu0Vec *vf = vu0_regs.vf;
    Vu0Vec straight = vu0m_scalev(vf[18], vu0_regs.q, 2), diagonal = vu0m_scalev(vf[19], vu0_regs.q, 2);
    Vu0Vec rgba = vu0m_ftoiv(vu0m_load(color), 0, 4), none = ovl_zero();
    int i;

    vf[11] = vu0m_addv(vf[11], vu0m_scalev(vf[1], vu0_regs.q, 2), 2);
    vu0m_store(fan + 16, rgba);
    ovl_put_fan_corner(fan + 32, none, none);
    rgba.i[3] = 0;
    for (i = 0; i < 9; i++) {
        int x = side[i][0], y = side[i][1];
        Vu0Vec spoke = x && y ? vf[16] : vu0m_vec(vf[17].f[0], vf[15].f[1], 0.0f, 0.0f);
        Vu0Vec move = x && y ? diagonal : straight;
        Vu0Vec sign = vu0m_vec(x, y, 0.0f, 0.0f);

        fan += 48;
        vu0m_store(fan + 16, rgba);
        ovl_put_fan_corner(fan + 32, vu0m_mulv(spoke, sign, 2), vu0m_mulv(move, sign, 2));
    }
    vu0m_store(depth, vf[12]);
}

#define OVL_FAN_SETUP(view, proj, p) ovl_fan_setup(view, proj, (p)->dimensions, &(p)->offset, (p)->center)
#define OVL_FAN_PROJECT(p) ovl_fan_project(&(p)->position)
#define OVL_PUT_FAN(p, fan, depth) ovl_put_fan(&(p)->color, fan, depth)
#define OVL_GET_STATUS(flags) ((flags) = vu0_regs.status)
#define OVL_CLEAR(v) ((v) = 0)
#define OVL_AND(v, mask) ((v) &= (mask))

/* the hit point is on the inner side of the edge that starts at corner */
static inline int ovl_inside_edge(Vu0Vec normal, Vu0Vec edge, Vu0Vec corner, Vu0Vec point)
{
    return !(vu0m_dot3v(normal, vu0m_crossv(edge, vu0m_subv(point, corner, 3))) < 0.0f);
}

static inline void ovl_trace_triangle(const void *v0, const void *v1, const void *v2, float *best, s32 *hit, int nearest, void *out)
{
    Vu0Vec a = vu0m_load(v0), b = vu0m_load(v1), c = vu0m_load(v2), direction = vu0_regs.vf[1], origin = vu0_regs.vf[2];
    Vu0Vec ab = vu0m_subv(b, a, 3), bc = vu0m_subv(c, b, 3), ca = vu0m_subv(a, c, 3);
    Vu0Vec normal = vu0m_crossv(ab, bc), point;
    float t = vu0m_div(vu0m_dot3v(normal, origin) - vu0m_dot3v(normal, a), vu0m_dot3v(normal, direction));

    point = vu0m_subv(origin, vu0m_scalev(direction, t, 3), 3);
    if (!ovl_inside_edge(normal, ab, b, point) || !ovl_inside_edge(normal, bc, c, point) || !ovl_inside_edge(normal, ca, a, point)
        || (*best - t < 0.0f) == (nearest != 0)) {
        return;
    }
    *best = t;
    *hit = 1;
    point.f[3] = 1.0f;
    vu0m_store(out, ovl_xform(9, point));
}

#define OVL_LOAD_RAY(direction, origin, m) \
    (VU0_LQC2(1, 0, direction), VU0_LQC2(2, 0, origin), OVL_LOAD_ROWS4(9, 10, 11, 12, m))
#define OVL_TRACE_TRIANGLE(v0, v1, v2, trace, out) \
    ovl_trace_triangle(v0, v1, v2, &(trace)->selected_parameter, &(trace)->hit, (trace)->select_minimum, out)

/* The corner macros with plain parameters: `points[index]` as an argument gives the address order of the original code. */
static inline void ovl_triangle_normal(float *normal, const float *a, const float *b, const float *c)
{
    OVL_FACE_NORMAL(normal, a, b, c);
}
static inline void ovl_load_triangle(const float *a, const float *b, const float *c)
{
    OVL_LOAD_CORNERS(a, b, c);
}

#endif /* FFX_VU0_OVERLAY_H */
