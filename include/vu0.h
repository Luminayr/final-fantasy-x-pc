#ifndef VU0_H
#define VU0_H

#include "common.h"

/* Each helper that has a meaning of its own exists twice: the asm that matches the original, and the same operation in C
 * (on top of vu0_math.h) for other compilers. The comment in front of a group gives the operation. Wrappers for one
 * instruction have no C form unless one stands behind them: a file that still uses such a wrapper is not converted yet
 * (docs/VU0.md).
 *
 * Contents, in the order of the file:
 *   single instructions and copies    VU0_LQC2, MMI_COPY_*, MIPS_*
 *   matrices and colours              VU0_LOAD_MATRIX_ROWS, VU0_MUL_MATRIX, MMI_MUL_COLOR
 *   vectors on $vf30/$vf31            RC_*; VU0_LERP3_256; float to integer, square root: VU0_FTOI0_*, VU0_SQRT
 *   world map                         VU0_ABM_*, MMI_ABM_*
 *   point lists, random numbers       VU0_MORPH_S16_POINT, VU0_RAND_UNIT
 *   particles and trails              VU0_KE_*, VU0_TAIL_*
 *   culling of a node                 YIR_*
 *   vectors on $vf1/$vf2, $vf30/$vf31, $vf9-$vf11   VU0_ADD_XYZ, VU0_LENGTH_XYZ_A3, VU0_WEIGHTED_BLEND_XYZ and others
 *   inline functions                  mmi_*, vu0_*: sums, scaling, normalising, lengths, clip test, ribbon axes
 *   addresses and layout checks       MIPS_HI, VU0_UNIT_MATRIX_VF4, VU0_CHECK_OFFSET
 *   clearing, diagonal matrices       MMI_ZERO_*, MMI_*_MATRIX, and matrix functions on $vf24-$vf31
 * Where a description says dst.xyz, the block still stores all 16 bytes unless it says otherwise: dst.w is the w of the first
 * source, or what the register held before if the result has a register of its own ("left over"). */
#define VU0_ASM 0
#include "vu0_math.h"

/* Legacy single-instruction wrappers, still used by some helper macros. New code writes VU0/MMI instructions as
 * plain __asm__ blocks, one per original asm sequence (docs/ASM_POLICY.md §4); the named multi-instruction helpers
 * further down are the shared fixed operations. */

#define VU0_LQC2(reg, off, p) (vu0_regs.vf[reg] = vu0m_load((const u8 *)(p) + (off)))
#define VU0_SQC2(reg, off, p) vu0m_store((u8 *)(p) + (off), vu0_regs.vf[reg])
/* GPR <-> VU0 register: both move all 128 bits. With a float or an int only the x field has a meaning. */
#define VU0_QMTC2(reg, v) do { __typeof__(v) _v = (v); __builtin_memcpy(&vu0_regs.vf[reg], &_v, sizeof(_v)); } while (0)
#define VU0_QMFC2(v, reg) VU0M_SET_VEC(v, vu0_regs.vf[reg])
#define VU0_QMTC2_NI(reg, v) VU0_QMTC2(reg, v)
#define VU0_QMFC2_NI(v, reg) VU0M_SET_VEC(v, vu0_regs.vf[reg])
/* VU0 control registers (vi0..vi31, Q = vi22, ...) */
#define VU0_CTC2(vi, v) __asm__ volatile("ctc2 %0, $vi" #vi : : "r"(v))
#define VU0_CFC2(v, vi) __asm__ volatile("cfc2 %0, $vi" #vi : "=r"(v))
/* Any vector arithmetic instruction (no GPR operand): VU0_OP("vmulax.xyzw ACC, $vf4, $vf8x") */
#define VU0_OP(s) __asm__ volatile(s)
/* MMI three-operand ALU on 128-bit values: MMI_OP3("pextlw", d, a, b) is `pextlw d, a, b` (u_long128 operands) */
#define MMI_OP3(name, d, a, b) (void)0
/* `sq $zero, off(p)`: 128-bit zero store (ee-gcc would emit por+sq for a TI zero) */
#define MMI_SQ_ZERO(off, p) vu0m_zero((u8 *)(p) + (off), 16)
/* MMI with $zero as the first source: MMI_OP2Z("pextlb", d, b) is `pextlb d, $zero, b` (operands are plain GPR-sized values) */
#define MMI_OP2Z(name, d, b) (void)0
#define VU0_CTC2_NI(vi, v) __asm__ volatile("ctc2.ni %0, $vi" #vi : : "r"(v))
#define VU0_CTC2_NI_ZERO(vi) __asm__ volatile("ctc2.ni $0, $vi" #vi)
#define VU0_CFC2_NI(v, vi) __asm__ volatile("cfc2.ni %0, $vi" #vi : "=r"(v))
/* R5900 integer instruction the compiler never emits (addi, trapping): d = 0 + imm */
#define MIPS_ADDI0(d, imm) __asm__ volatile("addi %0, $0, " #imm : "=r"(d))
/* addi v, v, imm (trapping add, never emitted by the compiler) */
#define MIPS_ADDI(v, imm) ((v) = (__typeof__(v))((uptr)(v) + (imm)))
/* addiu d, $0, imm (li) */
#define MIPS_ADDIU0(d, imm) __asm__ volatile("addiu %0, $0, " #imm : "=r"(d))
/* FPU -> GPR raw bit move (mfc1): lets the float constant be moved to a GPR before the first VU0 macro, as in the original code */
#define MIPS_MFC1(v, f) VU0M_SET_RAW(v, f)
/* MMI_OP2Z that the compiler may move or drop: MMI_OP3Z("pextlh", d, b) is `pextlh d, $0, b` */
#define MMI_OP3Z(name, d, b) (void)0
/* EE kernel call: EE_LI_V1(n) is `addiu $3, $0, n`, EE_SYSCALL(r, a) is `syscall 0` (arg stays in $4, the result comes in $2).
 * The macro does not tie them: a and r have to be variables in $4 and $2. */
#define EE_LI_V1(n) __asm__ volatile("addiu $3, $0, " #n : : : "$3")
#define EE_SYSCALL(r, a) __asm__ volatile("syscall 0" : "=r"(r) : "r"(a) : "$3", "memory")

/* Debug records, including the heap headers copied by sound DMA, have
 * one word for the caller. Keep the offset within this build stable across ASLR. */
#include "ee_data.h"
#define MIPS_STORE_RA(p) (*(s32 *)(p) = (s32)((uptr)__builtin_return_address(0) - (uptr)ffxImage))
/* A 128-bit copy through $a3 ($7) as two statements, for the places where one block (MMI_COPY_VEC_A3) gives other registers than the
 * original: each statement prepares only its own pointer.
 * DEBT(ORDER): MMI_COPY_LQ_A3_IN2 also lists the destination, which its text does not use (only 09053_lancet/beam_draw.c and 09351_hellfire/beam_path.inc need it). */
