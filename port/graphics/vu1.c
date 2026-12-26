/* Vector unit 1. Runs the program's own microprograms, instruction by instruction.
 *
 * A pair of instructions takes at least one cycle, and more if it reads a register that is not ready. The cycles matter
 * because flags, Q and P can be read before they change, and the microprograms rely on it.
 * Numbers: no infinity and no NaN (exponent 255 is a normal number, here the largest one), denormals are 0, results are
 * cut off, not rounded. */
#include "vu1.h"
#include "map_geometry.h"
#include "character_geometry.h"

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
VuState vu1State = { .r = 0x3F800000 };
u32 vu1Code[PROGRAM_SIZE * 2];
static Op s_Ops[PROGRAM_SIZE];
enum { UNKNOWN, MAP, CHARACTER, OTHER };
static int s_Program;
static u32 s_Cycle, s_QReady, s_PReady, s_QBusy, s_PBusy;
static u32 s_VfReady[32][4], s_ViReady[16];
static Mac s_Mac[HISTORY];
static Flags s_Status[HISTORY], s_Clip[HISTORY];
static u32 s_MacAt, s_StatusAt, s_ClipAt;
static int s_NeedsStatus;
int vu1Mode = VU1_BLOCKS;
static u32 s_OldVi, s_OldValue, s_OldCycle;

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

/* The registers that a pair waits for */
static void listReads(Op *o)
{
    static const u8 order[4] = { X, Y, Z, W };

    if (o->upper != U_NOP) {
        u32 fields = o->upper == U_OPMULA || o->upper == U_OPMSUB || o->upper == U_CLIP ? 14 : o->udest;

        o->reads[0].reg = o->ufs;
        o->reads[0].fields = fields;
        if (o->readsFt) {
            o->reads[1].reg = o->uft;
            o->reads[1].fields = o->source == FT ? fields : order[o->source - FT_X];
        }
    }
    o->reads[2].reg = o->fs;
    o->reads[3].reg = o->ft;
    switch (o->lower) {
    case L_SQ:
    case L_SQI:
    case L_SQD:
        o->reads[2].fields = o->ldest;
        o->readsVi[0] = o->ft & 15;
        break;
    case L_MOVE:
        o->reads[2].fields = o->ldest;
        break;
    case L_MR32:
        o->reads[2].fields = 15;
        break;
    case L_DIV:
    case L_RSQRT:
        o->reads[2].fields = order[o->fsf];
        /* fall through */
    case L_SQRT:
        o->reads[3].fields = order[o->ftf];
        o->waitsQ = 1;
        break;
    case L_MTIR:
    case L_RINIT:
    case L_RXOR:
        o->reads[2].fields = order[o->fsf];
        break;
    case L_EFU:
        o->reads[2].fields = o->efu >= 7 ? order[o->fsf] : 15;
        o->waitsP = 1;
        break;
    case L_WAITQ:
        o->waitsQ = 1;
        break;
    case L_WAITP:
        o->waitsP = 1;
        break;
    case L_LQ:
    case L_LQI:
    case L_LQD:
    case L_ILW:
    case L_ILWR:
    case L_IADDIU:
    case L_ISUBIU:
    case L_IADDI:
    case L_FMEQ:
    case L_FMAND:
    case L_FMOR:
    case L_JR:
    case L_JALR:
    case L_IBLTZ:
    case L_IBGTZ:
    case L_IBLEZ:
    case L_IBGEZ:
    case L_MFIR:
    case L_XGKICK:
        o->readsVi[0] = o->fs & 15;
        break;
    case L_ISW:
    case L_ISWR:
    case L_IADD:
    case L_ISUB:
    case L_IAND:
    case L_IOR:
    case L_IBEQ:
    case L_IBNE:
        o->readsVi[0] = o->fs & 15;
        o->readsVi[1] = o->ft & 15;
        break;
    }
}

