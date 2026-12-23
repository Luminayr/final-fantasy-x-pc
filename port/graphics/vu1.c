/* Vector unit 1. Runs the program's own microprograms, instruction by instruction.
 *
 * A pair of instructions takes at least one cycle, and more if it reads a register that is not ready. The cycles matter
 * because flags, Q and P can be read before they change, and the microprograms rely on it.
 * Numbers: no infinity and no NaN (exponent 255 is a normal number, here the largest one), denormals are 0, results are
 * cut off, not rounded. */
#include "gs.h"
#include "../platform/platform.h"
#include <math.h>
#include <string.h>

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
    s32 imm;
} Op;

typedef struct Flags {
    u32 cycle;                 /* when it can be read */
    u32 value;
} Flags;

/* MAC flags are read rarely, so only what they are made of is kept. The status flags add up over all instructions and are only
 * kept if a program that reads them is loaded. */
typedef struct Mac {
    I4 result;
    u32 cycle, dest;
} Mac;

enum { HISTORY = 8 };
_Alignas(16) u8 vu1Memory[0x4000];
_Alignas(16) float vu1Vf[32][4];
u32 vu1Vi[16];
VuStats vu1Stats;
static u32 s_Code[PROGRAM_SIZE * 2];
static Op s_Ops[PROGRAM_SIZE];
static F4 s_Acc;
static float s_I, s_Q, s_P, s_NextQ, s_NextP;
static u32 s_R = 0x3F800000, s_Top, s_Itop, s_Pc;
static u32 s_Cycle, s_QReady, s_PReady, s_QBusy, s_PBusy;
static u32 s_VfReady[32][4], s_ViReady[16];
static Mac s_Mac[HISTORY];
static Flags s_Status[HISTORY], s_Clip[HISTORY];
static u32 s_MacAt, s_StatusAt, s_ClipAt, s_ClipNow, s_StatusNow;
static int s_NeedsStatus;
static u32 s_OldVi, s_OldValue, s_OldCycle;

#define VF(n) (*(F4 *)vu1Vf[n])
#define SPLAT(x) ((F4){ (x), (x), (x), (x) })

/* ---- the host's floating point unit ---- */

#if defined(__aarch64__)
static u64 setMode(void)
{
    u64 old, mode;

    __asm__ volatile("mrs %0, fpcr" : "=r"(old));
    mode = (old & ~0x3C00000ull) | 1ull << 24 | 3ull << 22;      /* denormals are 0, round to zero */
    __asm__ volatile("msr fpcr, %0" : : "r"(mode));
    return old;
}

static void restoreMode(u64 old)
{
    __asm__ volatile("msr fpcr, %0" : : "r"(old));
}
#elif defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
static u64 setMode(void)
{
    u32 old = _mm_getcsr();

    _mm_setcsr(old | 0xE040);
    return old;
}

static void restoreMode(u64 old)
{
    _mm_setcsr((u32)old);
}
#else
static u64 setMode(void)
{
    return 0;
}

static void restoreMode(u64 old)
{
    (void)old;
}
#endif

/* ---- decoding ---- */