#define MMI_COPY_LQ_A3(src) (vu0_regs.gpr[7] = vu0m_load(src))
#define MMI_COPY_LQ_A3_IN2(dst, src) MMI_COPY_LQ_A3(src)
#define MMI_COPY_SQ_A3(dst) vu0m_store(dst, vu0_regs.gpr[7])
#define MMI_COPY_VEC_A3(dst, src) vu0m_copy(dst, src)
#define MMI_COPY_VEC_A3_SRC_FIRST(dst, src) vu0m_copy(dst, src)
#define MMI_COPY_VEC_T0(dst, src) vu0m_copy(dst, src)
#define MMI_COPY_VEC_V0(dst, src) vu0m_copy(dst, src)
#define MMI_COPY_VEC_V0_MEM(dst, src) vu0m_copy(dst, src)
/* dst.xyz = src.xyz * scale ($vf4-$vf6, $t0 scratch; dst.w is left over from earlier code) */
#define VU0_SCALE_XYZ(dst, src, scale) vu0m_scale(dst, src, scale, 3)
/* Transfer a VU0 x-lane scalar to an FPU register through $a3 ($7), matching Square's VU0 helpers. */
#define VU0_QMFC2_TO_FLOAT_A3(out, reg) ((out) = vu0_regs.vf[reg].f[0])

/* VU0 setup immediates built through $a3 ($7), as the inline asm blocks of the mesh renderers do:
 * the I register = 255.0f, and the 4096.0f, 4096.0f guard band in a vector register. */
#define VU0_SET_I_255() ((void)(vu0_regs.i = 255.0f))
#define VU0_SET_GUARD_BAND(reg) ((void)(vu0_regs.vf[reg] = vu0m_vec(4096.0f, 4096.0f, 0.0f, 0.0f)))

/* MMI shift by immediate: MMI_OPI("psrlw", d, a, 7) is `psrlw d, a, 7` */
#define MMI_OPI(name, d, a, n) (void)0

/* MMI_OP3 as a volatile statement (keeps its place among the surrounding statements) */
#define MMI_OP3V(name, d, a, b) (void)0


#define VU0_LQC2_IN1(reg, p, p1) VU0_LQC2(reg, 0, p)

/* GPR -> FPU raw bit move (mtc1) */
#define MIPS_MTC1(f, v) VU0M_SET_RAW(f, v)

/* explicit `nop` written inside an original VU0 asm sequence (one instruction) */
#define MIPS_NOP() ((void)0)
/* Integer load/store/shift instructions that the original wrote inside a VU0 asm sequence (one instruction each;
 * written as asm so that they keep their place between the VU0 instructions, e.g. out of branch delay slots) */
#define MIPS_ASM_LW(d, off, p) __asm__ volatile("lw %0, " #off "(%1)" : "=r"(d) : "r"(p) : "memory")
#define MIPS_ASM_SW(v, off, p) __asm__ volatile("sw %0, " #off "(%1)" : : "r"(v), "r"(p) : "memory")
#define MIPS_ASM_SB(v, off, p) __asm__ volatile("sb %0, " #off "(%1)" : : "r"(v), "r"(p) : "memory")
#define MIPS_ASM_DSLL(v, sa) __asm__ volatile("dsll %0, %0, " #sa : "+r"(v))
/* dsll d, s, sa as an instruction of its own (a C shift would be moved into the delay slot of the branch before it) */
#define MIPS_ASM_DSLL_TO(d, s, sa) __asm__ volatile("dsll %0, %1, " #sa : "=r"(d) : "r"(s))

