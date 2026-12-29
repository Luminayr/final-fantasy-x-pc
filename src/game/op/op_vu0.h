#ifndef FFX_OP_VU0_H
#define FFX_OP_VU0_H

/* VU0, MMI and hardware helpers of the effect code in src/game/op: the asm that matches the original and the same
 * operation in C. The general ones are in vu0.h. */
#include "vu0.h"
#include "ffx/dma_channel.h"
#include "ffx/op_trail.h"
#include "ffx/varargs.h"

/* INLINE_ASM: Start the GIF DMA channel in chain mode at the scratchpad packet buf + 0x100.
 * Evidence: a dead `li $3, 4` (unused channel mask), impossible from C at -O2, and fixed registers in every copy. */
#define OP_GIF_DMA_KICK(buf) \
    (DMA_GIF_CHANNEL->qwc = 0, DMA_GIF_CHANNEL->tadr = DMA_SCRATCHPAD_ADDR((u8 *)(buf) + 0x100), \
     DMA_GIF_CHANNEL->chcr.word = DMA_CHCR_SEND_CHAIN)

/* One step of filling four parallel tables with the quadword q: stores it at all four pointers and advances
 * them. One statement: the two nops before the branch of the original loops are the compiler's padding of a short loop, which
 * counts a statement as one instruction. */
#define OP_FILL4(q, a, b, c, d) \
    (*(u_long128 *)(a) = *(u_long128 *)(b) = *(u_long128 *)(c) = *(u_long128 *)(d) = (q), \
     (a) += 0x10, (b) += 0x10, (c) += 0x10, (d) += 0x10)

/* ---- colours ---- */

/* the four floats at color, limited to 0..255, as an RGBA word */
static inline u32 vu0m_pack_rgba(const void *color)
{
    Vu0Vec v = vu0m_ftoiv(vu0m_clampv(vu0m_load(color), 0.0f, 255.0f, 4), 0, 4);

    return v.u[0] | v.u[1] << 8 | v.u[2] << 16 | v.u[3] << 24;
}

/* dst[i] = byte i of rgba / 128 */
static inline void op_rgba_to_shade(float *dst, int rgba)
{
    int i;

    for (i = 0; i < 4; i++) {
        dst[i] = (float)((u32)rgba >> (i * 8) & 0xFF) / 128.0f;
    }
}

/* dst.xyz = the two colour factors of a character multiplied, 1.0 for 0x80 * 0x80; dst.w = alpha byte of the first */
static inline void op_status_shade(float *dst, const OpCharacterStatus *status)
{
    int i;

    for (i = 0; i < 3; i++) {
        dst[i] = (float)(status->primaryRgba >> (i * 8) & 0xFF) * (float)(status->secondaryRgba >> (i * 8) & 0xFF) / 16384.0f;
    }
    dst[3] = (float)(status->primaryRgba >> 24);
}

/* ---- light fade of opu_ffxlight ---- */

/* light[0] = t->pos - src->pos, light[1] = (src->params[0].xyz * w / 32768, w) with w = src->params[0].w */
static inline void op_light_from_slot(void *light, const ScriptSub *t, const ScriptSub *src)
{
    Vu0Vec color = vu0m_load(&src->params[0]);

    vu0m_sub(light, t->pos, src->pos, 4);
    vu0m_store((Vu0Vec *)light + 1, vu0m_scalev(vu0m_scalev(color, color.f[3], 3), 1.0f / 32768.0f, 3));
}

static inline Vu0Vec vu0m_blend_light(Vu0Vec v, Vu0Vec base)
{
    v = vu0m_scalev(vu0m_scalev(vu0m_subv(v, base, 4), vu0_regs.vf[13].f[0], 3), vu0_regs.vf[12].f[0], 3);
    v = vu0m_addv(v, base, 3);
    v.f[3] = 1.0f;
    return v;
}

/* light[0].xyz moves from base[0] towards light[0] by t * scale, w = 1. scale is given as float bits.
 * op_light_blend_color then does the same for the colour light[1], limited to 0..limit; it uses the factors of the
 * direction, which stay in $vf12/$vf13. */
static inline void op_light_blend_direction(void *light, const void *base, float t, u32 scale)
{
    vu0_regs.vf[12].u[0] = scale;
    vu0_regs.vf[13].f[0] = t;
    vu0m_store(light, vu0m_blend_light(vu0m_load(light), vu0m_load(base)));
}