static void decodeUpper(Op *o, u32 code)
{
    static const u8 broadcast[8] = { U_ADD, U_SUB, U_MADD, U_MSUB, U_MAX, U_MINI, U_MUL, U_NOP };
    static const u8 plain[8] = { U_ADD, U_MADD, U_MUL, U_MAX, U_SUB, U_MSUB, U_OPMSUB, U_MINI };
    static const u8 fractions[4] = { 0, 4, 12, 15 };
    u32 op = code & 63, special;

    o->udest = code >> 21 & 15;
    o->uft = code >> 16 & 31;
    o->ufs = code >> 11 & 31;
    o->ufd = code >> 6 & 31;
    o->end = code >> 30 & 1;
    o->hasI = code >> 31;
    o->source = FT;
    o->toAcc = 0;
    if (op < 0x1C) {
        o->upper = broadcast[op >> 2];
        o->source = FT_X + (op & 3);
    } else if (op < 0x28) {
        static const u8 ops[12] = { U_MUL, U_MAX, U_MUL, U_MINI, U_ADD, U_MADD, U_ADD, U_MADD, U_SUB, U_MSUB, U_SUB, U_MSUB };
        static const u8 sources[12] = { REG_Q, REG_I, REG_I, REG_I, REG_Q, REG_Q, REG_I, REG_I, REG_Q, REG_Q, REG_I, REG_I };

        o->upper = ops[op - 0x1C];
        o->source = sources[op - 0x1C];
    } else if (op < 0x30) {
        o->upper = plain[op - 0x28];
    } else if (op >= 0x3C) {
        special = o->ufd << 2 | (op & 3);
        o->toAcc = 1;
        o->upper = U_NOP;
        if (special < 0x10) {
            o->upper = broadcast[special >> 2];
            o->source = FT_X + (special & 3);
        } else if (special < 0x18) {
            o->upper = special < 0x14 ? U_ITOF : U_FTOI;
            o->scale = fractions[special & 3];
            o->toAcc = 0;
        } else if (special < 0x1C) {
            o->upper = U_MUL;
            o->source = FT_X + (special & 3);
        } else {
            switch (special) {
            case 0x1C: o->upper = U_MUL, o->source = REG_Q; break;
            case 0x1D: o->upper = U_ABS, o->toAcc = 0; break;
            case 0x1E: o->upper = U_MUL, o->source = REG_I; break;
            case 0x1F: o->upper = U_CLIP, o->toAcc = 0, o->source = FT_W; break;
            case 0x20: o->upper = U_ADD, o->source = REG_Q; break;
            case 0x21: o->upper = U_MADD, o->source = REG_Q; break;
            case 0x22: o->upper = U_ADD, o->source = REG_I; break;
            case 0x23: o->upper = U_MADD, o->source = REG_I; break;
            case 0x24: o->upper = U_SUB, o->source = REG_Q; break;
            case 0x25: o->upper = U_MSUB, o->source = REG_Q; break;
            case 0x26: o->upper = U_SUB, o->source = REG_I; break;
            case 0x27: o->upper = U_MSUB, o->source = REG_I; break;
            case 0x28: o->upper = U_ADD; break;
            case 0x29: o->upper = U_MADD; break;
            case 0x2A: o->upper = U_MUL; break;
            case 0x2C: o->upper = U_SUB; break;
            case 0x2D: o->upper = U_MSUB; break;
            case 0x2E: o->upper = U_OPMULA; break;
            case 0x2F: o->upper = U_NOP; break;
            default:
                FFX_STUB("VU1 upper instruction", "unknown, does nothing");
                break;
            }
        }
    } else {
        o->upper = U_NOP;
        FFX_STUB("VU1 upper instruction", "unknown, does nothing");
    }
    if (o->upper == U_ITOF || o->upper == U_FTOI || o->upper == U_ABS) {      /* the result goes to ft */
        o->ufd = o->uft;
    }
    o->readsFt = o->source <= FT_W && o->upper != U_NOP && o->upper != U_ITOF && o->upper != U_FTOI && o->upper != U_ABS;
}

static void decodeLower(Op *o, u32 code)
{
    static const u8 simple[64] = {
        [0x00] = L_LQ, [0x01] = L_SQ, [0x04] = L_ILW, [0x05] = L_ISW, [0x08] = L_IADDIU, [0x09] = L_ISUBIU, [0x10] = L_FCEQ,
        [0x11] = L_FCSET, [0x12] = L_FCAND, [0x13] = L_FCOR, [0x14] = L_FSEQ, [0x15] = L_FSSET, [0x16] = L_FSAND,
        [0x17] = L_FSOR, [0x18] = L_FMEQ, [0x1A] = L_FMAND, [0x1B] = L_FMOR, [0x1C] = L_FCGET, [0x20] = L_B, [0x21] = L_BAL,
        [0x24] = L_JR, [0x25] = L_JALR, [0x28] = L_IBEQ, [0x29] = L_IBNE, [0x2C] = L_IBLTZ, [0x2D] = L_IBGTZ,
        [0x2E] = L_IBLEZ, [0x2F] = L_IBGEZ,
    };
    static const u8 special[128] = {
        [0x30] = L_MOVE, [0x31] = L_MR32, [0x34] = L_LQI, [0x35] = L_SQI, [0x36] = L_LQD, [0x37] = L_SQD, [0x38] = L_DIV,
        [0x39] = L_SQRT, [0x3A] = L_RSQRT, [0x3B] = L_WAITQ, [0x3C] = L_MTIR, [0x3D] = L_MFIR, [0x3E] = L_ILWR, [0x3F] = L_ISWR,
        [0x40] = L_RNEXT, [0x41] = L_RGET, [0x42] = L_RINIT, [0x43] = L_RXOR, [0x64] = L_MFP, [0x68] = L_XTOP, [0x69] = L_XITOP,
        [0x6C] = L_XGKICK, [0x70] = L_EFU, [0x71] = L_EFU, [0x72] = L_EFU, [0x73] = L_EFU, [0x74] = L_EFU, [0x75] = L_EFU,
        [0x76] = L_EFU, [0x77] = L_EFU, [0x78] = L_EFU, [0x79] = L_EFU, [0x7A] = L_EFU, [0x7B] = L_EFU, [0x7C] = L_EFU,
        [0x7F] = L_WAITP,
    };
    u32 group = code >> 25, op = code & 63;

    o->ldest = code >> 21 & 15;
    o->ft = code >> 16 & 31;
    o->fs = code >> 11 & 31;
    o->fd = code >> 6 & 31;
    o->fsf = code >> 21 & 3;
    o->ftf = code >> 23 & 3;
    o->imm = (s32)(code << 21) >> 21;
    if (o->hasI) {
        o->lower = L_NOP;
        return;
    }
    if (group != 0x40) {
        o->lower = group < 64 ? simple[group] : L_NOP;
        if (o->lower == L_IADDIU || o->lower == L_ISUBIU) {
            o->imm = (s32)((code >> 10 & 0x7800) | (code & 0x7FF));
        } else if (o->lower >= L_FCEQ && o->lower <= L_FCOR) {
            o->imm = (s32)(code & 0xFFFFFF);
        } else if (o->lower >= L_FSEQ && o->lower <= L_FSOR) {
            o->imm = (s32)((code >> 10 & 0x800) | (code & 0x7FF));
            s_NeedsStatus = 1;
        }
    } else if (op < 0x3C) {
        o->lower = op == 0x30 ? L_IADD : op == 0x31 ? L_ISUB : op == 0x32 ? L_IADDI : op == 0x34 ? L_IAND : op == 0x35 ? L_IOR : L_NOP;
        o->imm = (s32)(code << 21) >> 27;
    } else {
        u32 n = o->fd << 2 | (op & 3);

        o->lower = special[n];
        o->efu = n - 0x70;
        if (o->lower == L_MOVE && o->ldest == 0) {
            o->lower = L_NOP;
            return;
        }
    }
    if (o->lower == L_NOP) {
        o->lower = L_BAD;
        FFX_STUB("VU1 lower instruction", "unknown, does nothing");
    }
}