#define MMI_ASM_LQ(r, off, p) __asm__ volatile("lq $" #r ", " #off "(%0)" : : "r"(p) : "$" #r, "memory")
#define MMI_ASM_LQ_IN2(r, off, n, a, b) \
    __asm__ volatile("lq $" #r ", " #off "(%" #n ")" : : "r"(a), "r"(b) : "$" #r, "memory")
#define MMI_ASM_SQ(r, off, p) __asm__ volatile("sq $" #r ", " #off "(%0)" : : "r"(p) : "memory")
/* add d, a, b (trapping add, never emitted by the compiler) */
#define MIPS_ADD(d, a, b) __asm__ volatile("add %0, %1, %2" : "=r"(d) : "r"(a), "r"(b))
/* `sq v, off(p)` of a 128-bit register value as a volatile statement (one instruction; stays in place between other
 * asm statements and out of branch delay slots) */
#define MMI_SQV(v, off, p) do { __typeof__(v) _v = (v); __builtin_memcpy((u8 *)(p) + (off), &_v, 16); } while (0)
/* lq d, off(p) as an instruction of its own, the load counterpart of MMI_SQV */
#define MMI_LQV(d, off, p) \
    ((d) = ({ __typeof__(d) _d; __builtin_memcpy(&_d, (const u8 *)(p) + (off), 16); _d; }))
/* DEBT(FAKE): MMI_ASM_LQ/MMI_ASM_SQ without the "memory" clobber and not volatile, as the original copy macro was
 * written: the compiler keeps treating loads around the copy as loop invariants (op_2point_shadow). The sq only reads its
 * register, but the original names it here as well: the match needs it. */
#define MMI_ASM_LQ_NM(r, off, p) __asm__("lq $" #r ", " #off "(%0)" : : "r"(p) : "$" #r)
#define MMI_ASM_SQ_NM(r, off, p) __asm__("sq $" #r ", " #off "(%0)" : : "r"(p) : "$" #r)

#define MIPS_CVT_W_S(d, s) VU0M_SET_RAW(d, vu0m_ftoi(s)) /* d is a float that holds the bits of an integer */
/* More integer/FPU load-store instructions that the original wrote inside an asm sequence (one instruction each) */
#define MIPS_ASM_LWU(d, off, p) __asm__ volatile("lwu %0, " #off "(%1)" : "=r"(d) : "r"(p) : "memory")
#define MIPS_ASM_ORI(v, imm) __asm__ volatile("ori %0, %0, " #imm : "+r"(v))
#define MIPS_ASM_ANDI(v, imm) __asm__ volatile("andi %0, %0, " #imm : "+r"(v))
#define MIPS_ASM_MTC1_ZERO(f) __asm__ volatile("mtc1 $0, %0" : "=f"(f))


#define VU0_RELOAD_FIRST_A0(p) (void)0

/* The original VU0 blocks were assembled under `.set noreorder`, so gas never moved their last instruction into the delay
 * slot of the branch that follows (it emits a nop there).  Same single instruction, same directive. */
#define VU0_SQC2_NR(vf, off, p) VU0_SQC2(vf, off, p)

/* Named block (§4 rule 5): load the four rows of a 4x4 matrix into vf1..vf4 (set-up for a run of vector transforms) */
#define VU0_LOAD_MATRIX_ROWS(m) vu0m_load4(&vu0_regs.vf[1], m)

/* Named block (docs/ASM_POLICY.md §4 rule 5): dst = a * b, 4x4 matrix product (the sceVu0MulMatrix body as one inline block).
 * Straight-line; the three pointers are compiler-chosen registers. */
#define VU0_MUL_MATRIX(dst, a, b) vu0m_mul_matrix(dst, a, b)

/* Named block (§4 rule 5): dst[0..3] = low byte of (src[i] * mul[i]) >> 19, src and mul four s16 each, dst four colour bytes
 * (one MMI block: pextlh/pmulth/psrlw/ppach/ppacb).
 * Straight-line; the pointers are compiler-chosen. DEBT(REG): the scratch pair is $t0/$t1 as in the original block
 * (compiler-chosen scratch operands pick $v0/$v1 and change the surrounding allocation). */
#define MMI_MUL_COLOR(dst, src, mul) vu0m_mul_color(dst, src, mul)
/* Named block (docs/ASM_POLICY.md §4 rule 5): the rc library's inline 3-vector helpers, one asm block per operation, operands chosen
 * by the compiler ($vf31/$vf30 are the helpers' fixed scratch registers).
 *   RC_VEC3_SUB(d, a, b)    d.xyz = a.xyz - b.xyz
 *   RC_VEC3_ADD(d, a, b)    d.xyz = a.xyz + b.xyz
 *   RC_VEC3_SCALE(d, a, f)  d.xyz = a.xyz * f   (f is a float; its bits go to a GPR for qmtc2)
 *   RC_VEC4_COPY(d, a)      d = a */
#define RC_VEC3_SUB(d, a, b) vu0m_sub(d, a, b, 3)
#define RC_VEC3_ADD(d, a, b) vu0m_add(d, a, b, 3)
#define RC_VEC3_SCALE(d, a, f) vu0m_scale(d, a, VU0M_RAW(f), 3)
#define RC_VEC4_SCALE_VF31(a, f) (vu0_regs.vf[31] = vu0m_scalev(vu0m_load(a), f, 4))
#define RC_VEC4_COPY(d, a) vu0m_copy(d, a)
#define RC_VEC4_FTOI4(d, a) vu0m_store_ftoi(d, a, 4)

/* Named block (§4 rule 5): dst.xyz = a.xyz + (b.xyz - a.xyz) * t.x * (1/256), one straight-line block.
 * The 12 result bytes are stored through a GPR (qmfc2 + sd, pextuw + sw), as in the original.
 * The scratch GPR (constant, then result) is $v0 as in the original block; the pointers are compiler-chosen.
 * DEBT(REG): clobbers beyond the text: $3 (opf_rel, opf_rel2, opu_v_lerp) */
static inline void VU0_LERP3_256(void *dst, const void *a, const void *b, const void *t)
{
    Vu0Vec from = vu0m_load(a);
    Vu0Vec d = vu0m_subv(vu0m_load(b), from, 3);

    d = vu0m_scalev(vu0m_scalev(d, vu0m_load(t).f[0], 3), 1.0f / 256.0f, 3);
    d = vu0m_addv(d, from, 3);
    __builtin_memcpy(dst, &d, 12);
}

/* Named block (opp_model colour/scroll setters), one straight-line block each; the float is read as raw bits from
 * soff(src) and the result is stored at doff(dst).
 *   VU0_FTOI0_CLAMP255_SB   byte  = (int)max(min(f, 255.0), 0.0)
 *   VU0_FTOI0_SHL16_SW      word  = (int)f << 16
 * DEBT(REG): the conversion uses $v0 for the value and only the clamp needs $v1 for the upper limit. */
static inline void VU0_FTOI0_CLAMP255_SB(void *dst, int doff, const void *src, int soff)
{
    float f = *(const float *)((const u8 *)src + soff);

    f = f < 255.0f ? f : 255.0f;
    ((u8 *)dst)[doff] = (u8)(s32)(f > 0.0f ? f : 0.0f);
}
static inline void VU0_FTOI0_SHL16_SW(void *dst, int doff, const void *src, int soff)
{
    *(u32 *)((u8 *)dst + doff) = (u32)vu0m_ftoi(*(const float *)((const u8 *)src + soff)) << 16;
}

/* Named block (§4 rule 5): scalar VU0 helpers, one straight-line block each; operands are compiler-chosen GPRs (a float operand is
 * moved to/from its GPR by the compiler).
 *   VU0_FTOI0(i, f)   i = (int)f            (qmtc2 / vftoi0 / qmfc2 through $vf31)
 *   VU0_SQRT(r, x)    r = sqrt(x)           (qmtc2 / vsqrt Q / vwaitq / vaddq / qmfc2 through $vf31; the result
 *                                           bits come back in the GPR that carried x) */
#define VU0_FTOI0(i, f) VU0M_SET_RAW(i, vu0m_ftoi(VU0M_RAW(f)))
#define VU0_SQRT(r, x) VU0M_SET_RAW(r, vu0m_sqrt(VU0M_RAW(x)))
/* Named block (docs/ASM_POLICY.md §4 rule 5): inline VU0 helpers of the abm world-map code, one straight-line block per operation,
 * pointers chosen by the compiler.
 *   VU0_ABM_APPLY_POINT(dst, m, v)  dst = m * (v.xyz, 1)   (4x4 matrix times point)
 *   VU0_ABM_FTOI4XY(dst, src)       dst.xy = 28.4 fixed point of src.xy, dst.zw = (int)src.zw */
#define VU0_ABM_APPLY_POINT(dst, m, v) vu0m_apply_point(dst, m, v)
#define VU0_ABM_APPLY_POINT_SRC_FIRST(dst, m, v) vu0m_apply_point(dst, m, v)
static inline void VU0_ABM_FTOI4XY(void *dst, const void *src)
{
    Vu0Vec v = vu0m_load(src), xy = vu0m_ftoiv(v, 4, 2);

    v = vu0m_ftoiv(v, 0, 4);
    v.i[0] = xy.i[0];
    v.i[1] = xy.i[1];
    vu0m_store(dst, v);
}

/*   VU0_ABM_MUL_MATRIX(dst, m, a)      dst = m * a, 4x4 (all rows of a loaded first, results stored at the end)
 *   MMI_ABM_COLOR_SCALE(c, p, k)       c = four colour bytes of *p, each (byte * k[i]) >> 7 (k: a weight in the low half of each
 *                                      word)
 *   VU0_ABM_PACK_XYZ1(dst, rec)        dst = (float)(rec->x, rec->y, rec->z, 1) from three s16
 *   VU0_ABM_PACK_XY_OFS(dst, rec, o)   dst = ((float)(rec->x + o->x), (float)(rec->y + o->y), 0, 1) from s16 pairs
 *   VU0_ABM_DIST2(out, a, b)           out = raw float bits of |b - a|^2 (xyz)
 *   VU0_ABM_SQRT(out, in)              out = raw float bits of sqrt(in) (.word = vsqrt Q, $vf2x)
 *   VU0_ABM_FTOI0(out, in)             out = (int)in, in a float (its bits go through $v1 for qmtc2)
 * DEBT(REG): the two PACK blocks use $t0-$t3 as scratch and FTOI0 uses $v1, as the original blocks do. */
#define VU0_ABM_MUL_MATRIX(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define VU0_ABM_MUL_MATRIX_SRC_FIRST(dst, m, a) vu0m_mul_matrix(dst, m, a)
#define MMI_ABM_COLOR_SCALE(c, p, k) \
    do { \
        u8 _in[4], _out[4]; \
        s16 _k[8]; \
        int _i; \
        __builtin_memcpy(_in, p, 4); \
        __builtin_memcpy(_k, &(k), 16); \
        for (_i = 0; _i < 4; _i++) { \
            _out[_i] = (u8)((u32)(_in[_i] * _k[_i * 2]) >> 7); /* weight in the low halfword of each word */ \
        } \
        (c) = 0; \
        __builtin_memcpy(&(c), _out, 4); \
    } while (0)
#define VU0_ABM_PACK_XYZ1(dst, rec) \
    vu0m_store(dst, vu0m_vec(((const s16 *)(rec))[0], ((const s16 *)(rec))[1], ((const s16 *)(rec))[2], 1.0f))
#define VU0_ABM_PACK_XY_OFS(dst, rec, ofs) \
    vu0m_store(dst, vu0m_vec((float)(((const s16 *)(rec))[0] + ((const s16 *)(ofs))[0]), \
                             (float)(((const s16 *)(rec))[1] + ((const s16 *)(ofs))[1]), 0.0f, 1.0f))
#define VU0_ABM_DIST2(out, a, b) VU0M_SET_RAW(out, vu0m_dist2(a, b))
#define VU0_ABM_SQRT(out, in) VU0M_SET_RAW(out, vu0m_sqrt(VU0M_RAW(in)))
#define VU0_ABM_FTOI0(out, in) VU0M_SET_RAW(out, vu0m_ftoi(in))
/*   VU0_ABM_XFORM_XY4(dst, src)        dst = M * ((float)src->x / 16, (float)src->y / 16, 0, 1), src two s16, M the
 *                                      matrix already loaded in $vf28-$vf31
 *   VU0_ABM_PACK_XY_FIX12(dst, src)    dst = ((float)src->x / 4096, (float)src->y / 4096, 0, 1), src two s16
 * DEBT(REG): $t0/$t1 are the scratch registers of the original blocks. */
#define VU0_ABM_XFORM_XY4(dst, src) \
    vu0m_store(dst, vu0m_xform(&vu0_regs.vf[28], ((const s16 *)(src))[0] / 16.0f, ((const s16 *)(src))[1] / 16.0f, 0.0f, 1.0f))
#define VU0_ABM_PACK_XY_FIX12(dst, src) \
    vu0m_store(dst, vu0m_vec(((const s16 *)(src))[0] / 4096.0f, ((const s16 *)(src))[1] / 4096.0f, 0.0f, 1.0f))
/* Named block (§4 rule 5): x = x + (((y - x) * fac) >> 7) on each of four colour bytes (one MMI block; fac is a 128-bit value with
 * the 0..128 blend weight in the low half of each word). DEBT(REG): $t0/$t1 are the scratch registers of the original block. */
#define MMI_ABM_LERP_COLOR(x, y, fac) \
    do { \
        u8 _x[4], _y[4]; \
        s16 _f[8]; \
        int _i; \
        __builtin_memcpy(_x, &(x), 4); \
        __builtin_memcpy(_y, &(y), 4); \
        __builtin_memcpy(_f, &(fac), 16); \
        for (_i = 0; _i < 4; _i++) { \
            _x[_i] = (u8)(_x[_i] + (s32)((u32)((_y[_i] - _x[_i]) * _f[_i * 2]) >> 7)); \
        } \
        __builtin_memcpy(&(x), _x, 4); \
    } while (0)
/* Named block (§4 rule 5): one step of the s16 point-list morph, out[0..2] = a + (b - a) * t with t in $vf6x (set by the caller);
 * advances the three pointers by one point (6 bytes).  Straight-line; the pointers are compiler-chosen.
 * DEBT(FAKE): as in the original block, the pointers are listed as inputs although the block advances them (as in/out
 * operands they count as loop-modified registers and get other callee-saved registers).  They must be variables that
 * hold nothing else and are only used by this block inside the loop.
 * DEBT(REG): scratch registers are $t0..$t2 as in the original block, whose second pextlw of each triple also reads $t3
 * as it happens to be (its result is not used). */
static inline void vu0m_morph_s16_point(s16 *out, const s16 *a, const s16 *b, float t)
{
    int i;

    for (i = 0; i < 3; i++) {
        out[i] = (s16)vu0m_ftoi((float)a[i] + ((float)b[i] - (float)a[i]) * t);
    }
}
#define VU0_MORPH_S16_POINT(out, a, b) \
    (vu0m_morph_s16_point((s16 *)(out), (const s16 *)(a), (const s16 *)(b), vu0_regs.vf[6].f[0]), \
     (out) = (void *)((s16 *)(out) + 3), (a) = (void *)((s16 *)(a) + 3), (b) = (void *)((s16 *)(b) + 3))

/* Named block (§4 rule 5): one pseudo-random float from the VU0 random number generator: R ^= -1 (reseed step), then
 * out = next(R) + (float)-1, i.e. [1, 2) - 1 = [0, 1).  Straight-line; scratch $t0 as in the original block. */
#define VU0_RAND_UNIT(out) VU0M_SET_RAW(out, vu0m_rand_unit())

/* Named block (§4 rule 5): load a constant vector into $vf1 and the float at *pi into the VU0 I register ($vi21). Reads 8 bytes at
 * pi, through $t0, the scratch register the original blocks name. */
#define VU0_LOAD_VF1_I(pk, pi) (vu0_regs.vf[1] = vu0m_load(pk), vu0_regs.i = *(const float *)(pi))

/* Named block (§4 rule 5): inline VU0 vector helpers of the particle trail drawers (keShapeTrail.c), one straight-line block each;
 * pointers and floats are compiler-chosen registers.  DEBT(REG): $v0 is the scratch GPR the original blocks name.
 *   VU0_KE_SCALE_XYZ(dst, src, f)    dst.xyz = src.xyz * f, dst.w kept
 *   VU0_KE_SCALE_XYZW(dst, src, f)   dst = src * f
 *   VU0_KE_SUB_XYZW(dst, a, b)       dst = a - b
 *   VU0_KE_ADD_XYZW(dst, a, b)       dst = a + b
 *   VU0_KE_COPY_XYZW(dst, src)       dst = src
 *   VU0_KE_LENGTH_XYZ(v)             value of the expression: length of v.xyz (the block's result goes through a
 *                                    temporary, as the value of an inline function would)
 *   VU0_KE_FTOI0_SB4(dst, src)       dst[0..3] = low bytes of (int)src.x, .y, .z, .w
 *   VU0_KE_APPLY_MATRIX(dst, m, v)   dst = m * v (4x4 matrix times vector) */
static inline void VU0_KE_SCALE_XYZ(void *dst, const void *src, float f)
{
    Vu0Vec v = vu0m_scalev(vu0m_load(src), f, 3);

    __builtin_memcpy(dst, &v, 12);
}
#define VU0_KE_SCALE_XYZW(dst, src, f) vu0m_scale(dst, src, f, 4)
#define VU0_KE_SUB_XYZW(dst, a, b) vu0m_sub(dst, a, b, 4)
#define VU0_KE_ADD_XYZW(dst, a, b) vu0m_add(dst, a, b, 4)
#define VU0_KE_COPY_XYZW(dst, src) vu0m_copy(dst, src)
#define VU0_KE_LENGTH_XYZ(v) vu0m_len3(v)
static inline void VU0_KE_FTOI0_SB4(void *dst, const void *src)
{
    Vu0Vec v = vu0m_ftoiv(vu0m_load(src), 0, 4);
    int i;

    for (i = 0; i < 4; i++) {
        ((u8 *)dst)[i] = (u8)v.i[i];
    }
}
#define VU0_KE_APPLY_MATRIX(dst, m, v) vu0m_apply(dst, m, v)

/* Named block (§4 rule 5): the tail drawers that keep their state in VU0 registers across the loop (KeShpRibbon_Draw in pppRibbon.c,
 * pppKeShpTail3XDraw in pppShapeTail.c),
 * one straight-line block per operation; pointers are compiler-chosen registers.
 * vf10-13 view matrix, vf14-17 projection matrix, vf6/vf7 scaled x/y axes, vf29 current point, vf28 previous ring
 * point, vf26 next ring point, vf27 = next - previous; vf2-vf5 the matrix being built for the draw call. */
static inline void VU0_TAIL_LOAD_STATE(const void *buf)
{
    const Vu0Vec *b = buf;
    Vu0Vec *vf = vu0_regs.vf;

    vu0m_load4(&vf[10], &b[0]);
    vu0m_load4(&vf[14], &b[4]);
    vf[6] = vu0m_load(&b[8]);
    vf[7] = vu0m_load(&b[9]);
    vf[26] = vu0m_load(&b[16]);
    vf[27] = vu0m_load(&b[17]);
    vf[28] = vu0m_load(&b[18]);
}
/* buf[8].w and buf[9].w are not set by the asm (left-over registers) */
static inline void VU0_TAIL_SETUP(void *buf, const void *m, const void *s)
{
    Vu0Vec *b = buf, scale = vu0m_load(s);

    vu0m_scale(&b[8], m, scale.f[0], 3);
    vu0m_scale(&b[9], (const Vu0Vec *)m + 1, scale.f[1], 3);
    VU0_TAIL_LOAD_STATE(buf);
}
#define VU0_TAIL_LOAD_RING(cur, prev, diff, next) \
    (vu0_regs.vf[29] = vu0m_load(cur), vu0_regs.vf[28] = vu0m_load(prev), \
     vu0_regs.vf[27] = vu0m_load(diff), vu0_regs.vf[26] = vu0m_load(next))
static inline void VU0_TAIL_AXES_POS(const void *f)
{
    Vu0Vec *vf = vu0_regs.vf;
    float s = vu0m_load(f).f[0];
    float w2 = vf[2].f[3], w3 = vf[3].f[3];

    vf[2] = vu0m_scalev(vf[6], s, 3);
    vf[3] = vu0m_scalev(vf[7], s, 3);
    vf[2].f[3] = w2;
    vf[3].f[3] = w3;
    vf[5] = vu0m_xform(&vf[10], vf[29].f[0], vf[29].f[1], vf[29].f[2], 1.0f);
}
static inline void VU0_TAIL_ROLL_AXES(const void *sc)
{
    Vu0Vec *vf = vu0_regs.vf, a = vf[2], b = vf[3], t = vu0m_load(sc);

    vf[2] = vu0m_addv(vu0m_scalev(a, t.f[1], 4), vu0m_scalev(b, t.f[0], 4), 4);
    vf[3] = vu0m_subv(vu0m_scalev(b, t.f[1], 4), vu0m_scalev(a, t.f[0], 4), 4);
}
#define VU0_TAIL_PROJECT() vu0m_mul_matrix(&vu0_regs.vf[2], &vu0_regs.vf[14], &vu0_regs.vf[2])
static inline void VU0_TAIL_STORE(void *buf)
{
    __builtin_memcpy((Vu0Vec *)buf + 12, &vu0_regs.vf[2], 4 * sizeof(Vu0Vec));
    __builtin_memcpy((Vu0Vec *)buf + 16, &vu0_regs.vf[26], 3 * sizeof(Vu0Vec));
}
#define VU0_TAIL_LERP(t) \
    (vu0_regs.vf[29] = vu0m_addv(vu0m_scalev(vu0_regs.vf[27], vu0m_load(t).f[0], 4), vu0_regs.vf[28], 4))
#define VU0_TAIL_NEXT(p) \
    (vu0_regs.vf[28] = vu0_regs.vf[26], vu0_regs.vf[26] = vu0m_load(p), \
     vu0_regs.vf[27] = vu0m_subv(vu0_regs.vf[26], vu0_regs.vf[28], 4))
/* the asm stores the whole register: (length, y * y, z * z, left-over w) */
static inline void VU0_TAIL_SEG_LENGTH(void *len)
{
    Vu0Vec v = vu0_regs.vf[27], sq = vu0m_mulv(v, v, 3);

    sq.f[0] = vu0m_len3v(v);
    vu0m_store(len, sq);
}

/* Named block (§4 rule 5): cull transform of one node.  $vf5 = |M * pos| (M in $vf1..$vf4, abs on x/y only) -> c,
 * $vf6 = rad * scale.x -> r */
static inline void YIR_CULL_XFORM(const void *pos, const void *rad, const void *scale, void *c, void *r)
{
    Vu0Vec p = vu0m_load(pos), s = vu0m_scalev(vu0m_load(rad), vu0m_load(scale).f[0], 4);

    p = vu0m_xform(&vu0_regs.vf[1], p.f[0], p.f[1], p.f[2], p.f[3]);
    p.u[0] &= 0x7FFFFFFF;
    p.u[1] &= 0x7FFFFFFF;
    vu0_regs.vf[5] = p;
    vu0m_store(c, p);
    vu0m_store(r, s);
}
/* Named block (§4 rule 5): out.x = length of $vf5.xyz (.word = vsqrt Q, $vf5x).
 * sqc2 writes a full quadword. The address register and memory output describe the same aligned vector. */
/* the asm stores the whole register: (length, y * y + z * z, z * z, w) */
static inline void YIR_VF5_LENGTH(void *out)
{
    Vu0Vec v = vu0_regs.vf[5], sq = vu0m_mulv(v, v, 3);

    sq.f[0] = vu0m_len3v(v);
    sq.f[1] += sq.f[2];
    vu0_regs.vf[5] = sq;
    vu0m_store(out, sq);
}

/* Named blocks (§4 rule 5): overlay VU0 vector helpers using $vf1/$vf2.
 *   VU0_ADD_XYZ(dst, a, b)         dst.xyz = a.xyz + b.xyz
 *   VU0_ADD_XYZ_INPLACE(dst, src)  dst.xyz += src.xyz
 *   VU0_DIV_XYZ_INPLACE(v, div)    v.xyz /= div (float scalar through a scratch GPR)
 *   VU0_LENGTH_XYZ_A3(out, v)      out = |v.xyz| (result moved through $a3 / $7 to FPU) */
#define VU0_ADD_XYZ(dst, a, b) vu0m_add(dst, a, b, 3)
#define VU0_ADD_XYZ_SRC_FIRST(dst, a, b) vu0m_add(dst, a, b, 3)
#define VU0_SCALE_XYZ_VF1(dst, src, scale) vu0m_scale(dst, src, scale, 3)
#define VU0_SCALE_XYZW_VF1_INPLACE(v, scale) vu0m_scale(v, v, scale, 4)
#define VU0_ADD_XYZ_INPLACE(dst, src) vu0m_add(dst, dst, src, 3)
#define VU0_DIV_XYZ_INPLACE(v, div) vu0m_scale(v, v, vu0m_div(1.0f, div), 3)
#define VU0_LENGTH_XYZ_A3(out, v) ((out) = vu0m_len3(v))

/* Named blocks (§4 rule 5): common 128-bit MMI/VU0 vector and matrix helpers.
 *   MMI_ZERO_MAT4(m)                       zero a 64-byte (4x4 matrix) aligned block with four sq $0 stores
 *   VU0_STORE_UNIT_W(p)                    store $vf0 = (0, 0, 0, 1) to *p
 *   VU0_COPY_VEC_VF31(dst, src)            128-bit vector copy through $vf31 (src operand first)
 *   VU0_ADD_XYZ_VF31_INPLACE(dst, src)     dst.xyz += src.xyz through $vf31/$vf30
 *   VU0_SUB_XYZ_VF31_INPLACE(dst, src)     dst.xyz -= src.xyz through $vf31/$vf30
 *   VU0_FTOI0_INPLACE(v)                   the bits of a float in v become (int)v
 *   VU0_FTOI4_VF31(dst, src)               dst = src as integers with 4 fraction bits, four lanes
 *   VU0_SCALE_XYZ_VF31(dst, src, bits)     dst.xyz = src.xyz * the float with these bits, through $vf31/$vf30
 *   VU0_SCALE_XYZ_BITS_INPLACE(v, bits)    v.xyz *= the float with these bits, through $vf9/$vf10
 *   VU0_ADD_XYZW_VF10(dst, a, b)           dst.xyzw = a.xyzw + b.xyzw through $vf10/$vf11 */
#define MMI_ZERO_MAT4(m) vu0m_zero(m, 64)
#define VU0_STORE_UNIT_W(p) vu0m_unit_w(p)
#define VU0_COPY_VEC_VF31(dst, src) vu0m_copy(dst, src)
#define VU0_ADD_XYZ_VF31_INPLACE(dst, src) vu0m_add(dst, dst, src, 3)
#define VU0_SUB_XYZ_VF31_INPLACE(dst, src) vu0m_sub(dst, dst, src, 3)
#define VU0_FTOI0_INPLACE(v) VU0M_SET_RAW(v, vu0m_ftoi(VU0M_RAW(v)))
#define VU0_FTOI4_VF31(dst, src) vu0m_store_ftoi(dst, src, 4)
#define VU0_SCALE_XYZ_VF31(dst, src, bits) vu0m_scale(dst, src, VU0M_RAW(bits), 3)
#define VU0_SCALE_XYZ_BITS_INPLACE(v, bits) vu0m_scale(v, v, VU0M_RAW(bits), 3)
#define VU0_ADD_XYZW_VF10_INPLACE(dst, src) vu0m_add(dst, dst, src, 4)
#define VU0_ADD_XYZW_VF10(dst, a, b) vu0m_add(dst, a, b, 4)
/* Weighted 3D vector blend: dst.xyz = (a.xyz * weightB + b.xyz * weightA) / (weightA + weightB). */
static inline void VU0_WEIGHTED_BLEND_XYZ(void *dst, const void *a, const void *b, float weightA, float weightB)
{
    Vu0Vec v = vu0m_addv(vu0m_scalev(vu0m_load(a), weightB, 3), vu0m_scalev(vu0m_load(b), weightA, 3), 3);

    vu0m_store(dst, vu0m_scalev(v, vu0m_div(1.0f, weightA + weightB), 3));
}

/* ---- Inline functions: one asm block each. Same operations as above with other scratch registers, plus the ones
 * that had no shared helper. The registers in the name or comment are the ones the original block uses. ---- */

/* MIPS_STORE_RA_T7(p): *p = return address of the function it stands in, through $t7. A macro, so that the C version
 * does not depend on inlining. */
#define MIPS_STORE_RA_T7(p) MIPS_STORE_RA(p)

/* Stores followed by a written-out nop: MMI_SD_ZERO_NOP clears 8 bytes, VU0_STORE_UNIT_W_NOP stores (0, 0, 0, 1) */
#define MMI_SD_ZERO_NOP(p) vu0m_zero(p, 8)
#define VU0_STORE_UNIT_W_NOP(p) vu0m_unit_w(p)

/* base + bytes with a trapping add */
static inline void *mips_add_ptr(int bytes, void *base)
{
    return (u8 *)base + bytes;
}

/* dst[i] = a[i] + b[i] for four s32 (paddw) or four s16 (paddh), through $v0/$v1 */
static inline void mmi_add_s32x4(void *dst, const void *a, const void *b)
{
    vu0m_add_s32x4(dst, a, b);
}

static inline void mmi_add_s16x4(void *dst, const void *a, const void *b)
{
    vu0m_add_s16x4(dst, a, b);
}

/* dst.xyz = a.xyz + b.xyz, a.xyz - b.xyz, src.xyz * s ($vf4-$vf6; dst.w is left over from earlier code).
 * DEBT(FAKE): these and vu0_dot_xyz_vf4 have no "memory" clobber although they access memory: the original cloth code
 * keeps values in registers across them. */
static inline void vu0_add_xyz_vf4(void *dst, const void *a, const void *b)
{
    vu0m_add(dst, a, b, 3);
}

static inline void vu0_sub_xyz_vf4(void *dst, const void *a, const void *b)
{
    vu0m_sub(dst, a, b, 3);
}

static inline void vu0_scale_xyz_vf4(void *dst, const void *src, float s)
{
    vu0m_scale(dst, src, s, 3);
}

/* a.x * b.x + a.y * b.y + a.z * b.z ($vf4/$vf5, result through $v0) */
static inline float vu0_dot_xyz_vf4(const void *a, const void *b)
{
    return vu0m_dot3(a, b);
}

/* dst = m[0] * v.x + m[1] * v.y + m[2] * v.z: rotates a vector, all four lanes ($vf4-$vf8) */
static inline void vu0_apply_basis_vf4(void *dst, const void *m, const void *v)
{
    Vu0Vec row[4], a = vu0m_load(v);

    __builtin_memcpy(row, m, 3 * sizeof(row[0]));
    row[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);
    vu0m_store(dst, vu0m_xform(row, a.f[0], a.f[1], a.f[2], 0.0f));
}

/* Normalising an array in place, with the next vector loaded while the divide runs. $vf4 is the current vector:
 *   vu0_normalize_begin(v)        $vf4 = *v
 *   vu0_normalize_length()        starts the square root of |$vf4.xyz|^2
 *   vu0_normalize_step(next)      next[-1] = ($vf4.xyz / length, 0), then $vf4 = *next (read even after the last vector) */
static inline void vu0_normalize_begin(const void *v)
{
    vu0_regs.vf[4] = vu0m_load(v);
}

static inline void vu0_normalize_length(void)
{
    vu0_regs.q = vu0m_len3v(vu0_regs.vf[4]);
}

static inline void vu0_normalize_step(void *next)
{
    Vu0Vec v = vu0m_scalev(vu0_regs.vf[4], vu0m_div(1.0f, vu0_regs.q), 3);

    v.f[3] = 0.0f;
    vu0_regs.vf[4] = vu0m_load(next);
    vu0m_store((u8 *)next - 16, v);
}

/* dst.xyz = a.xyz * b.xyz, dst.w = a.w ($vf10/$vf11) */
static inline void vu0_mul_xyz_vf10(void *dst, const void *a, const void *b)
{
    vu0m_mul(dst, a, b, 3);
}

/* dst.xyz = b.xyz + a.xyz * b.xyz, dst.w = b.w ($vf10-$vf12). A macro, because one caller ties a to a hard register. */
#define VU0_MUL_ADD_XYZ_VF10(dst, a, b) \
    vu0m_store(dst, vu0m_addv(vu0m_load(b), vu0m_mulv(vu0m_load(a), vu0m_load(b), 3), 3))

/* v.xyz *= s: the float goes through a GPR inside the block ($vf9/$vf10, or $vf30/$vf31).
 * VU0_SCALE_XYZ_VF9 takes that GPR as an int variable, because callers with several of them share it. */
#define VU0_SCALE_XYZ_VF9(v, s, scratch) vu0m_scale(v, v, s, 3)

static inline void vu0_scale_xyz_vf31(void *v, float s)
{
    vu0m_scale(v, v, s, 3);
}

/* dst[i].xyz = src[i].xyz * s[i] for the three axis rows of a matrix, dst[i].w = src[i].w ($vf9-$vf12) */
static inline void vu0_scale_basis_vf9(void *dst, const void *src, const void *s)
{
    Vu0Vec row[3], scale = vu0m_load(s);
    int i;

    __builtin_memcpy(row, src, sizeof(row));
    for (i = 0; i < 3; i++) {
        row[i] = vu0m_scalev(row[i], scale.f[i], 3);
    }
    __builtin_memcpy(dst, row, sizeof(row));
}

/* The same with src = dst, as a macro for matrix pointers in variables tied to a hard register */
#define VU0_SCALE_BASIS_VF9_INPLACE(m, s) vu0_scale_basis_vf9(m, m, s)

/* out = (length of v.xyz, v.y * v.y, v.z * v.z, v.w): callers only use x ($vf9/$vf10).
 * VU0_LENGTH_XYZ_TO is the
 * macro form, for pointers in variables tied to a hard register (an inline function would copy them to another one).
 * VU0_LENGTH_XYZ_TO_V0 also names $v0 as scratch, which the original block does not use but evidently declared.
 * It writes 16 bytes at out, but has no "memory" clobber, as in the original: there gcc keeps the result of the first
 * block in $f0 over the next two, which write new lengths to the same address, and never loads it again:
 *   pppDrawMdlInfDraw     load 0x273DB0, blocks store at 0x273DD8 and 0x273E00, $f0 stored at 0x273DDC and 0x273E20
 *   pppDrawMdlCameraDraw  load 0x275790, blocks store at 0x2757BC and 0x2757E8, $f0 stored at 0x2757C0 and 0x2757F8
 * So C that reads out again after a second block with the same out sees the first length on the EE. All users were
 * looked at for this: they read out once, use the first length openly, or have a comment (and HOST_ONLY where it matters). */
#define VU0_LENGTH_XYZ_TO(out, v) vu0_length_xyz_to(out, v)
#define VU0_LENGTH_XYZ_TO_V0(out, v) vu0_length_xyz_to(out, v)
static inline void vu0_length_xyz_to(void *out, const void *v)
{
    Vu0Vec a = vu0m_load(v), sq = vu0m_mulv(a, a, 3);

    sq.f[0] = vu0m_len3v(a);
    vu0m_store(out, sq);
}

/* out = length of b.xyz - a.xyz ($vf9/$vf10; out is a float that the block leaves in a GPR) */
#define VU0_DISTANCE_XYZ_VF9(out, a, b) ((out) = vu0m_sqrt(vu0m_dist2(a, b)))

/* v.xyz /= length of v.xyz, returns the length ($vf8-$vf10; v.w is left over from earlier code) */
static inline float vu0_normalize_xyz_vf8(void *v)
{
    float len = vu0m_len3(v);

    vu0m_scale(v, v, vu0m_div(1.0f, len), 3);
    return len;
}

/* square root ($vf2). The "memory" of the last statement is part of the match: memory is read again after it. */
static inline float vu0_sqrt_vf2(float x)
{
    return vu0m_sqrt(x);
}

/* dst = (int)src, four lanes ($vf31; same operand order as VU0_FTOI4_VF31) */
static inline void vu0_ftoi0_vf31(void *dst, const void *src)
{
    vu0m_store_ftoi(dst, src, 0);
}

/* Clip test of a point list. vu0_clip_begin(m) loads the projection matrix into $vf4-$vf7;
 * VU0_CLIP_NEXT(v, flags) computes c = m * *v++ and clears every flag that c does not have: bit 0/1 = c.x > |c.w| /
 * c.x < -|c.w|, bits 2-3 the same for y, bits 4-5 for z. Starting from 0x3F, what is left are the planes that all points
 * are outside of. (The flag register also holds the three tests before in its upper bits; flags must not use them.) */
static inline void vu0_clip_begin(const void *m)
{
    vu0m_load4(&vu0_regs.vf[4], m);
}

static inline int vu0m_clip_flags(const Vu0Vec *m, const void *v)
{
    Vu0Vec p = vu0m_load(v), c = vu0m_xform(m, p.f[0], p.f[1], p.f[2], p.f[3]);
    float w = c.f[3] < 0.0f ? -c.f[3] : c.f[3];
    int i, flags = 0;

    for (i = 0; i < 3; i++) {
        flags |= (c.f[i] > w) << (i * 2) | (c.f[i] < -w) << (i * 2 + 1);
    }
    return flags;
}
#define VU0_CLIP_NEXT(v, flags) ((flags) &= vu0m_clip_flags(&vu0_regs.vf[4], v), (v) = (void *)((u8 *)(v) + 16))

/* Axes and origin of a ribbon seen from the front: basis[0] = d.xy normalised, basis[2] = (0, 0, 1, 0),
 * basis[1] = basis[0] x basis[2], basis[3] = *pos ($vf17-$vf22, $vf26) */
static inline void vu0_ribbon_basis(const void *d, void *basis, const void *pos)
{
    Vu0Vec v = vu0m_load(d), *row = basis;
    float inv = vu0m_div(1.0f, vu0m_sqrt(v.f[0] * v.f[0] + v.f[1] * v.f[1]));
    float x = v.f[0] * inv, y = v.f[1] * inv;

    vu0m_copy(&row[3], pos);
    vu0m_store(&row[0], vu0m_vec(x, y, 0.0f, 0.0f));
    vu0m_store(&row[1], vu0m_vec(y, -x, 0.0f, 0.0f));
    vu0m_store(&row[2], vu0m_vec(0.0f, 0.0f, 1.0f, 0.0f));
}

/* MAC flags of the last VU0 instruction: bit 4-7 = result negative in w, z, y, x. In C only the helpers that say so set them. */
#define VU0_GET_MAC_FLAGS(flags) ((flags) = vu0_regs.mac)

/* VU0 reset/break control register FBRST; a port has no such register */
static inline int vu0_get_fbrst(void)
{
    return 0;
}

/* blend weight for VU0_MORPH_S16_POINT, kept in $vf6x */
static inline void vu0_morph_weight(float t)
{
    vu0_regs.vf[6].f[0] = t;
}

/* ---- addresses, single loads, the unit matrix, layout checks ---- */

/* The two halves of a symbol address as separate instructions, where the original keeps the high part in a register of
 * its own: MIPS_HI(hi, sym) then MIPS_LO(d, hi, sym) gives d = &sym. The _V forms stay in place between other statements. */
#define MIPS_HI(hi, sym) ((hi) = 0)
#define MIPS_LO(d, hi, sym) ((d) = (__typeof__(d))(uptr)&(sym))
#define MIPS_HI_V(hi, sym) ((hi) = 0)
#define MIPS_LO_V(d, sym) ((d) = (__typeof__(d))(uptr)&(sym))

/* d = the 32-bit variable var as a load of its own: the compiler does not reuse a copy that it still has in a register */
#define MIPS_LOAD_WORD(d, var) ((d) = (__typeof__(d))(uptr)(var))

/* q = the four bytes of the word v as four words (a GS colour), q being a 128-bit variable */
#define MMI_EXPAND_U8X4(q, v) ((q) = vu0m_expand_u8x4(v))

/* m = the 4x4 unit matrix ($vf4-$vf7) */
static inline void VU0_UNIT_MATRIX_VF4(void *m)
{
    Vu0Vec row[4];
    int i;

    for (i = 0; i < 4; i++) {
        row[i] = vu0m_vec(i == 0, i == 1, i == 2, i == 3);
    }
    __builtin_memcpy(m, row, sizeof(row));
}

/* C version of the wrapper MIPS_ADDIU0 */
#undef MIPS_ADDIU0
#define MIPS_ADDIU0(d, imm) ((d) = (imm))

/* EE layout of a structure whose fields a helper names by their offset. The C versions use the fields. */
#define VU0_CHECK_OFFSET(type, member, offset) extern char vu0_offset_check[1]

/* ---- VU0 data memory, more single instructions ---- */

/* VU0 data memory, 256 quadwords */
#define VU0_DATA_MEM vu0_data_mem

/* DEBT(FAKE): VU0_LOAD_MATRIX_ROWS without the "memory" clobber: the compiler keeps loaded values across it (yiRender.c) */
#define VU0_LOAD_MATRIX_ROWS_NM(m) VU0_LOAD_MATRIX_ROWS(m)

/* d = s and d = imm as 64-bit instructions of their own, where the compiler would use another one or drop the copy */
#define MIPS_DMOVE(d, s) ((d) = (s))
#define MIPS_DADDIU0(d, imm) ((d) = (imm))

/* ---- C versions of single instructions; return address, clearing, diagonal matrices, matrix functions ---- */

/* C versions of single integer instructions: they have a plain C meaning and only stand in asm to keep their place */
#undef MIPS_ADDI0
#undef MIPS_ASM_ORI
#define MIPS_ADDI0(d, imm) ((d) = (imm))
#define MIPS_ASM_ORI(v, imm) ((v) |= (imm))
/* The register number names a slot of vu0_regs */
#undef MMI_ASM_LQ
#undef MMI_ASM_LQ_IN2
#undef MMI_ASM_SQ
#define MMI_ASM_LQ(r, off, p) (vu0_regs.gpr[r] = vu0m_load((const u8 *)(p) + (off)))
#define MMI_ASM_LQ_IN2(r, off, n, a, b) MMI_ASM_LQ(r, off, (n) ? (const u8 *)(b) : (const u8 *)(a))
#define MMI_ASM_SQ(r, off, p) vu0m_store((u8 *)(p) + (off), vu0_regs.gpr[r])

/* Two written-out nops */
#define MIPS_NOP2() ((void)0)

/* Instruction set for the assembler: decides whether it pads a float compare before the branch that uses it */
#define MIPS_SET_ISA3() ((void)0)
#define MIPS_SET_ISA4() ((void)0)

/* Stop with an address error: a store to address 0 */
#define MIPS_CRASH() __builtin_trap()

/* MIPS_STORE_RA_SPR(off): the scratchpad word at `off` = return address (through $v0).
 * MIPS_STORE_RA_NOP(p): MIPS_STORE_RA followed by a written-out nop, without the "memory" clobber. */
#define MIPS_STORE_RA_SPR(off) MIPS_STORE_RA(EE_INT(0x70000000) + (off))
#define MIPS_STORE_RA_NOP(p) MIPS_STORE_RA((uptr)(p))

/* p[i] = GPR i as a word for a debug dump, p[0] = 0; p[1] ($at) is not stored. A port has no such registers. */
#define MIPS_DUMP_GPRS(p) vu0m_zero(p, 0x80)

/* Clear 20 or 32 bytes, or one 0x100-byte record */
#define MMI_ZERO_20(p) vu0m_zero(p, 20)
#define MMI_ZERO_32(p) vu0m_zero(p, 32)
#define MMI_ZERO_256(p) vu0m_zero(p, 256)

/* The words of MMI_EXPAND_U8X4 stored at p + off; leaves v undefined */
#define MMI_EXPAND_U8X4_SQ(p, off, v) \
    do { u_long128 _q = vu0m_expand_u8x4(v); __builtin_memcpy((u8 *)(p) + (off), &_q, 16); } while (0)

/* m = 4x4 unit matrix; a matrix with s, s, s, 1 on its diagonal; one with v.x, v.y, v.z, 1 */
#define MMI_UNIT_MATRIX(m) vu0m_diagonal(m, 1.0f, 1.0f, 1.0f)
#define MMI_SCALE_MATRIX(m, s) vu0m_diagonal(m, s, s, s)
#define MMI_SCALE_MATRIX_XYZ(m, v) \
    vu0m_diagonal(m, ((const float *)(v))[0], ((const float *)(v))[1], ((const float *)(v))[2])

/* Start the VU0 random number generator from the low 23 bits of a word ($vf31) */
#define VU0_RAND_SEED(bits) (vu0_regs.r = (u32)(bits) & 0x7FFFFF)

/* dst = src with t.xyz added to its fourth row */
static inline void vu0_translate_matrix(void *dst, const void *src, const void *t)
{
    Vu0Vec row[4];

    vu0m_load4(row, src);
    row[3] = vu0m_addv(row[3], vu0m_load(t), 3);
    __builtin_memcpy(dst, row, sizeof(row));
}

/* dst = m * a for the upper three rows of both; the fourth row is that of a ($vf24-$vf30) */
static inline void vu0_mul_matrix33(void *dst, const void *m, const void *a)
{
    Vu0Vec row[4], in[4];
    int i;

    vu0m_load4(row, m);
    row[3] = vu0m_vec(0.0f, 0.0f, 0.0f, 0.0f);
    vu0m_load4(in, a);
    for (i = 0; i < 3; i++) {
        in[i] = vu0m_xform(row, in[i].f[0], in[i].f[1], in[i].f[2], 0.0f);
    }
    __builtin_memcpy(dst, in, sizeof(in));
}

/* dst = m[0] * v.x + m[1] * v.y + m[2] * v.z, all four lanes: vu0_apply_basis_vf4 on $vf26-$vf30 */
static inline void vu0_apply_basis_vf26(void *dst, const void *m, const void *v)
{
    vu0_apply_basis_vf4(dst, m, v);
}

/* p = m * (v.xyz, 1), dst = 28.4 fixed point of (p.xyz / p.w, p.w) ($vf26-$vf31) */
static inline void vu0_project_point_ftoi4(void *dst, const void *m, const void *v)
{
    Vu0Vec p;

    vu0m_apply_point(&p, m, v);
    vu0m_store(dst, vu0m_ftoiv(vu0m_scalev(p, vu0m_div(1.0f, p.f[3]), 3), 4, 4));
}

/* dst[i].xyz = src[i].xyz / length, dst[i].w = src[i].w for the three axis rows of a matrix ($vf28, $vf31) */
static inline void vu0_normalize_basis(void *dst, const void *src)
{
    int i;

    for (i = 0; i < 3; i++) {
        vu0m_store((Vu0Vec *)dst + i, vu0m_normalizev(vu0m_load((const Vu0Vec *)src + i)));
    }
}

/* dst.xyz = src.xyz * s with 12 bytes stored, and dst = src * s for four lanes ($vf30/$vf31) */
static inline void vu0_scale_vec3_vf30(void *dst, const void *src, float s)
{
    Vu0Vec v = vu0m_scalev(vu0m_load(src), s, 3);

    __builtin_memcpy(dst, &v, 12);
}

static inline void vu0_scale_xyzw_vf30(void *dst, const void *src, float s)
{
    vu0m_scale(dst, src, s, 4);
}

/* dst = (b.xyz - a.xyz, 1) ($vf30/$vf31) */
static inline void vu0_direction(void *dst, const void *a, const void *b)
{
    Vu0Vec v = vu0m_subv(vu0m_load(b), vu0m_load(a), 3);

    v.f[3] = 1.0f;
    vu0m_store(dst, v);
}

/* length of b.xyz - a.xyz: both vectors reach $vf30/$vf31 through GPRs (.word = vsqrt Q, $vf31x) */
static inline float vu0_distance_xyz_gpr(const void *a, const void *b)
{
    return vu0m_sqrt(vu0m_dist2(a, b));
}

/* MMI_ASM_SQ with a second pointer that is prepared before it, the counterpart of MMI_ASM_LQ_IN2 */
#define MMI_ASM_SQ_IN2(r, off, n, a, b) MMI_ASM_SQ(r, off, (n) ? (u8 *)(b) : (u8 *)(a))

#endif /* VU0_H */
