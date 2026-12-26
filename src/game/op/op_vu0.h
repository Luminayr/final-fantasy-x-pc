#ifndef FFX_OP_VU0_H
#define FFX_OP_VU0_H

/* VU0, MMI and hardware helpers of the effect code in src/game/op: the asm that matches the original and the same
 * operation in C. The general ones are in vu0.h, those of the model drawers in op_md_vu0.h, op_shape_vu0.h and op_light_vu0.h.
 * In the order of the file: start of the GIF channel, list filling, colours, light fade, clearing and copying of structs, moving
 * script slots, random numbers, length of a trail, debug text, vectors, words for the GS (vertices, colours, TEX0), bounding box
 * of a model, light set of a character. */
#include "vu0.h"
#include "ffx/dma_channel.h"
#include "ffx/op_trail.h"
#include "ffx/varargs.h"

/* The effect code builds its DMA chains here in a scratchpad buffer; the quadwords in front hold the data the chain is made from. */
#define OP_GIF_DMA_CHAIN 0x100
/* CHCR: from memory, chain mode, start */
#define OP_GIF_DMA_START 0x105

/* INLINE_ASM: Start the GIF DMA channel in chain mode at the scratchpad packet buffer + OP_GIF_DMA_CHAIN.
 * Evidence: a dead `li $3, 4` (unused channel mask), impossible from C at -O2, and fixed registers in every copy.
 * In: buffer, an address in the scratchpad. Out: the GIF channel sends the chain.
 * Offsets, from the VIF0 channel at 0x10008000: DmaRegisterMap 0x2000 gif.chcr, 0x2020 gif.qwc, 0x2030 gif.tadr. */
#define OP_GIF_DMA_KICK(buffer) \
    (DMA_GIF_CHANNEL->qwc = 0, DMA_GIF_CHANNEL->tadr = DMA_SCRATCHPAD_ADDR((u8 *)(buffer) + OP_GIF_DMA_CHAIN), \
     DMA_GIF_CHANNEL->chcr.word = OP_GIF_DMA_START)

/* One step of filling four parallel lists with the quadword value: stores it at all four pointers and advances
 * them. One statement: the two nops before the branch of the original loops are the compiler's padding of a short loop, which
 * counts a statement as one instruction.
 * In: value (a u_long128), list0 to list3 (variables). Out: the four pointers, 16 bytes further. No structure offsets. */
#define OP_FILL4(value, list0, list1, list2, list3) \
    (*(u_long128 *)(list0) = *(u_long128 *)(list1) = *(u_long128 *)(list2) = *(u_long128 *)(list3) = (value), \
     (list0) += 0x10, (list1) += 0x10, (list2) += 0x10, (list3) += 0x10)

/* ---- colours ---- */

/* the four floats at color, limited to 0..255, as an RGBA word */
static inline u32 vu0m_pack_rgba(const void *color)
{
    Vu0Vec v = vu0m_ftoiv(vu0m_clampv(vu0m_load(color), 0.0f, 255.0f, 4), 0, 4);

    return v.u[0] | v.u[1] << 8 | v.u[2] << 16 | v.u[3] << 24;
}

/* shade[i] = byte i of rgba / 128, limited to 0..255, which changes nothing.
 * In: rgba, four bytes. Out: shade, four floats. No structure offsets. */
static inline void op_rgba_to_shade(float *shade, int rgba)
{
    int i;

    for (i = 0; i < 4; i++) {
        shade[i] = (float)((u32)rgba >> (i * 8) & 0xFF) / 128.0f;
    }
}

/* shade.xyz = the two colour factors of a character multiplied, 1.0 for 0x80 * 0x80; shade.w = alpha byte of the first
 * In: status. Out: shade, four floats.
 * Offsets: OpCharacterStatus 0x10 primaryRgba, 0x18 secondaryRgba. */
static inline void op_status_shade(float *shade, const OpCharacterStatus *status)
{
    int i;

    for (i = 0; i < 3; i++) {
        shade[i] = (float)(status->primaryRgba >> (i * 8) & 0xFF) * (float)(status->secondaryRgba >> (i * 8) & 0xFF) / 16384.0f;
    }
    shade[3] = (float)(status->primaryRgba >> 24);
}

/* ---- light fade of opu_ffxlight ---- */

/* light[0] = target->pos - source->pos, light[1] = (source->params[0].xyz * w / 32768, w) with w = source->params[0].w
 * In: target and source, two script slots. Out: light, a direction and a colour.
 * Offsets: ScriptSub 0x30 params[0], 0x90 pos; SavedLight (op_2A2220.c) 0x0 direction, 0x10 color. */