static const Op *decode(u32 pc)
{
    Op *o = &s_Ops[pc];

    if (!o->valid) {
        memset(o, 0, sizeof(*o));
        decodeUpper(o, s_Code[pc * 2 + 1]);
        decodeLower(o, s_Code[pc * 2]);
        o->valid = 1;
    }
    return o;
}

/* ---- timing ---- */

static void waitFor(u32 cycle)
{
    if ((s32)(cycle - s_Cycle) > 0) {
        s_Cycle = cycle;
    }
}

static void waitVf(u32 reg, u32 fields)
{
    const u32 *ready = s_VfReady[reg];

    if (fields & X) {
        waitFor(ready[0]);
    }
    if (fields & Y) {
        waitFor(ready[1]);
    }
    if (fields & Z) {
        waitFor(ready[2]);
    }
    if (fields & W) {
        waitFor(ready[3]);
    }
}

static void busyVf(u32 reg, u32 fields)
{
    u32 *ready = s_VfReady[reg], at = s_Cycle + 4;

    if (!reg) {
        return;
    }
    if (fields & X) {
        ready[0] = at;
    }
    if (fields & Y) {
        ready[1] = at;
    }
    if (fields & Z) {
        ready[2] = at;
    }
    if (fields & W) {
        ready[3] = at;
    }
}

static void push(Flags *history, u32 *at, u32 value)
{
    *at = (*at + 1) % HISTORY;
    history[*at].cycle = s_Cycle + FLAG_DELAY;
    history[*at].value = value;
}

/* The newest value that can be read in this cycle */
static u32 current(const Flags *history, u32 at)
{
    u32 i;

    for (i = 0; i < HISTORY - 1; i++) {
        const Flags *f = &history[(at + HISTORY - i) % HISTORY];

        if ((s32)(f->cycle - s_Cycle) <= 0) {
            return f->value;
        }
    }
    return history[(at + 1) % HISTORY].value;
}

/* ---- arithmetic ---- */

static F4 finite(F4 v)
{
    I4 bits = (I4)v, special = (bits & 0x7F800000) == 0x7F800000;

    return (F4)((bits & ~special) | (((bits & (s32)0x80000000) | 0x7F7FFFFF) & special));
}

static float finite1(float v)
{
    u32 bits;

    memcpy(&bits, &v, 4);
    if ((bits & 0x7F800000) == 0x7F800000) {
        bits = (bits & 0x80000000u) | 0x7F7FFFFF;
        memcpy(&v, &bits, 4);
    }
    return v;
}

static F4 blend(F4 old, F4 new, u32 dest)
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
static u32 macFlags(I4 bits, u32 dest)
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

