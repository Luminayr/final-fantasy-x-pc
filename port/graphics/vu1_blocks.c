/* VU1 microprograms, translated into blocks of small steps.
 *
 * The cycles of vu1.c depend on the way through the program and on nothing else. So they are worked out once: a block is a
 * piece of program up to the instruction after a branch, together with the state of the pipeline at its beginning (which
 * registers are not ready yet, which flags are still on their way). The steps of a block know without counting which flags
 * they read and when Q and P change. The same piece with another state at its beginning is another block; there are few.
 * Works on every host: a step is a C function with its operands. */
#include "vu1.h"
#include <stdlib.h>

enum { RING = 16, MAX_PAIRS = 128, MAX_STEPS = MAX_PAIRS * 8, PENDING = 8, SCRATCH = 4, HASHES = 4096 };
enum { WATCHED = 5 };      /* so many of the last results of a block may be asked for their flags by the next one */

typedef struct Fast Fast;
typedef struct Step Step;
typedef struct Block Block;

#if defined(__has_attribute)
#if __has_attribute(musttail) && defined(__OPTIMIZE__)
#define TAIL_CALLS 1
#endif
#endif
#ifdef TAIL_CALLS
typedef void (*StepFn)(const Step *s, Fast *f);
#define STEP(name) static void name(const Step *s, Fast *f)
#define GO(to) do { const Step *to_ = (to); __attribute__((musttail)) return to_->fn(to_, f); } while (0)
#define STOP return
#else
typedef const Step *(*StepFn)(const Step *s, Fast *f);
#define STEP(name) static const Step *name(const Step *s, Fast *f)
#define GO(to) return (to)
#define STOP return 0
#endif
#define NEXT GO(s + 1)

struct Step {
    StepFn fn;
    void *d;                   /* where the result goes */
    const void *a, *b;
    u16 mask;                  /* fields */
    u16 back;                  /* flags: how many results ago */
    s32 imm;
};

/* What is still under way, in cycles from now */
typedef struct Pipeline {
    u8 vf[32][4], vi[16];
    u8 q, p, qWaits, pWaits;                                  /* qWaits: Q has not changed yet */
    u8 mac[PENDING], clip[PENDING], status[PENDING];          /* newest first, 0: none */
    u8 lateVi;                                                /* written in the last cycle: a branch sees the old value */
} Pipeline;

struct Block {
    Block *sameHash;
    u32 pc, pairs;
    Pipeline before, after;
    Block *next[2];                                           /* without and with the branch */
    u32 nextPc[2];                                            /* NO_PC: from a register */
    Step steps[];
};
enum { NO_PC = 0xFFFF };

typedef struct Result {
    I4 value;
    u32 dest;
} Result;

struct Fast {
    Result results[RING];
    u32 clips[RING], statuses[RING];
    u32 resultAt, clipAt, statusAt, statusNow;
    u32 taken, target, oldVi, count;
    u64 mode;
};

/* The blocks for one content of the program memory: the game changes it several times in a frame */
typedef struct Program {
    u64 hash;
    u32 used, readsStatus;
    u32 *code;
    Block *blocks[HASHES];
} Program;
enum { PROGRAMS = 64 };

static Fast s_Fast;
static Program *s_Programs[PROGRAMS], *s_Program;
static u32 s_Clock;
static F4 s_Scratch[SCRATCH];
static u32 s_NoVi;

#define FD (*(F4 *)s->d)
#define FA (*(const F4 *)s->a)
#define FB (*(const F4 *)s->b)
#define SA (*(const float *)s->a)
#define SB (*(const float *)s->b)
#define ID (*(u32 *)s->d)
#define IA (*(const u32 *)s->a)
#define IB (*(const u32 *)s->b)

static F4 *memoryAt(u32 address)
{
    return (F4 *)(vu1Memory + (address & 0x3FF) * 16);
}

static void addResult(Fast *f, F4 value, u32 dest)
{
    Result *r = &f->results[f->resultAt = (f->resultAt + 1) % RING];

    r->value = (I4)value;
    r->dest = dest;
}

/* ---- upper instructions ---- */

/* Every arithmetic instruction in eight forms: second operand a vector or one number, all fields or some, operands known to
 * be finite or not. The flag forms also keep the result. */
#define ARITHMETIC_FORM(name, second, clean, all, keep, expression) \
    STEP(name) \
    { \
        F4 a = clean(FA), b = second, acc = vu1State.acc, r = expression; \
        (void)acc; \
        FD = all ? r : blend(FD, r, s->mask); \
        if (keep) { \
            addResult(f, r, s->mask); \
        } \
        NEXT; \
    }