const Op *vu1Decode(u32 pc)
{
    Op *o = &s_Ops[pc];

    if (!o->valid) {
        memset(o, 0, sizeof(*o));
        decodeUpper(o, vu1Code[pc * 2 + 1]);
        decodeLower(o, vu1Code[pc * 2]);
        listReads(o);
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

static void setFlags(F4 result, u32 dest)
{
    Mac *m = &s_Mac[s_MacAt = (s_MacAt + 1) % HISTORY];

    m->result = (I4)result;
    m->dest = dest;
    m->cycle = s_Cycle + FLAG_DELAY;
    if (s_NeedsStatus) {
        u32 mac = macFlags(m->result, dest), status = (mac & 15 ? 1 : 0) | (mac & 0xF0 ? 2 : 0) | (mac & 0xF000 ? 8 : 0);

        vu1State.status = (vu1State.status & 0xFF0) | status | status << 6;
        push(s_Status, &s_StatusAt, vu1State.status);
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

/* ---- divisions and the elementary function unit ---- */

static float largest(float sign)
{
    return signbit(sign) ? -3.40282347e+38f : 3.40282347e+38f;
}

float vu1Quotient(float a, float b)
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

u32 vu1ElementaryCycles(u32 function)
{
    static const u8 times[16] = { 11, 18, 18, 24, 54, 54, 12, 12, 12, 18, 29, 54, 44, 0, 0, 0 };

    return times[function];
}

float vu1Elementary(u32 function, const float *v, float s)
{
    double x = finite1(v[0]), y = finite1(v[1]), z = finite1(v[2]), sum = x * x + y * y + z * z, r;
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
        return vu1Quotient(1.0f, s);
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

static u32 sendGif(const void *data, u32 quadwords)
{
    frontMarkSolid();
    return gifWrite(GIF_PATH1, data, quadwords);
}

u32 (*vu1Gif)(const void *data, u32 quadwords) = sendGif;

void vu1Kick(u32 address)
{
    u32 total = 0;

    for (;;) {      /* a packet may continue at the beginning of the memory */
        u32 left = 0x400 - (address & 0x3FF), used = vu1Gif(quadword(address), left);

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

u32 vu1RunSteps(void)
{
    static const u8 order[4] = { X, Y, Z, W };
    u32 i, pc = vu1State.pc, target = 0, branch = 0, ending = 0, count = 0;
    u64 mode = setMode();

    for (;;) {
        const Op *o = vu1Decode(pc);
        F4 result = { 0, 0, 0, 0 }, loaded = { 0, 0, 0, 0 };
        u32 write = 0, load = 0, loadDest = o->ldest, taken = 0;

        count++;
        /* ---- wait until all operands are ready ---- */
        for (i = 0; i < 4; i++) {
            waitVf(o->reads[i].reg, o->reads[i].fields);
        }
        waitFor(s_ViReady[o->readsVi[0]]);
        waitFor(s_ViReady[o->readsVi[1]]);
        if (o->waitsQ) {
            waitFor(s_QBusy);
        }
        if (o->waitsP) {
            waitFor(s_PBusy);
        }
        if ((s32)(s_QReady - s_Cycle) <= 0) {
            vu1State.q = vu1State.nextQ;
        }
        if ((s32)(s_PReady - s_Cycle) <= 0) {
            vu1State.p = vu1State.nextP;
        }

        /* ---- upper ---- */
        if (o->upper != U_NOP) {
            F4 a = vuFinite(VF(o->ufs)), b;

            switch (o->source) {
            case FT: b = vuFinite(VF(o->uft)); break;
            case REG_I: b = SPLAT(vu1State.i); break;
            case REG_Q: b = SPLAT(vu1State.q); break;
            default: b = SPLAT(finite1(vu1Vf[o->uft][o->source - FT_X])); break;
            }
            write = 1;
            switch (o->upper) {
            case U_ADD: result = a + b; break;
            case U_SUB: result = a - b; break;
            case U_MUL: result = a * b; break;
            case U_MADD: result = vu1State.acc + a * b; break;
            case U_MSUB: result = vu1State.acc - a * b; break;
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

                result = o->upper == U_OPMULA ? p : vu1State.acc - p;
                break;
            }
            case U_ITOF: result = convertToFloat(VF(o->ufs), o->scale); break;
            case U_FTOI: result = convertToInt(VF(o->ufs), o->scale); break;
            case U_ABS: result = (F4)((I4)a & 0x7FFFFFFF); break;
            case U_CLIP: {
                float w = fabsf(b[3]);
                u32 bits = (a[0] > w) | (a[0] < -w) << 1 | (a[1] > w) << 2 | (a[1] < -w) << 3 | (a[2] > w) << 4 | (a[2] < -w) << 5;

                vu1State.clip = (vu1State.clip << 6 | bits) & 0xFFFFFF;
                push(s_Clip, &s_ClipAt, vu1State.clip);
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
            u32 *to = quadword(vu1Vi[o->fs & 15] + (o->lower == L_ISW ? (u32)o->imm : 0));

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
            vu1State.clip = (u32)o->imm;
            push(s_Clip, &s_ClipAt, vu1State.clip);
            break;
        case L_FSEQ: setVi(o->ft & 15, current(s_Status, s_StatusAt) == (u32)o->imm); break;
        case L_FSAND: setVi(o->ft & 15, current(s_Status, s_StatusAt) & (u32)o->imm); break;
        case L_FSOR: setVi(o->ft & 15, current(s_Status, s_StatusAt) | (u32)o->imm); break;
        case L_FSSET:
            vu1State.status = (vu1State.status & 0x3F) | ((u32)o->imm & 0xFC0);
            push(s_Status, &s_StatusAt, vu1State.status);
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

            vu1State.nextQ = o->lower == L_DIV ? vu1Quotient(a, b) : o->lower == L_SQRT ? sqrtf(fabsf(finite1(b))) : vu1Quotient(a, sqrtf(fabsf(finite1(b))));
            s_QReady = s_QBusy = s_Cycle + cycles;
            break;
        }
        case L_EFU: {
            vu1State.nextP = vu1Elementary(o->efu, vu1Vf[o->fs], vu1Vf[o->fs][o->fsf]);
            s_PReady = s_PBusy = s_Cycle + vu1ElementaryCycles(o->efu);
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
            loaded = SPLAT(vu1State.p);
            load = o->ft;
            break;
        case L_RNEXT:
            vu1State.r = 0x3F800000 | ((vu1State.r << 1 | ((vu1State.r >> 4 ^ vu1State.r >> 22) & 1)) & 0x7FFFFF);
            /* fall through */
        case L_RGET:
            loaded = (F4)(I4){ (s32)vu1State.r, (s32)vu1State.r, (s32)vu1State.r, (s32)vu1State.r };
            load = o->ft;
            break;
        case L_RINIT:
        case L_RXOR: {
            u32 bits;

            memcpy(&bits, &vu1Vf[o->fs][o->fsf], 4);
            vu1State.r = 0x3F800000 | ((o->lower == L_RXOR ? vu1State.r ^ bits : bits) & 0x7FFFFF);
            break;
        }
        case L_XTOP: setVi(o->ft & 15, vu1State.top); break;
        case L_XITOP: setVi(o->ft & 15, vu1State.itop); break;
        case L_XGKICK:
            restoreMode(mode);
            vu1Kick(vu1Vi[o->fs & 15]);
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
                vu1State.acc = blend(vu1State.acc, result, o->upper == U_OPMULA ? 14 : o->udest);
            } else if (o->ufd) {
                VF(o->ufd) = blend(VF(o->ufd), result, o->udest);
                busyVf(o->ufd, o->udest);
            }
        }
        if (o->hasI) {
            memcpy(&vu1State.i, &vu1Code[pc * 2], 4);
            vu1State.i = finite1(vu1State.i);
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
    vu1State.pc = pc;
    restoreMode(mode);
    return count;
}

void vu1Reset(void)
{
    memset(vu1Vf, 0, sizeof(vu1Vf));
    memset(vu1Vi, 0, sizeof(vu1Vi));
    memset(s_Ops, 0, sizeof(s_Ops));
    vu1Vf[0][3] = 1.0f;
}

int vu1ReadsStatus(void)
{
    u32 i;

    for (i = 0; i < PROGRAM_SIZE; i++) {
        u32 group = vu1Code[i * 2] >> 25;

        if (group >= 0x14 && group <= 0x17 && !(vu1Code[i * 2 + 1] >> 31)) {
            return 1;
        }
    }
    return 0;
}

void vu1Load(u32 address, const void *code, u32 bytes)
{
    u32 i, changed = 0, first = address / 8;

    for (i = 0; i < bytes / 8; i++) {
        u32 at = (first + i) & (PROGRAM_SIZE - 1);

        if (memcmp(&vu1Code[at * 2], (const u8 *)code + i * 8, 8)) {
            memcpy(&vu1Code[at * 2], (const u8 *)code + i * 8, 8);
            s_Ops[at].valid = 0;
            changed = 1;
        }
    }
    if (changed) {
        s_Program = UNKNOWN;
        s_NeedsStatus = vu1ReadsStatus();
        vu1BlocksChanged();
    }
}

/* Runs a program both ways and compares what they leave, and what they send */
static u32 s_Sent;

static u32 countGif(const void *data, u32 quadwords)
{
    const u32 *w = data;
    u32 i, used = gifWrite(GIF_PATH1, data, quadwords);

    for (i = 0; i < used * 4; i++) {
        s_Sent = (s_Sent ^ w[i]) * 16777619u;
    }
    return used;
}

/* Check at submission. The specular pass can reuse the surface buffer. */
typedef struct CharacterPacket {
    u32 start, size;
    F4 data[183];
} CharacterPacket;

static struct {
    u32 pc, count, next;
    CharacterPacket packets[3];
} s_Character;

static CharacterPacket *addPacket(u32 start, u32 size)
{
    CharacterPacket *packet = &s_Character.packets[s_Character.count++];

    if (start + size > 1024 || size > 183) {
        ffxFatal("character packet outside memory at %u, %u vectors", start, size);
    }
    packet->start = start;
    packet->size = size;
    return packet;
}

static F4 withCount(F4 tag, u32 count)
{
    return blend(tag, (F4)(I4){ count, 0, 0, 0 }, X);
}

static void characterPackets(u32 pc, const F4 *input, u32 top, CharacterHistory *history)
{
    s_Character.pc = pc;
    s_Character.count = s_Character.next = 0;
    if (pc != 44 && pc != 54 && pc != 70 && pc != 95 && pc != 117 && pc != 162) {
        return;
    }
    if (top + 366 > 1024) {
        ffxFatal("character top %u outside memory", top);
    }
    I4 tag = (I4)input[top + 2];
    CharacterMesh mesh = { input + top + 3, tag[0] & 0x7FFF, !!(tag[1] & 0x8000) };
    CharacterPass pass = { input, input + 12, input + 20, input + 16, VF(8), input[38], !vu1Vi[6] };
    u32 prefix = pc == 54 || pc == 95 ? 0 : 2;

    if (mesh.count > 60) {
        ffxFatal("too many character vertices at %u: %u", pc, mesh.count);
    }
    CharacterPacket *surface = addPacket(top + 185 - prefix, prefix + 1 + mesh.count * 3);
    F4 *vertices = surface->data + prefix + 1;

    if (prefix) {
        surface->data[0] = input[top + 183];
        surface->data[1] = pc == 117 ? input[39] : input[top + 184];
    }
    surface->data[prefix] = (F4)tag;
    characterSurface(vertices, &mesh, &pass, history);
    vu1Stats.characters += mesh.count;

    if (pc == 70 || pc == 95 || pc == 117) {
        CharacterPacket *shadow = addPacket(top + 366, 6 + mesh.count * 2);
        F4 *data = shadow->data;

        memcpy(data, input + 23, 3 * sizeof(F4));
        data[3] = withCount(input[mesh.list ? 28 : 27], mesh.count);
        characterShadow(data + 4, &mesh, input + 4, input + 8, history);
        data[shadow->size - 2] = input[26];
        data[shadow->size - 1] = withCount(input[25], 0);
        vu1Stats.shadows += mesh.count;
    }
    if (pc == 117 || pc == 162) {
        CharacterSpecular spec = { input, input + 30, input[33], input[34], input[29] };
        CharacterPacket *shine = addPacket(top + (pc == 117 ? 183 : 0), 3 + mesh.count * 3);
        F4 *data = shine->data;

        data[0] = input[shine->start];
        data[1] = pc == 117 ? input[40] : input[top + 1];
        data[2] = withCount(input[mesh.list ? 37 : 36], tag[0] & 0xFFFF);
        characterSpecular(data + 3, &mesh, &spec, vertices, history);
        /* The unused fourth component of STQ survives from the input tag. */
        for (u32 j = 0; j < mesh.count; j++) {
            data[3 + j * 3] = blend(data[3 + j * 3], (F4)tag, W);
        }
        vu1Stats.specular += mesh.count;
    }
}

static int drawCharacter(u32 pc, const F4 *input, u32 top)
{
    if (pc == 0) {
        VF(8) = input[35];
        vu1State.pc = 2;
        return 1;
    }
    if (pc == 2 || pc == 42) {
        vu1State.pc = pc == 2 ? 42 : 44;
        return 1;
    }
    if (pc >= 4 && pc <= 18 && !(pc & 1)) {
        static const u32 starts[] = { 44, 162, 70, 117 };

        vu1Vi[6] = (pc >> 1) & 1;
        vu1State.pc = starts[(pc - 4) / 4];
        return 1;
    }
    CharacterHistory history = { VF(23), VF(24), vu1State.clip };

    characterPackets(pc, input, top, &history);
    if (!s_Character.count) {
        return 0;
    }
    vu1Stats.characterGroups++;
    for (u32 i = 0; i < s_Character.count; i++) {
        const CharacterPacket *packet = &s_Character.packets[i];

        memcpy(vu1Memory + packet->start * 16, packet->data, packet->size * sizeof(F4));
        vu1Kick(packet->start);
    }
    if (pc == 117 || pc == 162) {
        VF(8) = input[35];
    }
    VF(23) = history.first;
    VF(24) = history.second;
    vu1State.clip = history.clip;
    vu1State.pc = pc == 44 ? 54 : pc == 70 ? 95 : pc;
    return 1;
}

static u32 skipGif(const void *data, u32 quadwords)      /* finds the end of the packet in the same way, without drawing */
{
    const u32 *w = data;
    static u32 rest;
    u32 used = 0, i;

    if (s_Character.next < s_Character.count) {
        const CharacterPacket *packet = &s_Character.packets[s_Character.next++];
        const u32 *actual = (const u32 *)packet->data;

        if (data != quadword(packet->start)) {
            ffxFatal("character packet at %u starts at %td, expected %u", s_Character.pc, ((const u8 *)data - vu1Memory) / 16, packet->start);
        }
        for (u32 j = 0; j < packet->size * 4; j++) {
            if (w[j] != actual[j]) {
                ffxFatal("character packet at %u, pass %u, word %u: expected %08X, got %08X", s_Character.pc, s_Character.next, j, w[j], actual[j]);
            }
        }
    }
    while (used < quadwords) {
        if (rest & 0x7FFFFFFF) {
            used++;
            rest--;
        } else if (rest) {
            break;
        } else {
            const u32 *tag = w + used * 4;
            u32 loops = tag[0] & 0x7FFF, registers = tag[1] >> 28 ? tag[1] >> 28 : 16, mode = tag[1] >> 26 & 3;

            rest = mode == 0 ? loops * registers : mode == 1 ? (loops * registers + 1) / 2 : loops;
            rest |= (tag[0] & 0x8000) << 16;
            used++;
        }
        if (rest == 0x80000000u) {
            rest = 0;
            break;
        }
    }
    for (i = 0; i < used * 4; i++) {
        s_Sent = (s_Sent ^ w[i]) * 16777619u;
    }
    return used;
}

/* Identify the complete upload. The two programs share start addresses. */
static int program(void)
{
    if (s_Program == UNKNOWN) {
        u32 hash = 2166136261u;

        for (u32 i = 0; i < 1376 * 2; i++) {
            hash = (hash ^ vu1Code[i]) * 16777619u;
            if (i + 1 == 412 * 2 && hash == 0x55B7D4EC) {
                return s_Program = CHARACTER;
            }
        }
        s_Program = hash == 0x07129C16 ? MAP : OTHER;
    }
    return s_Program;
}

/* The adapter between the unpacked streams and the existing GIF rasterizer. */
static MapMatrices s_Matrices;

static void setupMap(u32 pc, const F4 *data)
{
    mapMatrices(&s_Matrices, data + 8, data + 12, data + 16, data + 20, pc == 2 ? data + 32 : NULL);
}

static u32 mapPacket(u32 pc, const F4 *input, u32 top, F4 *packet)
{
    const I4 *words = (const I4 *)input;
    u32 count = words[top][0] & 0xFFFF, animation = words[top + 1][0] & 0xFFFF;
    u32 start = top + (words[top][1] & 0xFFFF);
    u32 streams = animation == 1 || animation == 3 || animation == 4 ? 4 : 3;
    int environment = pc == 490 || pc == 612;
    u32 tag = 6 + count * 9;
    u32 *last = (u32 *)(packet + 5);
    MapVertex *vertices = (MapVertex *)(packet + 6);

    if (start + streams * count * 3 > 1024 || tag > 1024) {
        ffxFatal("map range at %u: top %u count %u start %u", pc, top, count, start);
    }
    const MapMesh mesh = { count, animation, input + start, input + start + count * 3, input + start + count * 6 };
    const MapPass pass = { input[1], input[2], input[3], input[5], input[6], input[7], words[4][0] & 0xFFFF,
                           environment, !environment && (words[5][1] & 0xFFFF), input[0], input + 8 };

    memcpy(packet, input + top + 2, 5 * sizeof(F4));
    packet[5] = input[top + 8];
    mapProject(&s_Matrices, &pass, &mesh, vertices);
    vu1Stats.triangles += count;
    for (u32 first = 0; first < count * 3 && (words[5][0] & 0xFFFF); first += 3) {
        const MapVertex *triangle = vertices + first;
        MapVertex polygon[MAP_POLYGON];
        int culled = 0, n = mapClip(&s_Matrices, &pass, &mesh, first, triangle, polygon, &culled);

        if (!n) {
            continue;
        }
        if (n < 0 || tag + 1 + 3 * n > 1024) {
            ffxFatal("map clip overflow at %u", pc);
        }
        last[0] &= 0x7FFF;
        packet[tag] = input[top + 9];
        last = (u32 *)(packet + tag++);
        last[0] = n;
        if (culled) {
            last[2] = 4095;
        }
        memcpy(packet + tag, polygon, n * sizeof(MapVertex));
        tag += 3 * n;
        vu1Stats.clipped++;
    }
    last[0] |= 0x8000;
    return tag;
}

static int drawMap(u32 pc, const F4 *input, u32 top, int check)
{
    if (pc == 0 || pc == 2) {
        setupMap(pc, input);
        if (check) {
            const F4 *expected = (const F4 *)vu1Memory;

            if (memcmp(s_Matrices.view, expected + 36, sizeof(s_Matrices.view)) ||
                memcmp(s_Matrices.screen, expected + 52, sizeof(s_Matrices.screen)) ||
                (pc == 2 && memcmp(s_Matrices.texture, expected + 40, sizeof(s_Matrices.texture)))) {
                ffxFatal("map matrices differ at start %u", pc);
            }
        } else {
            vu1State.pc = pc == 0 ? 84 : 490;
        }
        return 1;
    }
    if (pc != 84 && pc != 206 && pc != 490 && pc != 612) {
        return 0;
    }
    if (top + 10 > 1024) {
        ffxFatal("map top %u outside memory", top);
    }

    static F4 packet[1024];
    const I4 *words = (const I4 *)input;
    u32 start = top + (words[top][2] & 0xFFFF);
    u32 size = mapPacket(pc, input, top, packet);

    if (start + size > 1024) {
        ffxFatal("map output at %u exceeds memory", start);
    }
    if (check) {
        const u32 *expected = (const u32 *)(vu1Memory + start * 16);
        const u32 *actual = (const u32 *)packet;
        u32 tag = 5, end = 6 + (words[top][0] & 0xFFFF) * 9;

        for (u32 i = 0; i < size; i++) {
            if (i == end) {
                tag = i;
                end += 1 + 3 * (actual[i * 4] & 0x7FFF);
            }
            /* Only xyz is part of STQ. The first run uses w of every third vertex for the area. */
            int scratch = i > tag && (i - tag - 1) % 3 == 0 && (tag != 5 || (i - tag - 1) % 9 != 6);
            for (u32 j = i * 4; j < i * 4 + 4 - scratch; j++) {
                if (expected[j] != actual[j]) {
                    ffxFatal("map packet at %u, word %u: expected %08X, got %08X", pc, j, expected[j], actual[j]);
                }
            }
        }
    } else {
        vu1Stats.mapGroups++;
        memcpy(vu1Memory + start * 16, packet, size * sizeof(F4));
        vu1Kick(start);
        vu1State.pc = pc == 84 || pc == 206 ? 206 : 612;
    }
    return 1;
}

static void checkRun(void)
{
    static _Alignas(16) u8 memory[2][sizeof(vu1Memory)];
    static float vf[2][32][4];
    static u32 vi[2][16], different;
    static VuState state[2];
    u32 sent, first = vu1State.pc, count[2];

    memcpy(memory[0], vu1Memory, sizeof(vu1Memory));
    memcpy(vf[0], vu1Vf, sizeof(vu1Vf));
    memcpy(vi[0], vu1Vi, sizeof(vu1Vi));
    state[0] = vu1State;
    s_Sent = 0;
    vu1Gif = skipGif;
    if (program() == CHARACTER) {
        CharacterHistory history = { VF(23), VF(24), vu1State.clip };

        characterPackets(first, (const F4 *)memory[0], state[0].top, &history);
    }
    count[0] = vu1RunSteps();
    if (s_Character.next != s_Character.count) {
        ffxFatal("missing character packet at %u", first);
    }
    if (program() == MAP) {
        /* After a clipped run the common epilogue jumps back through the
         * saved return address. The new run will overwrite that register. */
        u32 entry = first == 1148 ? vi[0][15] : first;

        drawMap(entry, (const F4 *)memory[0], state[0].top, 1);
    }
    sent = s_Sent;
    memcpy(memory[1], vu1Memory, sizeof(vu1Memory));
    memcpy(vf[1], vu1Vf, sizeof(vu1Vf));
    memcpy(vi[1], vu1Vi, sizeof(vu1Vi));
    state[1] = vu1State;
    memcpy(vu1Memory, memory[0], sizeof(vu1Memory));
    memcpy(vu1Vf, vf[0], sizeof(vu1Vf));
    memcpy(vu1Vi, vi[0], sizeof(vu1Vi));
    vu1State = state[0];
    s_Sent = 0;
    vu1Gif = countGif;
    count[1] = vu1RunBlocks();
    vu1Gif = sendGif;
    vu1Stats.instructions += count[1];
    vu1Stats.programs++;
    if (memcmp(memory[1], vu1Memory, sizeof(vu1Memory)) || memcmp(vf[1], vu1Vf, sizeof(vu1Vf)) || memcmp(vi[1], vu1Vi, sizeof(vu1Vi)) ||
        memcmp(&state[1].acc, &vu1State.acc, 16) || state[1].clip != vu1State.clip || state[1].pc != vu1State.pc || sent != s_Sent ||
        count[0] != count[1]) {
        vu1Stats.different++;
        if (different++ < 10) {
            ffxLog("VU1: the program at %u differs: memory %d vf %d vi %d acc %d clip %d pc %u/%u sent %d count %u/%u", first,
                   memcmp(memory[1], vu1Memory, sizeof(vu1Memory)) != 0, memcmp(vf[1], vu1Vf, sizeof(vu1Vf)) != 0,
                   memcmp(vi[1], vu1Vi, sizeof(vu1Vi)) != 0, memcmp(&state[1].acc, &vu1State.acc, 16) != 0, state[1].clip != vu1State.clip,
                   state[1].pc, vu1State.pc, sent != s_Sent, count[0], count[1]);
        }
    }
}

void vu1Continue(u32 top, u32 itop)
{
    u32 i;

    vu1State.top = top;
    vu1State.itop = itop;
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
    if (vu1Mode == VU1_NATIVE) {
        const F4 *input = (const F4 *)vu1Memory;

        if ((program() == MAP && drawMap(vu1State.pc, input, top, 0)) ||
            (program() == CHARACTER && drawCharacter(vu1State.pc, input, top))) {
            return;
        }
    }
    if (vu1Mode == VU1_CHECK) {
        checkRun();
        return;
    }
    vu1Stats.instructions += vu1Mode == VU1_STEPS ? vu1RunSteps() : vu1RunBlocks();
    vu1Stats.programs++;
}

void vu1Start(u32 address, u32 top, u32 itop)
{
    vu1State.pc = address & (PROGRAM_SIZE - 1);
    vu1Continue(top, itop);
}