static void setFlags(F4 result, u32 dest)
{
    Mac *m = &s_Mac[s_MacAt = (s_MacAt + 1) % HISTORY];

    m->result = (I4)result;
    m->dest = dest;
    m->cycle = s_Cycle + FLAG_DELAY;
    if (s_NeedsStatus) {
        u32 mac = macFlags(m->result, dest), status = (mac & 15 ? 1 : 0) | (mac & 0xF0 ? 2 : 0) | (mac & 0xF000 ? 8 : 0);

        s_StatusNow = (s_StatusNow & 0xFF0) | status | status << 6;
        push(s_Status, &s_StatusAt, s_StatusNow);
    }
}

static u32 currentMac(void)
{
    u32 i;

    for (i = 0; i < HISTORY; i++) {
        const Mac *m = &s_Mac[(s_MacAt + HISTORY - i) % HISTORY];

        if ((s32)(m->cycle - s_Cycle) <= 0) {
            return macFlags(m->result, m->dest);
        }
    }
    return 0;
}

static F4 convertToInt(F4 v, int fraction)
{
    static const float scales[16] = { [0] = 1, [4] = 16, [12] = 4096, [15] = 32768 };
    I4 r, high, low;

    v = finite(v) * SPLAT(scales[fraction]);
    high = v >= SPLAT(2147483648.0f);
    low = v <= SPLAT(-2147483648.0f);
    v = (F4)((I4)v & ~(high | low));
    r = __builtin_convertvector(v, I4);
    return (F4)(r | (high & 0x7FFFFFFF) | (low & (s32)0x80000000));
}

static F4 convertToFloat(F4 v, int fraction)
{
    static const float scales[16] = { [0] = 1, [4] = 1.0f / 16, [12] = 1.0f / 4096, [15] = 1.0f / 32768 };

    return __builtin_convertvector((I4)v, F4) * SPLAT(scales[fraction]);
}

/* ---- divisions and the elementary function unit ---- */

static float largest(float sign)
{
    return signbit(sign) ? -3.40282347e+38f : 3.40282347e+38f;
}

static float quotient(float a, float b)
{
    a = finite1(a);
    b = finite1(b);
    if (fabsf(b) < 1.17549435e-38f) {
        return largest(signbit(a) != signbit(b) ? -1.0f : 1.0f);
    }
    return finite1(a / b);
}

static float polynomialAtan(float x)      /* the series that the unit uses, for (t - 1) / (t + 1) */
{
    static const double c[8] = {
        0.999999344348907, -0.333298563957214, 0.199465364217758, -0.130853369832039, 0.096420042216778, -0.055909886956215,
        0.021861229091883, -0.004054057877511,
    };
    double sum = 0, xx = (double)x * x;
    int i;

    for (i = 7; i >= 0; i--) {
        sum = sum * xx + c[i];
    }
    return (float)(sum * x + 0.785398185253143);
}

static float elementary(u32 function, const float *v, float s, u32 *cycles)
{
    double x = finite1(v[0]), y = finite1(v[1]), z = finite1(v[2]), sum = x * x + y * y + z * z, r;
    static const u8 times[16] = { 11, 18, 18, 24, 54, 54, 12, 12, 12, 18, 29, 54, 44, 0, 0, 0 };

    *cycles = times[function];
    s = finite1(s);
    switch (function) {
    case 0x0:      /* ESADD */
        r = sum;
        break;
    case 0x1:      /* ERSADD */
        r = sum != 0 ? 1.0 / sum : 3.40282347e+38;
        break;
    case 0x2:      /* ELENG */
        r = sqrt(sum);
        break;
    case 0x3:      /* ERLENG */
        r = sum != 0 ? 1.0 / sqrt(sum) : 3.40282347e+38;
        break;
    case 0x4:      /* EATANxy */
        return polynomialAtan((float)(x + y != 0 ? (y - x) / (y + x) : 0));
    case 0x5:      /* EATANxz */
        return polynomialAtan((float)(x + z != 0 ? (z - x) / (z + x) : 0));
    case 0x6:      /* ESUM */
        r = x + y + z + finite1(v[3]);
        break;
    case 0x7:      /* ERCPR */
        return quotient(1.0f, s);
    case 0x8:      /* ESQRT */
        r = sqrt(fabs((double)s));
        break;
    case 0x9:      /* ERSQRT */
        r = s != 0 ? 1.0 / sqrt(fabs((double)s)) : 3.40282347e+38;
        break;
    case 0xA: {      /* ESIN */
        double ss = (double)s * s;

        r = s * (1.0 + ss * (-0.166666567325592 + ss * (0.008333025500178 + ss * (-0.000198074136279 + ss * 0.000002601886990))));
        break;
    }
    case 0xB:      /* EATAN */
        return polynomialAtan((float)(s + 1.0 != 0 ? (s - 1.0) / (s + 1.0) : 0));
    default: {      /* EEXP */
        double e = 1.0 + s * (0.249998688697815 + s * (0.031257584691048 + s * (0.002591371303424 + s * (0.000171562001924 +
                   s * (0.000005430199963 + s * 0.000000690600018)))));

        e *= e;
        e *= e;
        r = e != 0 ? 1.0 / e : 3.40282347e+38;
        break;
    }
    }
    return finite1((float)r);
}