static inline void op_light_from_slot(void *light, const ScriptSub *target, const ScriptSub *source)
{
    Vu0Vec color = vu0m_load(&source->params[0]);

    vu0m_sub(light, target->pos, source->pos, 4);
    vu0m_store((Vu0Vec *)light + 1, vu0m_scalev(vu0m_scalev(color, color.f[3], 3), 1.0f / 32768.0f, 3));
}

/* the common part of the two functions below: v moves from saved towards v by the two factors in $vf12x and $vf13x, w = 1 */
static inline Vu0Vec vu0m_blend_light(Vu0Vec v, Vu0Vec saved)
{
    v = vu0m_scalev(vu0m_scalev(vu0m_subv(v, saved, 4), vu0_regs.vf[13].f[0], 3), vu0_regs.vf[12].f[0], 3);
    v = vu0m_addv(v, saved, 3);
    v.f[3] = 1.0f;
    return v;
}

/* light[0].xyz moves from saved[0] towards light[0] by blend * scale, w = 1. scale is given as float bits.
 * op_light_blend_color then does the same for the colour light[1], limited to 0..limit (float bits, too); it uses the factors of
 * the direction, which stay in $vf12/$vf13.
 * In: light and saved, a direction and a colour each. Out: light, $vf12x = scale, $vf13x = blend.
 * Offsets, in both functions: SavedLight (op_2A2220.c) 0x0 direction, 0x10 color. */
static inline void op_light_blend_direction(void *light, const void *saved, float blend, u32 scaleBits)
{
    vu0_regs.vf[12].u[0] = scaleBits;
    vu0_regs.vf[13].f[0] = blend;
    vu0m_store(light, vu0m_blend_light(vu0m_load(light), vu0m_load(saved)));
}

/* In: light, saved, $vf12x and $vf13x of op_light_blend_direction. Out: the colour of light. */
static inline void op_light_blend_color(void *light, const void *saved, u32 limitBits)
{
    Vu0Vec *color = (Vu0Vec *)light + 1;
    Vu0Vec v = vu0m_blend_light(vu0m_load(color), vu0m_load((const Vu0Vec *)saved + 1));

    vu0m_store(color, vu0m_clampv(v, 0.0f, vu0m_float((s32)limitBits), 3));
}

/* ---- whole structs of the effect runtime ----
 * The block has the size of the struct on the EE. With 64-bit pointers the structs are larger, so the C versions take the
 * size from the type of the argument.
 *   OPUS_POOL_COPY(dst, src)    *dst = *src, two OpusPool *. The EE copies the whole header, sizeof(OpusPoolHeader) = 0x100 bytes.
 *                               $2..$5 are scratch, the original keeps all addresses out of them
 *   OPUS_SLOT_CLEAR(sub)        clears a ScriptSub, 0x100 bytes
 *   OPUS_RESET_TASKS(sub)       clears 0x0 tasks and 0x10 waitTicks of a ScriptSub, 20 bytes
 *   OP_CHR_STATUS_CLEAR(status) clears an OpCharacterStatus, 0x20 bytes
 * In: the addresses. Out: the struct in memory. */
#define OPUS_POOL_COPY(dst, src) __builtin_memcpy(dst, src, sizeof(*(dst)))
#define OPUS_SLOT_CLEAR(sub) vu0m_zero(sub, sizeof(*(sub)))
#define OPUS_RESET_TASKS(sub) (vu0m_zero((sub)->tasks, sizeof((sub)->tasks)), vu0m_zero((sub)->waitTicks, sizeof((sub)->waitTicks)))
#define OP_CHR_STATUS_CLEAR(status) vu0m_zero(status, sizeof(*(status)))

/* ---- command slots (opus_294CD8.c) ----
 * params is the address of params[0] of a ScriptSub. There are two moving vectors: params[k] advances by velocity[k], and that by
 * acceleration[k]. The position of the slot is params[1] times a scale.
 * $vf20/$vf21 = params, $vf22/$vf23 = velocity, $vf24/$vf25 = acceleration, $vf26x = scale. Each block goes on with the registers
 * of those before it.
 * Offsets from params[0], which is at 0x30: ScriptSub 0x0 params[0], 0x10 params[1], 0x20 velocity[0], 0x30 velocity[1],
 * 0x40 acceleration[0], 0x50 acceleration[1], 0x60 pos.
 * No "memory" clobber: opu_main_host does not reload ScriptThread.secondPass after them. */
