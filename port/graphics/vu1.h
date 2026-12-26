#ifndef FFX_VU1_H
#define FFX_VU1_H

/* Shared by the two ways to run VU1 microprograms: vu1.c (decoding, and one instruction after the other: the reference) and
 * vu1_blocks.c (the fast one). */
#include "gs.h"
#include "../platform/platform.h"
#include <math.h>
#include <string.h>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif

typedef float F4 __attribute__((vector_size(16)));
typedef s32 I4 __attribute__((vector_size(16)));

enum { PROGRAM_SIZE = 2048, FLAG_DELAY = 4 };
enum { X = 8, Y = 4, Z = 2, W = 1 };      /* bits of the dest field */

/* how the second operand of an upper instruction is made */
enum { FT, FT_X, FT_Y, FT_Z, FT_W, REG_I, REG_Q };
enum { U_NOP, U_ADD, U_SUB, U_MUL, U_MADD, U_MSUB, U_MAX, U_MINI, U_OPMULA, U_OPMSUB, U_ITOF, U_FTOI, U_ABS, U_CLIP };
enum {
    L_NOP, L_LQ, L_SQ, L_ILW, L_ISW, L_IADDIU, L_ISUBIU, L_FCEQ, L_FCSET, L_FCAND, L_FCOR, L_FSEQ, L_FSSET, L_FSAND, L_FSOR,
    L_FMEQ, L_FMAND, L_FMOR, L_FCGET, L_B, L_BAL, L_JR, L_JALR, L_IBEQ, L_IBNE, L_IBLTZ, L_IBGTZ, L_IBLEZ, L_IBGEZ,
    L_IADD, L_ISUB, L_IADDI, L_IAND, L_IOR, L_MOVE, L_MR32, L_LQI, L_SQI, L_LQD, L_SQD, L_DIV, L_SQRT, L_RSQRT, L_WAITQ,
    L_MTIR, L_MFIR, L_ILWR, L_ISWR, L_RNEXT, L_RGET, L_RINIT, L_RXOR, L_MFP, L_XTOP, L_XITOP, L_XGKICK, L_EFU, L_WAITP, L_BAD
};

typedef struct Op {
    u8 valid, upper, source, scale;      /* scale: fraction bits of ITOF and FTOI */
    u8 toAcc, udest, ufs, uft, ufd;
    u8 lower, ldest, fs, ft, fd, fsf, ftf, efu;
    u8 end, hasI, readsFt;
    /* what has to be ready before the pair can start: fields of two registers for the upper, two for the lower instruction */
    struct { u8 reg, fields; } reads[4];
    u8 readsVi[2], waitsQ, waitsP;
    s32 imm;
} Op;


/* The registers besides VF, VI and the memory */
typedef struct VuState {
    F4 acc;
    float i, q, p, nextQ, nextP;      /* i is kept finite */
    u32 r, top, itop, pc;
    u32 clip, status;                 /* the newest ones */
} VuState;
extern VuState vu1State;
extern u32 vu1Code[PROGRAM_SIZE * 2];

#define VF(n) (*(F4 *)vu1Vf[n])
#define SPLAT(x) ((F4){ (x), (x), (x), (x) })

const Op *vu1Decode(u32 pc);
float vu1Quotient(float a, float b);
float vu1Elementary(u32 function, const float *v, float s);
u32 vu1ElementaryCycles(u32 function);
extern int vu1Sent;            /* set by every packet on PATH1 */
extern u32 (*vu1Gif)(const void *data, u32 quadwords);      /* PATH1; replaced by tests */
void vu1Kick(u32 address);
/* Both run from vu1State.pc to the E bit and return the number of instructions */
u32 vu1RunSteps(void);
u32 vu1RunBlocks(void);
int vu1ReadsStatus(void);                                   /* the program memory has instructions that read the status flags */
void vu1BlocksChanged(void);                                /* the program memory is not what it was */

/* ---- the host's floating point unit ---- */