static inline void op_light_blend_color(void *light, const void *base, u32 limit)
{
    Vu0Vec *color = (Vu0Vec *)light + 1;
    Vu0Vec v = vu0m_blend_light(vu0m_load(color), vu0m_load((const Vu0Vec *)base + 1));

    vu0m_store(color, vu0m_clampv(v, 0.0f, vu0m_float((s32)limit), 3));
}

/* ---- whole structs of the effect runtime ----
 * The block has the size of the struct on the EE. With 64-bit pointers the structs are larger, so the C versions take the
 * size from the type of the argument.
 *   OPUS_POOL_COPY(d, s)        *d = *s, two OpusPool *. The EE copies the whole 0x100-byte header. $2..$5 are scratch, the
 *                               original keeps all addresses out of them
 *   OPUS_SLOT_CLEAR(sub)        clears a ScriptSub
 *   OPUS_RESET_TASKS(sub)       clears the tasks and waitTicks of a ScriptSub
 *   OP_CHR_STATUS_CLEAR(status) clears an OpCharacterStatus */
#define OPUS_POOL_COPY(d, s) __builtin_memcpy(d, s, sizeof(*(d)))
#define OPUS_SLOT_CLEAR(sub) vu0m_zero(sub, sizeof(*(sub)))
#define OPUS_RESET_TASKS(sub) (vu0m_zero((sub)->tasks, sizeof((sub)->tasks)), vu0m_zero((sub)->waitTicks, sizeof((sub)->waitTicks)))
#define OP_CHR_STATUS_CLEAR(status) vu0m_zero(status, sizeof(*(status)))

/* ---- command slots (opus.c) ----
 * p points at six vectors: position[2], velocity[2], acceleration[2] of a ScriptSub, followed by its pos.
 * $vf20/$vf21 = position, $vf22/$vf23 = velocity, $vf26x = scale of the final position.
 * No "memory" clobber: opu_main_host does not reload ScriptThread.secondPass after them. */
#define OPUS_MOTION_LOAD_POSITION(p) \
    (vu0_regs.vf[20] = vu0m_load(p), vu0_regs.vf[21] = vu0m_load((const Vu0Vec *)(p) + 1))
#define OPUS_MOTION_SET_SCALE(bits) (vu0_regs.vf[26].f[0] = VU0M_RAW(bits))
#define OPUS_MOTION_LOAD_VELOCITY(p) (vu0_regs.vf[22] = vu0m_load((const Vu0Vec *)(p) + 2))
static inline void OPUS_MOTION_INTEGRATE(void *p)
{
    Vu0Vec *v = p, *vf = vu0_regs.vf;

    vf[22] = vu0m_addv(vf[22], vu0m_load(&v[4]), 4);
    vf[23] = vu0m_addv(vu0m_load(&v[3]), vu0m_load(&v[5]), 4);
    vf[20] = vu0m_addv(vf[22], vf[20], 4);
    vf[21] = vu0m_addv(vf[23], vf[21], 4);
    vu0m_store(&v[2], vf[22]);
    vu0m_store(&v[3], vf[23]);
    vu0m_store(&v[0], vf[20]);
    vu0m_store(&v[1], vf[21]);
}
#define OPUS_MOTION_STORE_POS(p) \
    vu0m_store((Vu0Vec *)(p) + 6, vu0_regs.vf[21] = vu0m_scalev(vu0_regs.vf[21], vu0_regs.vf[26].f[0], 4))

/* ---- random numbers (op_scratch.c, opp_vu0.h) ----
 * r = next number of the VU0 generator, in [1, 2). The value is r * 2 - 3 (signed, [-1, 1)) or r - 1 (unsigned, [0, 1)),
 * times range. The generator restarts from the bits of r - 1.8872: 23 bits, the exponent does not matter. */
static inline float vu0m_op_rand(int signedRange)
{
    float r = vu0m_rand_next();

    vu0_regs.r = (u32)vu0m_bits(r - vu0m_float(0x3FF19120)) & 0x7FFFFF;
    return signedRange ? r * 2.0f - 3.0f : r - 1.0f;
}
#define OP_RAND_FLOAT(out, bits, range) ((bits) = 0, (out) = vu0m_op_rand(1) * (range))
#define OP_RAND_FLOAT_POSITIVE(out, bits, range) ((bits) = 0, (out) = vu0m_op_rand(0) * (range))
#define OP_RAND_INT(out, range) ((out) = vu0m_ftoi(vu0m_op_rand(1) * (float)(range)))
#define OP_RAND_INT_POSITIVE(out, range) ((out) = vu0m_ftoi(vu0m_op_rand(0) * (float)(range)))