#define AS_IS(x) (x)
#define ARITHMETIC(op, expression) \
    ARITHMETIC_FORM(op##0, FB, AS_IS, 0, 0, expression) \
    ARITHMETIC_FORM(op##1, SPLAT(SB), AS_IS, 0, 0, expression) \
    ARITHMETIC_FORM(op##2, FB, AS_IS, 1, 0, expression) \
    ARITHMETIC_FORM(op##3, SPLAT(SB), AS_IS, 1, 0, expression) \
    ARITHMETIC_FORM(op##4, vuFinite(FB), vuFinite, 0, 0, expression) \
    ARITHMETIC_FORM(op##5, vuFinite(SPLAT(SB)), vuFinite, 0, 0, expression) \
    ARITHMETIC_FORM(op##6, vuFinite(FB), vuFinite, 1, 0, expression) \
    ARITHMETIC_FORM(op##7, vuFinite(SPLAT(SB)), vuFinite, 1, 0, expression) \
    ARITHMETIC_FORM(op##8, vuFinite(FB), vuFinite, 0, 1, expression) \
    ARITHMETIC_FORM(op##9, vuFinite(SPLAT(SB)), vuFinite, 0, 1, expression)
#define FORMS(op) { op##0, op##1, op##2, op##3, op##4, op##5, op##6, op##7, op##8, op##9 }
enum { FORM_ONE = 1, FORM_ALL = 2, FORM_CLEAN = 4, FORM_KEEP = 8 };

static inline F4 larger(F4 a, F4 b)
{
    I4 m = a > b;

    return (F4)(((I4)a & m) | ((I4)b & ~m));
}

static inline F4 smaller(F4 a, F4 b)
{
    I4 m = a < b;

    return (F4)(((I4)a & m) | ((I4)b & ~m));
}

static inline F4 outer(F4 a, F4 b)
{
    return (F4){ a[1], a[2], a[0], 0 } * (F4){ b[2], b[0], b[1], 0 };
}

ARITHMETIC(add, a + b)
ARITHMETIC(sub, a - b)
ARITHMETIC(mul, a * b)
ARITHMETIC(madd, acc + a * b)
ARITHMETIC(msub, acc - a * b)
ARITHMETIC(max, larger(a, b))
ARITHMETIC(mini, smaller(a, b))
ARITHMETIC(opmula, outer(a, b))
ARITHMETIC(opmsub, acc - outer(a, b))

static const StepFn s_Arithmetic[][10] = {
    [U_ADD] = FORMS(add), [U_SUB] = FORMS(sub), [U_MUL] = FORMS(mul), [U_MADD] = FORMS(madd), [U_MSUB] = FORMS(msub),
    [U_MAX] = FORMS(max), [U_MINI] = FORMS(mini), [U_OPMULA] = FORMS(opmula), [U_OPMSUB] = FORMS(opmsub),
};

STEP(itof) { FD = blend(FD, convertToFloat(FA, s->imm), s->mask); NEXT; }
STEP(ftoi) { FD = blend(FD, convertToInt(FA, s->imm), s->mask); NEXT; }
STEP(absolute) { FD = blend(FD, (F4)((I4)vuFinite(FA) & 0x7FFFFFFF), s->mask); NEXT; }
STEP(clip)
{
    F4 a = vuFinite(FA);
    float w = fabsf(finite1(SB));
    u32 bits = (a[0] > w) | (a[0] < -w) << 1 | (a[1] > w) << 2 | (a[1] < -w) << 3 | (a[2] > w) << 4 | (a[2] < -w) << 5;

    vu1State.clip = (vu1State.clip << 6 | bits) & 0xFFFFFF;
    f->clips[f->clipAt = (f->clipAt + 1) % RING] = vu1State.clip;
    NEXT;
}
STEP(addStatus)      /* the sticky flags of the newest result; only for programs that read them */
{
    const Result *r = &f->results[f->resultAt];
    u32 mac = macFlags(r->value, r->dest), status = (mac & 15 ? 1 : 0) | (mac & 0xF0 ? 2 : 0) | (mac & 0xF000 ? 8 : 0);

    vu1State.status = (vu1State.status & 0xFF0) | status | status << 6;
    f->statuses[f->statusAt = (f->statusAt + 1) % RING] = vu1State.status;
    NEXT;
}
STEP(setI) { vu1State.i = s->imm ? *(const float *)&s->imm : 0.0f; NEXT; }

/* ---- lower instructions ---- */

STEP(copy) { FD = FA; NEXT; }
STEP(move) { FD = blend(FD, FA, s->mask); NEXT; }
STEP(mr32) { F4 v = FA; FD = blend(FD, (F4){ v[1], v[2], v[3], v[0] }, s->mask); NEXT; }
STEP(lq) { FD = *memoryAt(IA + (u32)s->imm); NEXT; }
STEP(lqMask) { FD = blend(FD, *memoryAt(IA + (u32)s->imm), s->mask); NEXT; }
STEP(sq) { *memoryAt(IB + (u32)s->imm) = FA; NEXT; }
STEP(sqMask) { F4 *to = memoryAt(IB + (u32)s->imm); *to = blend(*to, FA, s->mask); NEXT; }
STEP(addImm) { ID = (IA + (u32)s->imm) & 0xFFFF; NEXT; }
STEP(iadd) { ID = (IA + IB) & 0xFFFF; NEXT; }
STEP(isub) { ID = (IA - IB) & 0xFFFF; NEXT; }
STEP(iand) { ID = IA & IB; NEXT; }
STEP(ior) { ID = IA | IB; NEXT; }
STEP(setVi) { ID = (u32)s->imm; NEXT; }
STEP(copyVi) { ID = IA & 0xFFFF; NEXT; }      /* also MTIR, XTOP, XITOP */
STEP(keepVi) { f->oldVi = IA; NEXT; }
STEP(ilw) { ID = ((const u32 *)memoryAt(IA + (u32)s->imm))[s->mask] & 0xFFFF; NEXT; }
STEP(isw)
{
    u32 *to = (u32 *)memoryAt(IA + (u32)s->imm), i;

    for (i = 0; i < 4; i++) {
        if (s->mask & 8 >> i) {
            to[i] = IB;
        }
    }
    NEXT;
}
STEP(mfir) { s32 v = (s16)IA; FD = blend(FD, (F4)(I4){ v, v, v, v }, s->mask); NEXT; }
STEP(spread) { FD = blend(FD, SPLAT(SA), s->mask); NEXT; }      /* MFP, RGET */
STEP(rnext)
{
    vu1State.r = 0x3F800000 | ((vu1State.r << 1 | ((vu1State.r >> 4 ^ vu1State.r >> 22) & 1)) & 0x7FFFFF);
    NEXT;
}
STEP(rinit) { vu1State.r = 0x3F800000 | (IA & 0x7FFFFF); NEXT; }
STEP(rxor) { vu1State.r = 0x3F800000 | ((vu1State.r ^ IA) & 0x7FFFFF); NEXT; }
STEP(divide) { vu1State.nextQ = vu1Quotient(SA, SB); NEXT; }
STEP(root) { vu1State.nextQ = sqrtf(fabsf(finite1(SB))); NEXT; }
STEP(divideRoot) { vu1State.nextQ = vu1Quotient(SA, sqrtf(fabsf(finite1(SB)))); NEXT; }
STEP(changeQ) { vu1State.q = vu1State.nextQ; NEXT; }
STEP(changeP) { vu1State.p = vu1State.nextP; NEXT; }
STEP(efu) { vu1State.nextP = vu1Elementary((u32)s->imm, s->a, SB); NEXT; }
STEP(xgkick)
{
    restoreMode(f->mode);
    vu1Kick(IA);
    setMode();
    NEXT;
}

/* flags */
#define CLIPS f->clips[(f->clipAt + RING - s->back) % RING]
#define STATUS f->statuses[(f->statusAt + RING - s->back) % RING]
static u32 macAgo(const Fast *f, u32 back)
{
    const Result *r = &f->results[(f->resultAt + RING - back) % RING];

    return macFlags(r->value, r->dest);
}
STEP(fceq) { ID = CLIPS == (u32)s->imm; NEXT; }
STEP(fcand) { ID = (CLIPS & (u32)s->imm) != 0; NEXT; }
STEP(fcor) { ID = (CLIPS | (u32)s->imm) == 0xFFFFFF; NEXT; }
STEP(fcget) { ID = CLIPS & 0xFFF; NEXT; }
STEP(fcset)
{
    vu1State.clip = (u32)s->imm;
    f->clips[f->clipAt = (f->clipAt + 1) % RING] = vu1State.clip;
    NEXT;
}
STEP(fseq) { ID = STATUS == (u32)s->imm; NEXT; }
STEP(fsand) { ID = STATUS & (u32)s->imm; NEXT; }
STEP(fsor) { ID = STATUS | (u32)s->imm; NEXT; }
STEP(fsset)
{
    vu1State.status = (vu1State.status & 0x3F) | ((u32)s->imm & 0xFC0);
    f->statuses[f->statusAt = (f->statusAt + 1) % RING] = vu1State.status;
    NEXT;
}
STEP(fmeq) { ID = macAgo(f, s->back) == IA; NEXT; }
STEP(fmand) { ID = macAgo(f, s->back) & IA; NEXT; }
STEP(fmor) { ID = macAgo(f, s->back) | IA; NEXT; }

/* branches: decided here, done at the end of the block */
STEP(beq) { f->taken = IA == IB; NEXT; }
STEP(bne) { f->taken = IA != IB; NEXT; }
STEP(bltz) { f->taken = (s16)IA < 0; NEXT; }
STEP(bgtz) { f->taken = (s16)IA > 0; NEXT; }
STEP(blez) { f->taken = (s16)IA <= 0; NEXT; }
STEP(bgez) { f->taken = (s16)IA >= 0; NEXT; }
STEP(jump) { f->taken = 1; f->target = IA & (PROGRAM_SIZE - 1); NEXT; }

static Block *findBlock(u32 pc, const Pipeline *before);

static Block *follow(Block *b, u32 way, Fast *f)
{
    Block *n = b->next[way];

    if (b->nextPc[way] == NO_PC) {
        if (!n || n->pc != f->target) {
            n = b->next[way] = findBlock(f->target, &b->after);
        }
    } else if (!n) {
        n = b->next[way] = findBlock(b->nextPc[way], &b->after);
    }
    return n;
}

static int tooLong(u32 count)
{
    return count > 10000000;
}

STEP(leaveBranch)
{
    Block *b = s->d, *n;

    f->count += b->pairs;
    n = follow(b, f->taken, f);
    if (tooLong(f->count)) {
        ffxLog("VU1: a program does not end; it is at instruction %u", n->pc);
        vu1State.pc = n->pc;
        STOP;
    }
    GO(n->steps);
}

STEP(leave)
{
    Block *b = s->d, *n;

    f->count += b->pairs;
    n = follow(b, 0, f);
    GO(n->steps);
}

STEP(end)
{
    Block *b = s->d;
    u32 way = s->imm ? f->taken : 0;

    f->count += b->pairs;
    vu1State.pc = b->nextPc[way] == NO_PC ? f->target : b->nextPc[way];
    vu1State.q = vu1State.nextQ;      /* nobody sees when */
    vu1State.p = vu1State.nextP;
    STOP;
}

/* ---- translation ---- */

typedef struct Maker {
    Step steps[MAX_STEPS];
    u32 count;
    s32 now;
    s32 vf[32][4], vi[16], q, p;                              /* the cycle in which they are ready */
    int qWaits, pWaits;
    struct Under {
        s32 ready[PENDING + 1];                               /* newest first */
        u32 count;
    } mac, clip, status;
    u32 results[MAX_PAIRS], resultCount;                      /* the steps that make MAC flags */
    u8 keeps[MAX_PAIRS];
    struct {
        u32 step, result, before;                             /* the result; before: made in an earlier block, so many ago */
    } readers[MAX_PAIRS];
    u32 readerCount;
    u8 known[33];                                             /* fields that are finite */
    u32 lateVi;
} Maker;

static Step *add(Maker *m, StepFn fn)
{
    Step *s = &m->steps[m->count++];

    memset(s, 0, sizeof(*s));
    s->fn = fn;
    return s;
}

static void under(struct Under *u, s32 ready)
{
    memmove(u->ready + 1, u->ready, sizeof(u->ready) - sizeof(u->ready[0]));
    u->ready[0] = ready;
    u->count = u->count < PENDING ? u->count + 1 : PENDING;
}

static u32 notReady(const struct Under *u, s32 now)
{
    u32 i;

    for (i = 0; i < u->count && u->ready[i] > now; i++) {
    }
    return i;
}

static void waitUntil(Maker *m, s32 cycle)
{
    if (cycle > m->now) {
        m->now = cycle;
    }
}

static u32 *viTo(u32 reg)
{
    return reg ? &vu1Vi[reg] : &s_NoVi;
}

static F4 *vfTo(u32 reg)
{
    return reg ? &VF(reg) : &s_Scratch[SCRATCH - 1];
}

static int isBranch(u32 lower)
{
    return lower >= L_B && lower <= L_IBGEZ;
}

/* Integer results that a branch in the next cycle does not see yet */
static u32 lateResult(const Op *o)
{
    switch (o->lower) {
    case L_LQI:
    case L_LQD:
        return o->fs & 15;
    case L_SQI:
    case L_SQD:
    case L_IADDIU:
    case L_ISUBIU:
    case L_IADDI:
    case L_MTIR:
        return o->ft & 15;
    case L_IADD:
    case L_ISUB:
    case L_IAND:
    case L_IOR:
        return o->fd & 15;
    }
    return 0;
}

static u32 vfResult(const Op *o)      /* the vector register that the lower instruction writes */
{
    switch (o->lower) {
    case L_LQ:
    case L_LQI:
    case L_LQD:
    case L_MOVE:
    case L_MR32:
    case L_MFIR:
    case L_MFP:
    case L_RNEXT:
    case L_RGET:
        return o->ft;
    }
    return 0;
}

static void busy(Maker *m, u32 reg, u32 dest)
{
    u32 i;

    for (i = 0; reg && i < 4; i++) {
        if (dest & 8 >> i) {
            m->vf[reg][i] = m->now + 4;
        }
    }
}

static void makeUpper(Maker *m, const Op *o, const Program *program)
{
    Step *s;
    F4 *to = o->toAcc ? &vu1State.acc : vfTo(o->ufd);
    u32 toReg = o->toAcc ? 32 : o->ufd, dest = o->udest;

    if (o->upper == U_OPMULA || (o->upper == U_OPMSUB && o->toAcc)) {
        dest = 14;
    }
    switch (o->upper) {
    case U_NOP:
        return;
    case U_CLIP:
        s = add(m, clip);
        s->a = &VF(o->ufs);
        s->b = &vu1Vf[o->uft][3];
        under(&m->clip, m->now + 4);
        return;
    case U_ITOF:
    case U_FTOI:
    case U_ABS:
        s = add(m, o->upper == U_ITOF ? itof : o->upper == U_FTOI ? ftoi : absolute);
        s->d = to;
        s->a = &VF(o->ufs);
        s->mask = o->udest;
        s->imm = o->scale;
        if (toReg) {
            m->known[toReg] = o->upper == U_FTOI ? m->known[toReg] & ~dest : m->known[toReg] | dest;
        }
        break;
    default: {
        u32 one = 0, clean, known;

        s = add(m, 0);
        s->d = to;
        s->a = &VF(o->ufs);
        s->mask = dest;
        clean = m->known[o->ufs];
        switch (o->source) {
        case FT:
            s->b = &VF(o->uft);
            clean &= m->known[o->uft];
            break;
        case REG_I:
            s->b = &vu1State.i;
            one = FORM_ONE;
            break;
        case REG_Q:
            s->b = &vu1State.q;
            one = FORM_ONE;
            break;
        default:
            s->b = &vu1Vf[o->uft][o->source - FT_X];
            one = FORM_ONE;
            clean &= m->known[o->uft] & 8 >> (o->source - FT_X) ? 15 : 0;
            break;
        }
        known = o->upper == U_OPMULA || o->upper == U_OPMSUB ? 14 : dest;
        s->fn = s_Arithmetic[o->upper][one | (dest == 15 ? FORM_ALL : 0) | ((clean & known) == known ? 0 : FORM_CLEAN)];
        if (o->upper <= U_MSUB || o->upper == U_OPMULA || o->upper == U_OPMSUB) {
            s->back = (u16)(o->upper << 1 | one);             /* for the form that keeps the result */
            /* the flags are those of the fields in the instruction, also when only some are written */
            m->results[m->resultCount] = m->count - 1;
            m->keeps[m->resultCount++] = program->readsStatus != 0;
            under(&m->mac, m->now + 4);
            if (program->readsStatus) {
                add(m, addStatus);
                under(&m->status, m->now + 4);
            }
        }
        if (toReg) {
            m->known[toReg] |= dest;
        }
        break;
    }
    }
    if (!o->toAcc) {
        busy(m, o->ufd, o->udest);
    }
}

static void readsMac(Maker *m)
{
    u32 ago = notReady(&m->mac, m->now), n = m->readerCount++;

    m->readers[n].step = m->count - 1;
    if (ago < m->resultCount) {
        m->readers[n].result = m->resultCount - 1 - ago;
        m->readers[n].before = 0;
        m->keeps[m->readers[n].result] = 1;
    } else {
        m->readers[n].before = ago - m->resultCount + 1;
    }
}

/* from: a register whose value was saved because the upper instruction overwrites it, saved: where */
static void makeLower(Maker *m, const Op *o, u32 pc, u32 from, const F4 *saved, int dropLoad, int keepLate)
{
    static const StepFn branches[] = {
        [L_IBEQ] = beq, [L_IBNE] = bne, [L_IBLTZ] = bltz, [L_IBGTZ] = bgtz, [L_IBLEZ] = blez, [L_IBGEZ] = bgez,
    };
    Step *s;
    const float *fs = (const float *)(from && o->fs == from ? saved : &VF(o->fs));
    const float *ft = (const float *)(from && o->ft == from ? saved : &VF(o->ft));
    u32 is = o->fs & 15, it = o->ft & 15, id = o->fd & 15, dest = o->ldest, late = lateResult(o), known = 0, load = 0;

    if (late && keepLate) {
        s = add(m, keepVi);
        s->a = &vu1Vi[late];
    }
    switch (o->lower) {
    case L_LQ:
    case L_LQI:
    case L_LQD:
        if (o->lower == L_LQD) {
            s = add(m, addImm);
            s->d = viTo(is);
            s->a = &vu1Vi[is];
            s->imm = -1;
        }
        if (o->ft && dest && !dropLoad) {
            s = add(m, dest == 15 ? lq : lqMask);
            s->d = &VF(o->ft);
            s->a = &vu1Vi[is];
            s->mask = dest;
            s->imm = o->lower == L_LQ ? o->imm : 0;
            load = o->ft;
        }
        if (o->lower == L_LQI) {
            s = add(m, addImm);
            s->d = viTo(is);
            s->a = &vu1Vi[is];
            s->imm = 1;
        }
        break;
    case L_SQ:
    case L_SQI:
    case L_SQD:
        if (o->lower == L_SQD) {
            s = add(m, addImm);
            s->d = viTo(it);
            s->a = &vu1Vi[it];
            s->imm = -1;
        }
        s = add(m, dest == 15 ? sq : sqMask);
        s->a = fs;
        s->b = &vu1Vi[it];
        s->mask = dest;
        s->imm = o->lower == L_SQ ? o->imm : 0;
        if (o->lower == L_SQI) {
            s = add(m, addImm);
            s->d = viTo(it);
            s->a = &vu1Vi[it];
            s->imm = 1;
        }
        break;
    case L_ILW:
    case L_ILWR:
        s = add(m, ilw);
        s->d = viTo(it);
        s->a = &vu1Vi[is];
        s->mask = dest & X ? 0 : dest & Y ? 1 : dest & Z ? 2 : 3;
        s->imm = o->lower == L_ILW ? o->imm : 0;
        if (it) {
            m->vi[it] = m->now + 4;
        }
        break;
    case L_ISW:
    case L_ISWR:
        s = add(m, isw);
        s->a = &vu1Vi[is];
        s->b = &vu1Vi[it];
        s->mask = dest;
        s->imm = o->lower == L_ISW ? o->imm : 0;
        break;
    case L_IADDIU:
    case L_IADDI:
    case L_ISUBIU:
        s = add(m, addImm);
        s->d = viTo(it);
        s->a = &vu1Vi[is];
        s->imm = o->lower == L_ISUBIU ? -o->imm : o->imm;
        break;
    case L_IADD:
    case L_ISUB:
    case L_IAND:
    case L_IOR:
        s = add(m, o->lower == L_IADD ? iadd : o->lower == L_ISUB ? isub : o->lower == L_IAND ? iand : ior);
        s->d = viTo(id);
        s->a = &vu1Vi[is];
        s->b = &vu1Vi[it];
        break;
    case L_FCEQ:
    case L_FCAND:
    case L_FCOR:
    case L_FCGET:
        s = add(m, o->lower == L_FCEQ ? fceq : o->lower == L_FCAND ? fcand : o->lower == L_FCOR ? fcor : fcget);
        s->d = o->lower == L_FCGET ? viTo(it) : &vu1Vi[1];
        s->imm = o->imm;
        s->back = (u16)notReady(&m->clip, m->now);
        break;
    case L_FCSET:
        s = add(m, fcset);
        s->imm = o->imm;
        under(&m->clip, m->now + 4);
        break;
    case L_FSEQ:
    case L_FSAND:
    case L_FSOR:
        s = add(m, o->lower == L_FSEQ ? fseq : o->lower == L_FSAND ? fsand : fsor);
        s->d = viTo(it);
        s->imm = o->imm;
        s->back = (u16)notReady(&m->status, m->now);
        break;
    case L_FSSET:
        s = add(m, fsset);
        s->imm = o->imm;
        under(&m->status, m->now + 4);
        break;
    case L_FMEQ:
    case L_FMAND:
    case L_FMOR:
        s = add(m, o->lower == L_FMEQ ? fmeq : o->lower == L_FMAND ? fmand : fmor);
        s->d = viTo(it);
        s->a = &vu1Vi[is];
        readsMac(m);
        break;
    case L_BAL:
    case L_JALR:
        if (o->lower == L_JALR) {
            s = add(m, jump);
            s->a = &vu1Vi[is];
        }
        s = add(m, setVi);
        s->d = viTo(it);
        s->imm = (s32)(pc + 2);
        break;
    case L_JR:
        s = add(m, jump);
        s->a = &vu1Vi[is];
        break;
    case L_IBEQ:
    case L_IBNE:
    case L_IBLTZ:
    case L_IBGTZ:
    case L_IBLEZ:
    case L_IBGEZ:
        s = add(m, branches[o->lower]);
        s->a = is && is == m->lateVi ? &s_Fast.oldVi : &vu1Vi[is];
        s->b = it && it == m->lateVi ? &s_Fast.oldVi : &vu1Vi[it];
        break;
    case L_MOVE:
    case L_MR32:
        if (o->ft && !dropLoad) {
            s = add(m, o->lower == L_MR32 ? mr32 : dest == 15 ? copy : move);
            s->d = &VF(o->ft);
            s->a = fs;
            s->mask = dest;
            load = o->ft;
        }
        break;
    case L_DIV:
    case L_SQRT:
    case L_RSQRT:
        s = add(m, o->lower == L_DIV ? divide : o->lower == L_SQRT ? root : divideRoot);
        s->a = fs + o->fsf;
        s->b = ft + o->ftf;
        m->q = m->now + (o->lower == L_RSQRT ? 13 : 7);
        m->qWaits = 1;
        break;
    case L_EFU:
        s = add(m, efu);
        s->a = fs;
        s->b = fs + o->fsf;
        s->imm = o->efu;
        m->p = m->now + (s32)vu1ElementaryCycles(o->efu);
        m->pWaits = 1;
        break;
    case L_MTIR:
        s = add(m, copyVi);
        s->d = viTo(it);
        s->a = fs + o->fsf;
        break;
    case L_XTOP:
    case L_XITOP:
        s = add(m, copyVi);
        s->d = viTo(it);
        s->a = o->lower == L_XTOP ? &vu1State.top : &vu1State.itop;
        break;
    case L_MFIR:
    case L_MFP:
    case L_RNEXT:
    case L_RGET:
        if (o->lower == L_RNEXT) {
            add(m, rnext);
        }
        if (o->ft && !dropLoad) {
            s = add(m, o->lower == L_MFIR ? mfir : spread);
            s->d = &VF(o->ft);
            s->a = o->lower == L_MFIR ? (const void *)&vu1Vi[is] : o->lower == L_MFP ? (const void *)&vu1State.p : &vu1State.r;
            s->mask = dest;
            load = o->ft;
            known = o->lower == L_MFIR ? 0 : dest;
        }
        break;
    case L_RINIT:
    case L_RXOR:
        s = add(m, o->lower == L_RINIT ? rinit : rxor);
        s->a = fs + o->fsf;
        break;
    case L_XGKICK:
        s = add(m, xgkick);
        s->a = &vu1Vi[is];
        break;
    }
    if (load) {
        m->known[load] = (m->known[load] & ~dest) | known;
        busy(m, load, dest);
    }
    m->lateVi = late;
}

static int readsVf(const Op *o, u32 reg, int lower)
{
    const u32 i = lower ? 2 : 0;

    return (o->reads[i].reg == reg && o->reads[i].fields) || (o->reads[i + 1].reg == reg && o->reads[i + 1].fields);
}

static u8 left(s32 cycle, s32 now)
{
    return (u8)(cycle > now ? cycle - now : 0);
}

static void saveUnder(u8 *out, const struct Under *u, s32 now)
{
    u32 i;

    for (i = 0; i < u->count && i < PENDING; i++) {
        out[i] = left(u->ready[i], now);
    }
}

static void loadUnder(struct Under *u, const u8 *in)
{
    u32 i;

    u->count = 0;
    for (i = 0; i < PENDING && in[i]; i++) {
        u->ready[u->count++] = in[i];
    }
}

/* MAC flags are only kept where somebody can read them: results with a reader in this block, and the last ones */
static void finishFlags(Maker *m)
{
    u32 i, j;

    for (i = 0; i < m->resultCount; i++) {
        Step *s = &m->steps[m->results[i]];

        if (i + WATCHED >= m->resultCount) {
            m->keeps[i] = 1;
        }
        if (m->keeps[i]) {
            s->fn = s_Arithmetic[s->back >> 1][FORM_KEEP | (s->back & 1)];
        }
    }
    for (i = 0; i < m->readerCount; i++) {
        u32 back = m->readers[i].before ? m->readers[i].before - 1 : 0;

        for (j = m->readers[i].before ? 0 : m->readers[i].result + 1; j < m->resultCount; j++) {
            back += m->keeps[j] && m->results[j] < m->readers[i].step;
        }
        m->steps[m->readers[i].step].back = (u16)back;
    }
}

static Block *makeBlock(u32 first, const Pipeline *before)
{
    static Maker maker;
    Maker *m = &maker;
    Program *program = s_Program;
    Block *b;
    u32 i, k, pc = first, pairs = 0, branch = 0, ending = 0, stop = 0, target = 0, conditional = 0;

    memset(m, 0, sizeof(*m));
    m->known[0] = m->known[32] = 15;
    for (i = 0; i < 32; i++) {
        for (k = 0; k < 4; k++) {
            m->vf[i][k] = before->vf[i][k];
        }
    }
    for (i = 0; i < 16; i++) {
        m->vi[i] = before->vi[i];
    }
    m->q = before->q;
    m->p = before->p;
    m->qWaits = before->qWaits;
    m->pWaits = before->pWaits;
    m->lateVi = before->lateVi;
    loadUnder(&m->mac, before->mac);
    loadUnder(&m->clip, before->clip);
    loadUnder(&m->status, before->status);

    while (!stop) {
        const Op *o = vu1Decode(pc);
        s32 start = m->now;
        u32 upperTo = o->upper == U_NOP || o->upper == U_CLIP || o->toAcc ? 0 : o->ufd, lowerTo = vfResult(o), drop, keepLate, wasBranch = branch;

        for (i = 0; i < 4; i++) {
            for (k = 0; k < 4; k++) {
                if (o->reads[i].fields & 8 >> k) {
                    waitUntil(m, m->vf[o->reads[i].reg][k]);
                }
            }
        }
        waitUntil(m, m->vi[o->readsVi[0]]);
        waitUntil(m, m->vi[o->readsVi[1]]);
        if (o->waitsQ) {
            waitUntil(m, m->q);
        }
        if (o->waitsP) {
            waitUntil(m, m->p);
        }
        if (m->now != start) {
            m->lateVi = 0;
        }
        if (m->qWaits && m->q <= m->now) {
            add(m, changeQ);
            m->qWaits = 0;
        }
        if (m->pWaits && m->p <= m->now) {
            add(m, changeP);
            m->pWaits = 0;
        }
        /* a branch after this pair may need the old value of an integer register */
        keepLate = branch || ending || pairs + 1 >= MAX_PAIRS;
        if (!keepLate && lateResult(o)) {
            const Op *next = vu1Decode((pc + 1) & (PROGRAM_SIZE - 1));

            keepLate = next->lower >= L_IBEQ && next->lower <= L_IBGEZ &&
                       (next->readsVi[0] == lateResult(o) || next->readsVi[1] == lateResult(o));
        }
        /* Both read the registers as they were; if both write the same one, the upper one wins. */
        drop = upperTo && upperTo == lowerTo;
        if (drop || !upperTo || !readsVf(o, upperTo, 1)) {
            if (drop && readsVf(o, upperTo, 1)) {
                makeLower(m, o, pc, 0, 0, 1, (int)keepLate);
                makeUpper(m, o, program);
            } else {
                makeUpper(m, o, program);
                makeLower(m, o, pc, 0, 0, (int)drop, (int)keepLate);
            }
        } else if (!lowerTo || !readsVf(o, lowerTo, 0)) {
            makeLower(m, o, pc, 0, 0, 0, (int)keepLate);
            makeUpper(m, o, program);
        } else {      /* each overwrites what the other one reads */
            Step *s = add(m, copy);

            s->d = &s_Scratch[0];
            s->a = &VF(upperTo);
            makeUpper(m, o, program);
            makeLower(m, o, pc, upperTo, &s_Scratch[0], 0, (int)keepLate);
        }
        if (o->hasI) {
            float value;
            Step *s = add(m, setI);

            memcpy(&value, &vu1Code[pc * 2], 4);
            value = finite1(value);
            memcpy(&s->imm, &value, 4);
        }
        m->now++;
        pairs++;
        if (isBranch(o->lower)) {
            if (branch) {
                FFX_STUB("VU1 branch right after a branch", "the second one is ignored");
            } else {
                branch = 1;
                conditional = o->lower >= L_IBEQ;
                target = o->lower == L_JR || o->lower == L_JALR ? NO_PC : (pc + 1 + (u32)o->imm) & (PROGRAM_SIZE - 1);
            }
        }
        pc = (pc + 1) & (PROGRAM_SIZE - 1);
        if (ending) {
            stop = 2;
        } else if (wasBranch || (pairs >= MAX_PAIRS && !branch && !o->end)) {
            stop = 1;
        }
        if (o->end && !(stop == 1)) {
            ending = 1;
        } else if (o->end) {
            FFX_STUB("VU1 E bit after a branch", "the program goes on for one more block");
        }
    }
    finishFlags(m);

    b = calloc(1, sizeof(*b) + (m->count + 1) * sizeof(Step));
    if (!b) {
        ffxFatal("out of memory");
    }
    b->pc = first;
    b->pairs = pairs;
    b->before = *before;
    memcpy(b->steps, m->steps, m->count * sizeof(Step));
    b->steps[m->count].d = b;
    if (branch && (stop == 2 || conditional || target == NO_PC)) {
        b->steps[m->count].imm = 1;
        b->nextPc[0] = pc;
        b->nextPc[1] = target;
        b->steps[m->count].fn = stop == 2 ? end : leaveBranch;
        if (!conditional && target != NO_PC) {      /* B with an end after it */
            b->steps[m->count].imm = 0;
            b->nextPc[0] = target;
        }
    } else {
        b->nextPc[0] = b->nextPc[1] = branch ? target : pc;
        b->steps[m->count].fn = stop == 2 ? end : leaveBranch;
        if (stop != 2 && !branch) {
            b->steps[m->count].fn = leave;
        }
    }
    for (i = 0; i < 32; i++) {
        for (k = 0; k < 4; k++) {
            b->after.vf[i][k] = left(m->vf[i][k], m->now);
        }
    }
    for (i = 0; i < 16; i++) {
        b->after.vi[i] = left(m->vi[i], m->now);
    }
    b->after.q = left(m->q, m->now);
    b->after.p = left(m->p, m->now);
    b->after.qWaits = (u8)m->qWaits;
    b->after.pWaits = (u8)m->pWaits;
    b->after.lateVi = (u8)m->lateVi;
    saveUnder(b->after.mac, &m->mac, m->now);
    saveUnder(b->after.clip, &m->clip, m->now);
    saveUnder(b->after.status, &m->status, m->now);
    return b;
}

static Block *findBlock(u32 pc, const Pipeline *before)
{
    const u8 *p = (const u8 *)before;
    u64 h = pc * 0x9E3779B97F4A7C15ull;
    u32 i;
    Block **at, *b;

    for (i = 0; i < sizeof(*before); i++) {
        h = (h ^ p[i]) * 0x100000001B3ull;
    }
    at = &s_Program->blocks[(h >> 20) % HASHES];
    for (b = *at; b; b = b->sameHash) {
        if (b->pc == pc && !memcmp(&b->before, before, sizeof(*before))) {
            return b;
        }
    }
    b = makeBlock(pc, before);
    b->sameHash = *at;
    *at = b;
    return b;
}

/* ---- contents of the program memory ---- */

void vu1BlocksChanged(void)
{
    s_Program = 0;
}

static void freeProgram(Program *p)
{
    u32 i;

    for (i = 0; i < HASHES; i++) {
        Block *b = p->blocks[i], *next;

        for (; b; b = next) {
            next = b->sameHash;
            free(b);
        }
    }
    free(p->code);
    free(p);
}

static void findProgram(void)
{
    u64 h = 0xCBF29CE484222325ull, w;
    u32 i, oldest = 0;
    Program *p;

    for (i = 0; i < PROGRAM_SIZE; i++) {
        memcpy(&w, &vu1Code[i * 2], 8);
        h = (h ^ w) * 0x9E3779B97F4A7C15ull;
        h ^= h >> 29;
    }
    for (i = 0; i < PROGRAMS && s_Programs[i]; i++) {
        p = s_Programs[i];
        if (p->hash == h && !memcmp(p->code, vu1Code, sizeof(vu1Code))) {
            p->used = ++s_Clock;
            s_Program = p;
            return;
        }
        if (p->used < s_Programs[oldest]->used) {
            oldest = i;
        }
    }
    if (i == PROGRAMS) {
        i = oldest;
        freeProgram(s_Programs[i]);
    }
    p = calloc(1, sizeof(*p));
    if (!p || !(p->code = malloc(sizeof(vu1Code)))) {
        ffxFatal("out of memory");
    }
    memcpy(p->code, vu1Code, sizeof(vu1Code));
    p->hash = h;
    p->used = ++s_Clock;
    p->readsStatus = (u32)vu1ReadsStatus();
    s_Programs[i] = s_Program = p;
}

u32 vu1RunBlocks(void)
{
    static const Pipeline empty;
    Fast *f = &s_Fast;
    const Step *s;

    if (!s_Program) {
        findProgram();
    }
    f->count = 0;
    f->taken = 0;
    /* everything of the last program is ready */
    f->clips[f->clipAt] = vu1State.clip;
    f->statuses[f->statusAt] = vu1State.status;
    f->mode = setMode();
    s = findBlock(vu1State.pc, &empty)->steps;
#ifdef TAIL_CALLS
    s->fn(s, f);
#else
    while (s) {
        s = s->fn(s, f);
    }
#endif
    restoreMode(f->mode);
    return f->count;
}