/* ---- memory ---- */

static u32 *quadword(u32 address)
{
    return (u32 *)(vu1Memory + (address & 0x3FF) * 16);
}

static void setVi(u32 reg, u32 value)
{
    if (reg) {
        vu1Vi[reg] = value & 0xFFFF;
    }
}

/* A result of the integer unit: a branch in the very next cycle still sees the old value */
static void setViLate(u32 reg, u32 value)
{
    if (reg) {
        s_OldVi = reg;
        s_OldValue = vu1Vi[reg];
        s_OldCycle = s_Cycle;
        vu1Vi[reg] = value & 0xFFFF;
    }
}

static s32 branchVi(u32 reg)
{
    return (s16)(reg && reg == s_OldVi && s_OldCycle + 1 == s_Cycle ? s_OldValue : vu1Vi[reg]);
}

static void kick(u32 address)
{
    u32 total = 0;

    for (;;) {      /* a packet may continue at the beginning of the memory */
        u32 left = 0x400 - (address & 0x3FF), used = gifWrite(GIF_PATH1, quadword(address), left);

        total += used;
        address += used;
        if (used < left || total >= 0x400) {
            break;
        }
        /* used up to the end: either complete there, or it goes on at 0 */
        if (gifIdle(GIF_PATH1)) {
            break;
        }
    }
}

/* ---- running ---- */