/* Running length along the points of a trail ring, kept in $vf28x: OP_FIFO_LENGTH_BEGIN clears it, OP_FIFO_LENGTH_ADD
 * adds the distance between the points at the byte offsets from and to and stores the sum in the w of the latter. */
#define OP_FIFO_LENGTH_BEGIN() (vu0_regs.vf[28].f[0] = 0.0f)
#define OP_FIFO_LENGTH_ADD(points, from, to) \
    (vu0_regs.vf[28].f[0] += vu0m_sqrt(vu0m_dist2((points) + (to), (points) + (from))), \
     ((float *)((points) + (to)))[3] = vu0_regs.vf[28].f[0])

/* The body of op_num: hands its arguments on to the debug text function of the overlay, if debug text is on.
 * The original passes the argument registers through untouched, which C cannot do. */
extern void func_20673A0(const char *fmt, ...);
#define OP_NUM_FORWARD_SINGLE(fmt) \
    do { \
        char _text[0x400]; \
        va_list _ap; \
        va_start(_ap, fmt); \
        __builtin_vsnprintf(_text, sizeof(_text), fmt, _ap); \
        va_end(_ap); \
        func_20673A0("%s", _text); \
    } while (0)
#define OP_NUM_FORWARD(state, fmt) \
    do { \
        if ((state)->primary || (state)->mirror) { \
            OP_NUM_FORWARD_SINGLE(fmt); \
        } \
    } while (0)

/* ---- vectors (op_math.c) ---- */

/* d.xz = a.xz - b.xz, d.y and d.w are those of b. save keeps $vf30/$vf31 for OP_MIRROR_END. */
static inline void OP_MIRROR_BEGIN(void *d, const void *a, const void *b, void *save)
{
    Vu0Vec from = vu0m_load(a), v = vu0m_load(b);

    v.f[0] = from.f[0] - v.f[0];
    v.f[2] = from.f[2] - v.f[2];
    vu0m_store(d, v);
}
static inline void OP_MIRROR_END(void *out, const void *a, const void *d, const void *save)
{
    Vu0Vec v = vu0m_load(a), add = vu0m_load(d);

    v.f[0] += add.f[0];
    v.f[2] += add.f[2];
    vu0m_store(out, v);
}

/* slanted = 1 if x or z of the vector direction has a bit set, else 0: the direction is not vertical.
 * INLINE_ASM: integer instructions only, but the block is the original's own asm. Evidence: a written `nop` stands behind
 * the beqz although the assembler had already filled its delay slot with the move, and another stands at the target; gcc
 * would fold the 0 + 1 to a constant.
 * DEBT(REG): clobbers beyond the text: $4, $5, $6 (op_vector_m) */
static inline int vu0m_direction_not_vertical(const void *direction)
{
    u32 w[3];

    __builtin_memcpy(w, direction, sizeof(w));
    return (w[0] | w[2]) != 0;
}
#define OP_DIRECTION_NOT_VERTICAL(slanted, direction) ((slanted) = vu0m_direction_not_vertical(direction))

/* *(pkt + 0xC0) = q + (1, 1, 0, 0). q holds the texture coordinates (s, t, 1, 0) of a GS packet as a u_long128. */
#define OP_STORE_ST_PLUS_ONE(pkt, q) \
    do { \
        u_long128 _stq = (q); \
        vu0m_store((pkt) + 0xC0, vu0m_addv(vu0m_load(&_stq), vu0m_vec(1.0f, 1.0f, 0.0f, 0.0f), 4)); \
    } while (0)

/* ---- GS words ---- */

/* q = a vertex (x, y, 0xFFFFFFFE, 0) for x = y = 0x7000 or 0x9000, q being a u_long128. The packets send it as XYZF2 (4). */
#define OP_XYZ2_FAR_7000(q) ((q) = U128(00000000FFFFFFFE, 0000700000007000))
#define OP_XYZ2_FAR_9000(q) ((q) = U128(00000000FFFFFFFE, 0000900000009000))

/* *dst = the four bytes of color as four words, for RGBAQ. The block of the original computes in a scratch register and stores the result
 * itself: with a separate store gcc gives other registers to the constants of op_frame_draw_acc_path3. */
static inline void op_store_rgba_words(u_long128 *dst, u32 color)
{
    *dst = vu0m_expand_u8x4(color);
}

/* texture and palette base address of a TEX0 value */
#define OP_TEX0_BASES(tbp, cbp, tex0) ((tbp) = (int)((tex0) & 0x3FFF), (cbp) = (int)((tex0) >> 37 & 0x3FFF))