#define OPUS_MOTION_LOAD_POSITION(params) \
    (vu0_regs.vf[20] = vu0m_load(params), vu0_regs.vf[21] = vu0m_load((const Vu0Vec *)(params) + 1))
#define OPUS_MOTION_SET_SCALE(scaleBits) (vu0_regs.vf[26].f[0] = VU0M_RAW(scaleBits))
#define OPUS_MOTION_LOAD_VELOCITY(params) (vu0_regs.vf[22] = vu0m_load((const Vu0Vec *)(params) + 2))
static inline void OPUS_MOTION_INTEGRATE(void *params)
{
    Vu0Vec *v = params, *vf = vu0_regs.vf;

    vf[22] = vu0m_addv(vf[22], vu0m_load(&v[4]), 4);
    vf[23] = vu0m_addv(vu0m_load(&v[3]), vu0m_load(&v[5]), 4);
    vf[20] = vu0m_addv(vf[22], vf[20], 4);
    vf[21] = vu0m_addv(vf[23], vf[21], 4);
    vu0m_store(&v[2], vf[22]);
    vu0m_store(&v[3], vf[23]);
    vu0m_store(&v[0], vf[20]);
    vu0m_store(&v[1], vf[21]);
}
#define OPUS_MOTION_STORE_POS(params) \
    vu0m_store((Vu0Vec *)(params) + 6, vu0_regs.vf[21] = vu0m_scalev(vu0_regs.vf[21], vu0_regs.vf[26].f[0], 4))

/* ---- random numbers (op_2B33F8.c, opp_vu0.h) ----
 * r = next number of the VU0 generator, in [1, 2). The value is r * 2 - 3 (signed, [-1, 1)) or r - 1 (unsigned, [0, 1)),
 * times range. The generator restarts from the bits of r - 1.8872 (0x3FF19120): 23 bits, the exponent does not matter.
 * The four texts below are the parts of the blocks, without structure offsets. loadRange is the instruction text that brings range
 * into $vf30x; it stands between the others. */
/* the bits of a float without sign and exponent: what VRINIT takes */
#define VU0M_FRACTION_MASK 0x7FFFFF
static inline float vu0m_op_rand(int signedRange)
{
    float r = vu0m_rand_next();

    vu0_regs.r = (u32)vu0m_bits(r - vu0m_float(0x3FF19120 /* 1.8872 */)) & VU0M_FRACTION_MASK;
    return signedRange ? r * 2.0f - 3.0f : r - 1.0f;
}
#define OP_RAND_FLOAT(result, bits, range) ((bits) = 0, (result) = vu0m_op_rand(1) * (range))
#define OP_RAND_FLOAT_POSITIVE(result, bits, range) ((bits) = 0, (result) = vu0m_op_rand(0) * (range))
#define OP_RAND_INT(result, range) ((result) = vu0m_ftoi(vu0m_op_rand(1) * (float)(range)))
#define OP_RAND_INT_POSITIVE(result, range) ((result) = vu0m_ftoi(vu0m_op_rand(0) * (float)(range)))

/* Running length along the points of a trail ring, kept in $vf28x: OP_FIFO_LENGTH_BEGIN clears it, OP_FIFO_LENGTH_ADD
 * adds the distance between the points at the byte offsets fromOffset and toOffset and stores the sum in the w of the latter.
 * In: points, the address of the ring, two offsets, $vf28x. Out: $vf28x and the distance of the point at toOffset.
 * Offsets: OpFifoPoint 0x0 point.x, 0xC point.distance. */
#define OP_FIFO_LENGTH_BEGIN() (vu0_regs.vf[28].f[0] = 0.0f)
#define OP_FIFO_LENGTH_ADD(points, fromOffset, toOffset) \
    (vu0_regs.vf[28].f[0] += vu0m_sqrt(vu0m_dist2((points) + (toOffset), (points) + (fromOffset))), \
     ((float *)((points) + (toOffset)))[3] = vu0_regs.vf[28].f[0])

/* The body of op_num: hands its arguments on to the debug text function of the overlay, if debug text is on.
 * The original passes the argument registers through untouched, which C cannot do.
 * In: state, and the argument registers as op_num got them (fmt is not an operand of the asm). Out: nothing.
 * Offsets: OpRuntimeState 0x10 and 0x14, the two flags that the C version tests. */