static void run(void)
{
    static const u8 order[4] = { X, Y, Z, W };
    u32 pc = s_Pc, target = 0, branch = 0, ending = 0, count = 0;
    u64 mode = setMode();

    for (;;) {
        const Op *o = decode(pc);
        F4 result = { 0, 0, 0, 0 }, loaded = { 0, 0, 0, 0 };
        u32 write = 0, load = 0, loadDest = o->ldest, taken = 0;

        count++;
        /* ---- wait until all operands are ready ---- */
        if (o->upper != U_NOP) {
            u32 fields = o->upper == U_OPMULA || o->upper == U_OPMSUB || o->upper == U_CLIP ? 14 : o->udest;

            if (o->ufs) {
                waitVf(o->ufs, fields);
            }
            if (o->readsFt && o->uft) {
                waitVf(o->uft, o->source == FT ? fields : order[o->source - FT_X]);
            }
        }
        switch (o->lower) {
        case L_SQ:
            waitVf(o->fs, o->ldest);
            waitFor(s_ViReady[o->ft & 15]);
            break;
        case L_SQI:
        case L_SQD:
            waitVf(o->fs, o->ldest);
            waitFor(s_ViReady[o->ft & 15]);
            break;
        case L_MOVE:
            waitVf(o->fs, o->ldest);
            break;
        case L_MR32:
            waitVf(o->fs, 15);
            break;
        case L_DIV:
        case L_SQRT:
        case L_RSQRT:
            waitVf(o->fs, o->lower == L_SQRT ? 0 : order[o->fsf]);
            waitVf(o->ft, order[o->ftf]);
            waitFor(s_QBusy);
            break;
        case L_MTIR:
        case L_RINIT:
        case L_RXOR:
            waitVf(o->fs, order[o->fsf]);
            break;
        case L_EFU:
            waitVf(o->fs, o->efu >= 7 ? order[o->fsf] : 15);
            waitFor(s_PBusy);
            break;
        case L_WAITQ:
            waitFor(s_QBusy);
            break;
        case L_WAITP:
            waitFor(s_PBusy);
            break;
        case L_NOP:
        case L_BAD:
            break;
        case L_LQ:
        case L_LQI:
        case L_LQD:
            waitFor(s_ViReady[o->fs & 15]);
            break;
        default:
            waitFor(s_ViReady[o->fs & 15]);
            waitFor(s_ViReady[o->ft & 15]);
            break;
        }
        if ((s32)(s_QReady - s_Cycle) <= 0) {
            s_Q = s_NextQ;
        }
        if ((s32)(s_PReady - s_Cycle) <= 0) {
            s_P = s_NextP;
        }

        /* ---- upper ---- */
        if (o->upper != U_NOP) {
            F4 a = finite(VF(o->ufs)), b;

            switch (o->source) {
            case FT: b = finite(VF(o->uft)); break;
            case REG_I: b = SPLAT(finite1(s_I)); break;
            case REG_Q: b = SPLAT(finite1(s_Q)); break;
            default: b = SPLAT(finite1(vu1Vf[o->uft][o->source - FT_X])); break;
            }
            write = 1;
            switch (o->upper) {
            case U_ADD: result = a + b; break;
            case U_SUB: result = a - b; break;
            case U_MUL: result = a * b; break;
            case U_MADD: result = s_Acc + a * b; break;
            case U_MSUB: result = s_Acc - a * b; break;
            case U_MAX: {
                I4 m = a > b;

                result = (F4)(((I4)a & m) | ((I4)b & ~m));
                break;
            }
            case U_MINI: {
                I4 m = a < b;

                result = (F4)(((I4)a & m) | ((I4)b & ~m));
                break;
            }
            case U_OPMULA:
            case U_OPMSUB: {
                F4 p = (F4){ a[1], a[2], a[0], 0 } * (F4){ b[2], b[0], b[1], 0 };

                result = o->upper == U_OPMULA ? p : s_Acc - p;
                break;
            }
            case U_ITOF: result = convertToFloat(VF(o->ufs), o->scale); break;
            case U_FTOI: result = convertToInt(VF(o->ufs), o->scale); break;
            case U_ABS: result = (F4)((I4)a & 0x7FFFFFFF); break;
            case U_CLIP: {
                float w = fabsf(b[3]);
                u32 bits = (a[0] > w) | (a[0] < -w) << 1 | (a[1] > w) << 2 | (a[1] < -w) << 3 | (a[2] > w) << 4 | (a[2] < -w) << 5;

                s_ClipNow = (s_ClipNow << 6 | bits) & 0xFFFFFF;
                push(s_Clip, &s_ClipAt, s_ClipNow);
                write = 0;
                break;
            }
            }
            if (o->upper <= U_MSUB || o->upper == U_OPMULA || o->upper == U_OPMSUB) {
                setFlags(result, o->udest);
            }
        }

        /* ---- lower: reads registers as they were before the upper instruction ---- */
        switch (o->lower) {
        case L_NOP:
        case L_BAD:
        case L_WAITQ:
        case L_WAITP:
            break;
        case L_LQ:
            loaded = *(F4 *)quadword(vu1Vi[o->fs & 15] + (u32)o->imm);
            load = o->ft;
            break;
        case L_LQI:
            loaded = *(F4 *)quadword(vu1Vi[o->fs & 15]);
            load = o->ft;
            setViLate(o->fs & 15, vu1Vi[o->fs & 15] + 1);
            break;
        case L_LQD:
            setViLate(o->fs & 15, vu1Vi[o->fs & 15] - 1);
            loaded = *(F4 *)quadword(vu1Vi[o->fs & 15]);
            load = o->ft;
            break;
        case L_SQ: {
            F4 *to = (F4 *)quadword(vu1Vi[o->ft & 15] + (u32)o->imm);

            *to = blend(*to, VF(o->fs), o->ldest);
            break;
        }
        case L_SQI: {
            F4 *to = (F4 *)quadword(vu1Vi[o->ft & 15]);

            *to = blend(*to, VF(o->fs), o->ldest);
            setViLate(o->ft & 15, vu1Vi[o->ft & 15] + 1);
            break;
        }
        case L_SQD: {
            F4 *to;

            setViLate(o->ft & 15, vu1Vi[o->ft & 15] - 1);
            to = (F4 *)quadword(vu1Vi[o->ft & 15]);
            *to = blend(*to, VF(o->fs), o->ldest);
            break;
        }
        case L_ILW:
        case L_ILWR: {
            const u32 *from = quadword(vu1Vi[o->fs & 15] + (o->lower == L_ILW ? (u32)o->imm : 0));

            setVi(o->ft & 15, from[o->ldest & X ? 0 : o->ldest & Y ? 1 : o->ldest & Z ? 2 : 3]);
            s_ViReady[o->ft & 15] = o->ft & 15 ? s_Cycle + 4 : 0;
            break;
        }
        case L_ISW:
        case L_ISWR: {
            u32 *to = quadword(vu1Vi[o->fs & 15] + (o->lower == L_ISW ? (u32)o->imm : 0)), i;

            for (i = 0; i < 4; i++) {
                if (o->ldest & order[i]) {
                    to[i] = vu1Vi[o->ft & 15];
                }
            }
            break;
        }
        case L_IADDIU: setViLate(o->ft & 15, vu1Vi[o->fs & 15] + (u32)o->imm); break;
        case L_ISUBIU: setViLate(o->ft & 15, vu1Vi[o->fs & 15] - (u32)o->imm); break;
        case L_IADDI: setViLate(o->ft & 15, vu1Vi[o->fs & 15] + (u32)o->imm); break;
        case L_IADD: setViLate(o->fd & 15, vu1Vi[o->fs & 15] + vu1Vi[o->ft & 15]); break;
        case L_ISUB: setViLate(o->fd & 15, vu1Vi[o->fs & 15] - vu1Vi[o->ft & 15]); break;
        case L_IAND: setViLate(o->fd & 15, vu1Vi[o->fs & 15] & vu1Vi[o->ft & 15]); break;
        case L_IOR: setViLate(o->fd & 15, vu1Vi[o->fs & 15] | vu1Vi[o->ft & 15]); break;
        case L_FCEQ: setVi(1, current(s_Clip, s_ClipAt) == (u32)o->imm); break;
        case L_FCAND: setVi(1, (current(s_Clip, s_ClipAt) & (u32)o->imm) != 0); break;
        case L_FCOR: setVi(1, (current(s_Clip, s_ClipAt) | (u32)o->imm) == 0xFFFFFF); break;
        case L_FCGET: setVi(o->ft & 15, current(s_Clip, s_ClipAt) & 0xFFF); break;
        case L_FCSET:
            s_ClipNow = (u32)o->imm;
            push(s_Clip, &s_ClipAt, s_ClipNow);
            break;
        case L_FSEQ: setVi(o->ft & 15, current(s_Status, s_StatusAt) == (u32)o->imm); break;
        case L_FSAND: setVi(o->ft & 15, current(s_Status, s_StatusAt) & (u32)o->imm); break;
        case L_FSOR: setVi(o->ft & 15, current(s_Status, s_StatusAt) | (u32)o->imm); break;
        case L_FSSET:
            s_StatusNow = (s_StatusNow & 0x3F) | ((u32)o->imm & 0xFC0);
            push(s_Status, &s_StatusAt, s_StatusNow);
            break;
        case L_FMEQ: setVi(o->ft & 15, currentMac() == vu1Vi[o->fs & 15]); break;
        case L_FMAND: setVi(o->ft & 15, currentMac() & vu1Vi[o->fs & 15]); break;
        case L_FMOR: setVi(o->ft & 15, currentMac() | vu1Vi[o->fs & 15]); break;
        case L_B: taken = 1, target = pc + 1 + (u32)o->imm; break;
        case L_BAL:
            taken = 1, target = pc + 1 + (u32)o->imm;
            setVi(o->ft & 15, pc + 2);
            break;
        case L_JR: taken = 1, target = vu1Vi[o->fs & 15]; break;
        case L_JALR:
            taken = 1, target = vu1Vi[o->fs & 15];
            setVi(o->ft & 15, pc + 2);
            break;
        case L_IBEQ: taken = branchVi(o->fs & 15) == branchVi(o->ft & 15); goto conditional;
        case L_IBNE: taken = branchVi(o->fs & 15) != branchVi(o->ft & 15); goto conditional;
        case L_IBLTZ: taken = branchVi(o->fs & 15) < 0; goto conditional;
        case L_IBGTZ: taken = branchVi(o->fs & 15) > 0; goto conditional;
        case L_IBLEZ: taken = branchVi(o->fs & 15) <= 0; goto conditional;
        case L_IBGEZ: taken = branchVi(o->fs & 15) >= 0;
        conditional:
            if (taken) {
                target = pc + 1 + (u32)o->imm;
            }
            break;
        case L_MOVE:
            loaded = VF(o->fs);
            load = o->ft;
            break;
        case L_MR32: {
            F4 v = VF(o->fs);

            loaded = (F4){ v[1], v[2], v[3], v[0] };
            load = o->ft;
            break;
        }
        case L_DIV:
        case L_SQRT:
        case L_RSQRT: {
            float a = vu1Vf[o->fs][o->fsf], b = vu1Vf[o->ft][o->ftf];
            u32 cycles = o->lower == L_RSQRT ? 13 : 7;

            s_NextQ = o->lower == L_DIV ? quotient(a, b) : o->lower == L_SQRT ? sqrtf(fabsf(finite1(b))) : quotient(a, sqrtf(fabsf(finite1(b))));
            s_QReady = s_QBusy = s_Cycle + cycles;
            break;
        }
        case L_EFU: {
            u32 cycles;

            s_NextP = elementary(o->efu, vu1Vf[o->fs], vu1Vf[o->fs][o->fsf], &cycles);
            s_PReady = s_PBusy = s_Cycle + cycles;
            break;
        }
        case L_MTIR: {
            u32 bits;

            memcpy(&bits, &vu1Vf[o->fs][o->fsf], 4);
            setViLate(o->ft & 15, bits);
            break;
        }
        case L_MFIR: {
            s32 v = (s16)vu1Vi[o->fs & 15];

            loaded = (F4)(I4){ v, v, v, v };
            load = o->ft;
            break;
        }
        case L_MFP:
            loaded = SPLAT(s_P);
            load = o->ft;
            break;
        case L_RNEXT:
            s_R = 0x3F800000 | ((s_R << 1 | ((s_R >> 4 ^ s_R >> 22) & 1)) & 0x7FFFFF);
            /* fall through */
        case L_RGET:
            loaded = (F4)(I4){ (s32)s_R, (s32)s_R, (s32)s_R, (s32)s_R };
            load = o->ft;
            break;
        case L_RINIT:
        case L_RXOR: {
            u32 bits;

            memcpy(&bits, &vu1Vf[o->fs][o->fsf], 4);
            s_R = 0x3F800000 | ((o->lower == L_RXOR ? s_R ^ bits : bits) & 0x7FFFFF);
            break;
        }
        case L_XTOP: setVi(o->ft & 15, s_Top); break;
        case L_XITOP: setVi(o->ft & 15, s_Itop); break;
        case L_XGKICK:
            restoreMode(mode);
            kick(vu1Vi[o->fs & 15]);
            setMode();
            break;
        }

        /* ---- results; if both write the same register, the upper one wins ---- */
        if (load) {
            u32 dest = write && !o->toAcc && o->ufd == load ? 0 : loadDest;

            VF(load) = blend(VF(load), loaded, dest);
            busyVf(load, dest);
        }
        if (write) {
            if (o->toAcc) {
                s_Acc = blend(s_Acc, result, o->upper == U_OPMULA ? 14 : o->udest);
            } else if (o->ufd) {
                VF(o->ufd) = blend(VF(o->ufd), result, o->udest);
                busyVf(o->ufd, o->udest);
            }
        }
        if (o->hasI) {
            memcpy(&s_I, &s_Code[pc * 2], 4);
        }
        s_Cycle++;
        pc = (pc + 1) & (PROGRAM_SIZE - 1);
        if (branch) {      /* this was the delay slot */
            pc = branch - 1;
            branch = 0;
        }
        if (taken) {
            branch = (target & (PROGRAM_SIZE - 1)) + 1;
        }
        if (ending) {
            break;
        }
        ending = o->end;
        if (count > 10000000) {
            ffxLog("VU1: a program that began before instruction %u does not end", pc);
            break;
        }
    }
    s_Pc = pc;
    restoreMode(mode);
    vu1Stats.instructions += count;
    vu1Stats.programs++;
}