/* tex0 (a u64 variable): its texture and palette base address replaced by the low 14 bits of tbp and cbp. The original wrote this as asm although
 * it is plain integer work: it makes the all-ones word with the trapping `addi`, which gcc never emits (it uses addiu), and builds
 * the constant mask at run time. Only for op_shape_tex0_set_uv_range. */
#define OP_TEX0_SET_BASES(tex0, tbp, cbp) \
    ((tex0) = ((tex0) & ~(0x3FFFULL << 37 | 0x3FFF)) | ((u64)(tbp) & 0x3FFF) | ((u64)(cbp) & 0x3FFF) << 37)

/* Korean International returns the original bases so the next pass can restore them.
 * Both signed displacements use trapping ADD, which EE GCC never emits for C addition. */
#define OP_TEX0_ORIGINAL(original, tex0, tbp, deltaTbp, cbp, deltaCbp) \
    do { \
        (original) = (tex0); \
        OP_TEX0_SET_BASES(original, (tbp) + (deltaTbp), (cbp) + (deltaCbp)); \
    } while (0)

/* tex0 (a u64 variable) = a TEX0 with only the texture and palette base address, the low 14 bits of tbp and cbp: the last lines of
 * OP_TEX0_SET_BASES with the same scratch registers. gcc could write each of these instructions; the evidence is that sister block and the
 * register of the result, the first one that is free while both arguments still live, which C does not give. Only for
 * op_md_tex0_change_tbp_cbp and op_md_tex0_change_limit_tbp_cbp. */
#define OP_TEX0_FROM_BASES(tex0, tbp, cbp) ((tex0) = ((u64)(tbp) & 0x3FFF) | ((u64)(cbp) & 0x3FFF) << 37)

/* group->tex0 = the 64-bit value v, stored as two words. hi is a scratch variable. */
#define OP_STORE_TEX0(group, v, hi) ((hi) = (u32)((v) >> 32), __builtin_memcpy(&(group)->tex0, &(v), 8))

/* INLINE_ASM: Transform k points at v by m and grow the box $vf16 (minimum) .. $vf17 (maximum) around them. v and k are
 * changed. Evidence: `.set noreorder` with a trapping addi in the delay slot. */
#define OP_MD_BBOX_TRANSFORM_VERTS(m, v, k) \
    do { \
        for (; (k) > 0; (k)--, (v)++) { \
            vu0m_grow_box(m, v); \
        } \
    } while (0)
static inline void vu0m_grow_box(const void *m, const void *v)
{
    Vu0Vec p, *min = &vu0_regs.vf[16], *max = &vu0_regs.vf[17];
    int i;

    vu0m_apply_point(&p, m, v);
    for (i = 0; i < 3; i++) {
        min->f[i] = p.f[i] < min->f[i] ? p.f[i] : min->f[i];
        max->f[i] = p.f[i] > max->f[i] ? p.f[i] : max->f[i];
    }
}

/* ---- Added with op_md.c: the light set of a character for the model drawers ---- */

/* dir[k] = (-dir[k].xyz, 1) for the three light directions ($vf28-$vf30). The original sets w twice: with vmove.w, and
 * with the three sw behind the vectors. */
static inline void op_light_flip_directions(void *dir)
{
    Vu0Vec *row = dir;
    int i;

    for (i = 0; i < 3; i++) {
        Vu0Vec v = vu0m_load(&row[i]);

        vu0m_store(&row[i], vu0m_vec(0.0f - v.f[0], 0.0f - v.f[1], 0.0f - v.f[2], 1.0f));
    }
}

/* res = an RGBA word from a light colour: each lane times 256, at most 255. OP_LIGHT_COLOR_RGB sets the alpha byte to 0.
 * Lanes below 0 are not limited ($vf29-$vf31). Macros, because the original forms the address of the colour late. */
static inline u32 vu0m_light_color_pack(const void *color, u32 mask)
{
    Vu0Vec v = vu0m_scalev(vu0m_load(color), 256.0f, 4);
    int i;

    for (i = 0; i < 4; i++) {
        v.f[i] = v.f[i] < 255.0f ? v.f[i] : 255.0f;
    }
    return vu0m_pack_u8x4(vu0m_ftoiv(v, 0, 4)) & mask;
}
#define OP_LIGHT_COLOR_RGBA(res, color) ((res) = vu0m_light_color_pack(color, 0xFFFFFFFF))
#define OP_LIGHT_COLOR_RGB(res, color) ((res) = vu0m_light_color_pack(color, 0x00FFFFFF))

#endif /* FFX_OP_VU0_H */