extern void func_20673A0(const char *fmt, ...);
#define OP_NUM_FORWARD(state, fmt) \
    do { \
        if ((state)->standalone || (state)->debugMode) { \
            char _text[0x400]; \
            va_list _ap; \
            va_start(_ap, fmt); \
            __builtin_vsnprintf(_text, sizeof(_text), fmt, _ap); \
            va_end(_ap); \
            func_20673A0("%s", _text); \
        } \
    } while (0)

/* ---- vectors (op_2B4FF8.c) ---- */

/* offset.xz = origin.xz - target.xz, offset.y and offset.w are those of target. save keeps $vf30/$vf31 for OP_MIRROR_END.
 * In: origin and target, two points. Out: offset, a vector; save, two quadwords. No structure offsets. */
static inline void OP_MIRROR_BEGIN(void *offset, const void *origin, const void *target, void *save)
{
    Vu0Vec from = vu0m_load(origin), v = vu0m_load(target);

    v.f[0] = from.f[0] - v.f[0];
    v.f[2] = from.f[2] - v.f[2];
    vu0m_store(offset, v);
}
static inline void OP_MIRROR_END(void *dst, const void *origin, const void *offset, const void *save)
{
    Vu0Vec v = vu0m_load(origin), add = vu0m_load(offset);

    v.f[0] += add.f[0];
    v.f[2] += add.f[2];
    vu0m_store(dst, v);
}

/* slanted = 1 if x or z of the vector direction has a bit set, else 0: the direction is not vertical.
 * INLINE_ASM: integer instructions only, but the block is the original's own asm. Evidence: a written `nop` stands behind
 * the beqz although the assembler had already filled its delay slot with the move, and another stands at the target; gcc
 * would fold the 0 + 1 to a constant.
 * In: direction, the address of four floats. Out: slanted, an int. No structure offsets.
 * DEBT(REG): clobbers beyond the text: $4, $5, $6 (op_vector_m) */
static inline int vu0m_direction_not_vertical(const void *direction)
{
    u32 w[3];

    __builtin_memcpy(w, direction, sizeof(w));
    return (w[0] | w[2]) != 0;
}
#define OP_DIRECTION_NOT_VERTICAL(slanted, direction) ((slanted) = vu0m_direction_not_vertical(direction))

/* packet->st1 = st + (1, 1, 0, 0). st holds the texture coordinates (s, t, 1, 0) of the first corner as a u_long128.
 * In: packet, a u8 *, st. Out: the coordinates of the second corner in the packet.
 * Offsets: OpTexDrawPacket (op_2CEFF0.c) 0xC0 st1. */
#define OP_TEX_DRAW_ST1 0xC0
#define OP_STORE_ST_PLUS_ONE(packet, st) \
    do { \
        u_long128 _st = (st); \
        vu0m_store((packet) + OP_TEX_DRAW_ST1, vu0m_addv(vu0m_load(&_st), vu0m_vec(1.0f, 1.0f, 0.0f, 0.0f), 4)); \
    } while (0)

/* ---- GS words ---- */

/* *dst = the four bytes of color as four words, for RGBAQ. The block of the original computes in a scratch register and stores the result
 * itself: with a separate store gcc gives other registers to the constants of op_frame_draw_acc_path3.
 * In: color, four bytes. Out: *dst. No structure offsets. */
static inline void op_store_rgba_words(u_long128 *dst, u32 color)
{
    *dst = vu0m_expand_u8x4(color);
}

/* Texture and palette base address of a TEX0 value: the lowest 14 bits, and 14 bits from bit 5 of the upper word.
 * In: tex0, a u64. Out: tbp and cbp, in blocks. No structure offsets. */
/* The users of these C versions include ffx/gs_env.h for GS_BLOCK_MASK and GS_TEX0_CBP_SHIFT. Not here: some overlays declare
 * its packets with a type of their own. */
#define OP_TEX0_BASES(tbp, cbp, tex0) \
    ((tbp) = (int)((tex0) & GS_BLOCK_MASK), (cbp) = (int)((tex0) >> (32 + GS_TEX0_CBP_SHIFT) & GS_BLOCK_MASK))

/* tex0 (a u64 variable): its texture and palette base address replaced by the low 14 bits of tbp and cbp. The original wrote this as asm although
 * it is plain integer work: it makes the all-ones word with the trapping `addi`, which gcc never emits (it uses addiu), and builds
 * the constant mask at run time. Only for op_shape_tex0_set_uv_range.
 * In: tex0, tbp, cbp. Out: tex0. No structure offsets. */
#define OP_TEX0_BASE_BITS(tbp, cbp) \
    (((u64)(tbp) & GS_BLOCK_MASK) | ((u64)(cbp) & GS_BLOCK_MASK) << (32 + GS_TEX0_CBP_SHIFT))