void vu1Reset(void)
{
    memset(vu1Vf, 0, sizeof(vu1Vf));
    memset(vu1Vi, 0, sizeof(vu1Vi));
    memset(s_Ops, 0, sizeof(s_Ops));
    vu1Vf[0][3] = 1.0f;
}

void vu1Load(u32 address, const void *code, u32 bytes)
{
    u32 i, first = address / 8;

    for (i = 0; i < bytes / 8; i++) {
        u32 at = (first + i) & (PROGRAM_SIZE - 1);

        memcpy(&s_Code[at * 2], (const u8 *)code + i * 8, 8);
        s_Ops[at].valid = 0;
    }
}

void vu1Continue(u32 top, u32 itop)
{
    u32 i;

    s_Top = top;
    s_Itop = itop;
    vu1Vf[0][3] = 1.0f;
    s_Cycle += 64;      /* the last program has long left the pipeline */
    if (s_Cycle > 1u << 30) {
        s_Cycle = 64;
        s_QReady = s_PReady = s_QBusy = s_PBusy = 0;
        memset(s_VfReady, 0, sizeof(s_VfReady));
        memset(s_ViReady, 0, sizeof(s_ViReady));
        for (i = 0; i < HISTORY; i++) {
            s_Mac[i].cycle = 0;
            s_Status[i].cycle = s_Clip[i].cycle = 0;
        }
    }
    run();
}

void vu1Start(u32 address, u32 top, u32 itop)
{
    s_Pc = address & (PROGRAM_SIZE - 1);
    vu1Continue(top, itop);
}