#if defined(__aarch64__)
static inline u64 setMode(void)
{
    u64 old, mode;

    __asm__ volatile("mrs %0, fpcr" : "=r"(old));
    mode = (old & ~0x3C00000ull) | 1ull << 24 | 3ull << 22;      /* denormals are 0, round to zero */
    __asm__ volatile("msr fpcr, %0" : : "r"(mode));
    return old;
}

static inline void restoreMode(u64 old)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(old));
}
#elif defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
static inline u64 setMode(void)
{
    u32 old = _mm_getcsr();

    _mm_setcsr(old | 0xE040);
    return old;
}

static inline void restoreMode(u64 old)
{
    _mm_setcsr((u32)old);
}
#else
static inline u64 setMode(void)
{
    return 0;
}

static inline void restoreMode(u64 old)
{
    (void)old;
}
#endif

/* ---- arithmetic ---- */

/* Exponent 255 becomes the largest number: as integers, positive numbers grow with the bits, and so do negative ones if the
 * bits are unsigned. */
static inline F4 vuFinite(F4 v)
{
#if defined(__aarch64__)
    uint32x4_t bits = vreinterpretq_u32_s32(vminq_s32((int32x4_t)v, vdupq_n_s32(0x7F7FFFFF)));

    return (F4)vminq_u32(bits, vdupq_n_u32(0xFF7FFFFF));
#else
    I4 bits = (I4)v, special = (bits & 0x7F800000) == 0x7F800000;

    return (F4)((bits & ~special) | (((bits & (s32)0x80000000) | 0x7F7FFFFF) & special));
#endif
}

static inline float finite1(float v)
{
    u32 bits;

    memcpy(&bits, &v, 4);
    if ((bits & 0x7F800000) == 0x7F800000) {
        bits = (bits & 0x80000000u) | 0x7F7FFFFF;
        memcpy(&v, &bits, 4);
    }
    return v;
}

static inline F4 blend(F4 old, F4 new, u32 dest)
{
    static const I4 masks[16] = {
        { 0, 0, 0, 0 }, { 0, 0, 0, -1 }, { 0, 0, -1, 0 }, { 0, 0, -1, -1 }, { 0, -1, 0, 0 }, { 0, -1, 0, -1 }, { 0, -1, -1, 0 },
        { 0, -1, -1, -1 }, { -1, 0, 0, 0 }, { -1, 0, 0, -1 }, { -1, 0, -1, 0 }, { -1, 0, -1, -1 }, { -1, -1, 0, 0 },
        { -1, -1, 0, -1 }, { -1, -1, -1, 0 }, { -1, -1, -1, -1 },
    };
    I4 mask = masks[dest];

    return (F4)(((I4)new & mask) | ((I4)old & ~mask));
}

/* MAC flags: zero in bits 0 to 3 (w first), sign in 4 to 7, underflow, overflow */
static inline u32 macFlags(I4 bits, u32 dest)
{
    u32 mac = 0, i;

    for (i = 0; i < 4; i++) {
        if (dest & 8 >> i) {
            u32 b = (u32)bits[i];

            mac |= (b & 0x7FFFFFFF ? 0 : 1u) << (3 - i) | (b >> 31) << (7 - i) | ((b & 0x7FFFFFFF) == 0x7F7FFFFF ? 1u : 0) << (15 - i);
        }
    }
    return mac;
}

static inline F4 convertToInt(F4 v, int fraction)
{
    static const float scales[16] = { [0] = 1, [4] = 16, [12] = 4096, [15] = 32768 };
    I4 r, high, low;

    v = vuFinite(v) * SPLAT(scales[fraction]);
    high = v >= SPLAT(2147483648.0f);
    low = v <= SPLAT(-2147483648.0f);
    v = (F4)((I4)v & ~(high | low));
    r = __builtin_convertvector(v, I4);
    return (F4)(r | (high & 0x7FFFFFFF) | (low & (s32)0x80000000));
}

static inline F4 convertToFloat(F4 v, int fraction)
{
    static const float scales[16] = { [0] = 1, [4] = 1.0f / 16, [12] = 1.0f / 4096, [15] = 1.0f / 32768 };

    return __builtin_convertvector((I4)v, F4) * SPLAT(scales[fraction]);
}

#endif