#define OP_TEX0_SET_BASES(tex0, tbp, cbp) \
    ((tex0) = ((tex0) & ~((u64)GS_BLOCK_MASK << (32 + GS_TEX0_CBP_SHIFT) | GS_BLOCK_MASK)) | OP_TEX0_BASE_BITS(tbp, cbp))

/* tex0 (a u64 variable) = a TEX0 with only the texture and palette base address, the low 14 bits of tbp and cbp: the last lines of
 * OP_TEX0_SET_BASES with the same scratch registers. gcc could write each of these instructions; the evidence is that sister block and the
 * register of the result, the first one that is free while both arguments still live, which C does not give. Only for
 * op_md_tex0_change_tbp_cbp and op_md_tex0_change_limit_tbp_cbp.
 * In: tbp, cbp. Out: tex0. No structure offsets. */
#define OP_TEX0_FROM_BASES(tex0, tbp, cbp) ((tex0) = OP_TEX0_BASE_BITS(tbp, cbp))

/* group->tex0 = the 64-bit value, stored as two words.
 * In: group, value (a variable). Out: the TEX0 of the group; highWord, a scratch variable.
 * Offsets: OmdPrimH 0x8 tex0. */
#define OP_STORE_TEX0(group, value, highWord) ((highWord) = (u32)((value) >> 32), __builtin_memcpy(&(group)->tex0, &(value), 8))

/* INLINE_ASM: Transform count points at vertices by matrix and grow the box $vf16 (minimum) .. $vf17 (maximum) around them.
 * Evidence: `.set noreorder` with a trapping addi in the delay slot.
 * In: matrix, vertices (four floats each), count, $vf16, $vf17. Out: $vf16, $vf17 (xyz); vertices = behind the last point, count is
 * used up. No structure offsets. */
#define OP_MD_BBOX_TRANSFORM_VERTS(matrix, vertices, count) \
    do { \
        for (; (count) > 0; (count)--, (vertices)++) { \
            vu0m_grow_box(matrix, vertices); \
        } \
    } while (0)
static inline void vu0m_grow_box(const void *matrix, const void *vertex)
{
    Vu0Vec point, *min = &vu0_regs.vf[16], *max = &vu0_regs.vf[17];
    int i;

    vu0m_apply_point(&point, matrix, vertex);
    for (i = 0; i < 3; i++) {
        min->f[i] = point.f[i] < min->f[i] ? point.f[i] : min->f[i];
        max->f[i] = point.f[i] > max->f[i] ? point.f[i] : max->f[i];
    }
}

/* ---- light set of a character for the model drawers (op_2B6B50.c) ---- */

/* directions[k] = (-directions[k].xyz, 1) for the three light directions ($vf28-$vf30). The original sets w twice: with vmove.w, and
 * with the three sw behind the vectors.
 * In, out: directions, three rows of four floats. No structure offsets. */
static inline void op_light_flip_directions(void *directions)
{
    Vu0Vec *row = directions;
    int i;

    for (i = 0; i < 3; i++) {
        Vu0Vec v = vu0m_load(&row[i]);

        vu0m_store(&row[i], vu0m_vec(0.0f - v.f[0], 0.0f - v.f[1], 0.0f - v.f[2], 1.0f));
    }
}

/* rgba = an RGBA word from a light colour: each lane times 256, at most 255. OP_LIGHT_COLOR_RGB sets the alpha byte to 0.
 * Lanes below 0 are not limited ($vf29-$vf31). Macros, because the original forms the address of the colour late.
 * In: color, the address of four floats; changeW, instruction text for the fourth lane, $vf31w. Out: rgba, a u32. No structure
 * offsets. */
static inline u32 vu0m_light_color_pack(const void *color, u32 mask)
{
    Vu0Vec v = vu0m_scalev(vu0m_load(color), 256.0f, 4);
    int i;

    for (i = 0; i < 4; i++) {
        v.f[i] = v.f[i] < 255.0f ? v.f[i] : 255.0f;
    }
    return vu0m_pack_u8x4(vu0m_ftoiv(v, 0, 4)) & mask;
}
#define OP_LIGHT_COLOR_RGBA(rgba, color) ((rgba) = vu0m_light_color_pack(color, 0xFFFFFFFF))
#define OP_LIGHT_COLOR_RGB(rgba, color) ((rgba) = vu0m_light_color_pack(color, 0x00FFFFFF))

#endif /* FFX_OP_VU0_H */
