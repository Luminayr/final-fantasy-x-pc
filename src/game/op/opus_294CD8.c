/* tu_315 0x294cd8-0x2967e8: medium; ~opus (config/tu_map.tsv) */
/* Module guess: event-script VM / field-event runtime (no __FILE__ string found for this range). */
#include "common.h"
#include "ffx/opus_operand.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"
#include "op_vu0.h"

#include "vu0.h"

extern float g_OpCameraMatrix[];
extern float g_OpScreenMatrix[];

/* 4x4 matrix copy; the original is an asm block with scratch registers $2..$5 */
#define O4_M_COPY(d_, doff, s_, soff) \
    { \
        MMI_ASM_LQ(2, soff + 0x00, s_); \
        MMI_ASM_LQ(3, soff + 0x10, s_); \
        MMI_ASM_LQ(4, soff + 0x20, s_); \
        MMI_ASM_LQ(5, soff + 0x30, s_); \
        MMI_ASM_SQ(2, doff + 0x00, d_); \
        MMI_ASM_SQ(3, doff + 0x10, d_); \
        MMI_ASM_SQ(4, doff + 0x20, d_); \
        MMI_ASM_SQ(5, doff + 0x30, d_); \
    }

/* DEBT(FAKE): the original tests the sign of the cached `flag` byte with a fresh shift at every use and does not hoist
 * any loop-invariant value; here the loops are written with gotos (no loop notes: no hoisting, no label alignment) and
 * `flag` passes through an empty asm statement at the head of the slot loop so that the shift is not shared between the
 * tests. The copy macro is a plain block for the same reason (a `do { } while (0)` leaves a loop note that aligns the
 * next label). */
void opu_main_host(int id_, int chr_)
{
    u16 id = id_;
    u8 chr = chr_;
    uptr r2_2_1;
    ScriptThread *th = op_spr_alloc(OPUS_THREAD_SIZE);
    OpusPool *res;

    ScriptSub *sub;

    u16 *pc;
    s16 *seq;
    s32 flag, word;
    s32 idx;

    u8 *cnt;
    s32 n;
    s32 n0;
    s32 c;

    {

        u8 *s;
        u8 *d;
        EePtr *slot;
        D_0054D5E0 = th;
        r2_2_1 = (uptr)D_0054D5E8;
        slot = &((EePtr *)r2_2_1)[id];
        s = (u8 *)g_OpCameraMatrix;

        res = EE_GET(OpusPool *, *slot);
        d = (u8 *)th->localMatrix;
        O4_M_COPY(d, 0, s, 0);
    }
    {
        u8 *s = (u8 *)g_OpScreenMatrix;
        u8 *d = (u8 *)th->m2C0;
        O4_M_COPY(d, 0, s, 0);
    }
    th->pool = *res;
    {

        u8 *z = &th->yieldTicks;
        MMI_SQ_ZERO(0, z);
    }
    th->listIndex = chr;
    {
        th->activeList = th->pool.slots.lists[chr];
    }
    if (MsBattleChrStart()) {
        th->inBattle = 1;
    }
    if (Sg_GetCurExecFrames() == 0 || (g_OpRuntimeState.pauseMasks[0] & g_OpRuntimeState.pauseMasks[1])) {
        th->updatesPaused = 1;
        th->skipFirstPass = -1;
    } else {
        th->updatesPaused = 0;
    }
    seq = EE_GET(s16 *, th->activeList);
    flag = th->secondPass;
loop:
    idx = seq[th->listCursor];
    if (idx == -1) {
        if ((s8)flag != 0) {
            goto done; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        th->secondPass = idx;
        flag = -1;
        th->listCursor = 0;
        goto loop; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    sub = &EE_GET(ScriptSub *, th->pool.slots.subs)[idx];
    th->slotIndex = idx;
    th->taskIndex = 0;
    th->sub = EE_PUT(sub);
inner:
    if (th->skipFirstPass != 0 && (s8)flag == 0) {
        goto vu; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    n = (u16)th->taskIndex;

    word = sub->tasks.tagged[(s16)n];
    if (word != 0) {
        n0 = n;
        /* DEBT(FAKE): the task index copy stays a plain copy (not a shared shifted value) */
        if ((s8)flag == 0) {
            if (word <= 0) {
                goto skip; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            if (th->updatesPaused != 0) {
                goto skip; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            pc = EE_GET(u16 *, word);
            goto run; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        if (word >= 0) {
            goto skip; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        pc = EE_GET(u16 *, word & ~OPUS_PC_SECOND_PASS);
        goto run; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
skip:
    n++;
    th->taskIndex = n;
    if ((s16)n < OPUS_TASK_COUNT) {
        goto inner; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    if ((s8)flag != 0) {
        goto next; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
vu:
    {

        u8 *a3;

        u8 *pb;
        u32 b;

        u32 c;
        u32 t;
        u32 i;

        a3 = (u8 *)sub->params[0].xyz;
        pb = &sub->flags.mode;

        b = *pb;
        r2_2_1 = 0x3D800000;
        OPUS_MOTION_LOAD_POSITION(a3);
        b &= OPUS_SKIP_INTEGRATION;
        OPUS_MOTION_SET_SCALE(r2_2_1);
        if (b == 0) {
            t = (u16)th->updatesPaused;
            OPUS_MOTION_LOAD_VELOCITY(a3);
            if (t == 0) {
                OPUS_MOTION_INTEGRATE(a3);
            }
        }

        c = sub->flags.mode;
        c &= OPUS_SKIP_POSITION_UPDATE;
        if (c == 0) {
            OPUS_MOTION_STORE_POS(a3);
            c = sub->updateSelector;

            i = c;
            if (c != 0) {
                OpusUpdateHandler *tab = jtbl_00373518;
                OpusUpdateHandler *entry;

                i *= sizeof(*tab);
                /* DEBT(CAST): direct indexing reverses the address operands and changes the call register. */
                entry = (OpusUpdateHandler *)(i + (uptr)tab);

                {
                    ScriptThread *a0 = th;
                    (*entry)(a0, pc);
                }
                flag = th->secondPass;
            }
        }
    }
next:
    th->listCursor = (u16)th->listCursor + 1;
    seq = EE_GET(s16 *, th->activeList);
    goto loop; /* DEBT(GOTO): preserve ee-gcc CFG */
run:
    cnt = sub->waitTicks;
    {
        u8 *p = cnt + (s16)n0;
        c = *p;
        if (c != 0) {
            s32 m = c - 1;
            *p = m;
            flag = th->secondPass;
            n = (u16)th->taskIndex;
            goto skip; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
    }
op_loop:
    {
        s16 op = *pc;
        th->flags = op;
        if (op & 0x100) {
            pc = EE_GET(OpusCommandHandler, EE_GET(u32 *, EE_GET(OpusCallbacks *, res->callbacks)->commands)[op & 0xFF])(th, pc);
        } else {
            pc = g_OpusCommandHandlerTable[op & 0xFF](th, pc);
        }
        if (th->yieldTicks == 0) {
            goto op_loop; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
    }
    {
        s32 i = th->taskIndex;
        s32 v;
        c = th->yieldTicks;
        r2_2_1 = (uptr)(cnt + i);

        v = *(u8 *)r2_2_1;
        c--;
        v += c;
        *(u8 *)r2_2_1 = v;
    }
    th->yieldTicks = 0;
    word = EE_PUT(pc);
    if (word != 0 && (s8)th->secondPass != 0) {
        word |= OPUS_PC_SECOND_PASS;
    }
    n = (u16)th->taskIndex;

    sub->tasks.tagged[(s16)n] = word;
    flag = th->secondPass;
    goto skip; /* DEBT(GOTO): preserve ee-gcc CFG */
done:
    *res = th->pool;
    D_0054D5E0 = 0;
    op_spr_free(OPUS_THREAD_SIZE);
}

u16 *opu_end(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    OpEffectStatus *e;

    if (th->taskIndex == 0) {
        OPUS_TASKS_CLEAR(sub->tasks);
        e = &owu_eff_status[sub->effectIndex];
        if (EE_GET(ScriptSub *, e->sub) == sub && (e->key & 0xF0000000) == 0x40000000) {
            th->yieldTicks = 0x78;
            return pc;
        }
        opus_prog_off(&th->pool, th->slotIndex);
        opus_draw_off(&th->pool.slots, th->slotIndex);
        if (g_OpDebugMode) {
            func_2069EB8(th->slotIndex);
        }
        th->listCursor--;
    }
    th->yieldTicks = 1;
    return 0;
}

u16 *opu_et_end(ScriptThread *th, u16 *pc)
{
    OpEffectStatus *e = &owu_eff_status[EE_GET(ScriptSub *, th->sub)->effectIndex];
    int key = e->key;
    int type;

    if (key >= 0 && e->terminationSent == 0) {
        type = key & 0xF0000000;
        if (type == 0) {
            e->terminationSent = 1;
            DebugPrintf(g_OpuEtEndEffectTerminateFmt, key);
            MsEffectTerminate(key);
        } else {
            if (type == 0x40000000) {
                DebugPrintf(g_OpuEtEndBindTerminateFmt, key);
            }
            if (type == 0x50000000) {
                DebugPrintf(g_OpuEtEndBind2TerminateFmt, key);
            }
            if (type == 0x30000000) {
                DebugPrintf(g_OpuEtEndWeaponTerminateFmt, key);
            }
        }
    }
    if (((s16)th->flags & 0xF000) != 0) {
        return pc + 2;
    }
    opus_free_eff_status(key);
    return opu_end(th, pc);
}

u16 *opu_end_no(ScriptThread *th, u16 *pc)
{
    OpusPool *o = &th->pool;

    if (opus_no_get(o, EE_GET(ScriptSub *, th->sub), (s16)pc[1]) == EE_GET(ScriptSub *, o->slots.subs)) {
        return opu_end(th, pc);
    }
    th->yieldTicks = 1;
    return pc;
}

u16 *opu_wait(ScriptThread *th, u16 *pc) {
    th->yieldTicks = th->flags >> 9;
    return pc + 1;
}

u16 *opu_wait_cond(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);

    switch ((s16)th->flags & 0xF000) {
    case 0:
        th->yieldTicks = op_irandom_p((s16)pc[1]);
        pc += 2;
        break;
    case 0x1000:
        th->yieldTicks = (s16)pc[1] * opus_en_index(sub);
        pc += 2;
        break;
    case 0x2000:
        th->yieldTicks = *OPUS_FLOAT_AT(sub, (s16)pc[1]);
        pc += 2;
        break;
    case 0x3000:
        if (opus_get_chr_status_index_by_chrno((s16)pc[1]) < 0) {
            th->yieldTicks = 1;
        } else {
            pc += 2;
        }
        break;
    case 0x8000:
        if (opus_no_get(&th->pool, sub, (s16)pc[1]) == EE_GET(ScriptSub *, th->pool.slots.subs)) {
            pc += 2;
        } else {
            th->yieldTicks = 1;
        }
        break;
    case 0x9000:
        if (g_OpEventEffect) {
            pc += 1;
        } else {
            th->yieldTicks = 1;
        }
        break;
    }
    return pc;
}

u16 *opu_float_move(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *tgt;
    u16 flags = th->flags;
    u32 raw;
    sptr op1;
    s16 op2;
    u32 hi;
    float *source;
    float temp;
    float v;

    if (flags & 0x400) {
        tgt = opus_no_get(&th->pool, sub, (s16)pc[1]);
        pc += 1;
        flags = th->flags;
    } else {
        tgt = sub;
    }
    op1 = pc[1];
    raw = (u32)op1 << 16;
    op1 = (s32)raw >> 16;
    op2 = pc[2];
    switch (flags & 0xF000) {
    case 0x0000: {
        temp = (float)op2;
        source = OPUS_FLOAT_AT(tgt, op1);
        pc += 3;
        *source = temp;
        break;
    }
    case 0x1000: {
        hi = raw >> 24;
        source = OPUS_FLOAT_AT(tgt, hi);
        op1 = (sptr)OPUS_FLOAT_AT(tgt, op1 & 0xFF);
        v = *source;
        pc += 2;
        goto storeValue; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    case 0x2000: {
        float *p1;
        float tmp0;
        hi = raw >> 24;
        source = OPUS_FLOAT_AT(tgt, hi);
        p1 = OPUS_FLOAT_AT(tgt, op1 & 0xFF);
        tmp0 = *source;
        pc += 2;
        temp = *p1;
        *p1 = tmp0;
        *source = temp;
        break;
    }
    case 0x3000: {
        hi = raw >> 24;
        source = OPUS_FLOAT_AT(tgt, hi);
        op1 &= 0xFF;
        op1 = (sptr)OPUS_FLOAT_AT(sub, op1);
        v = *source;
        pc += 2;
        goto storeValue; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
    case 0x4000: {
        float *src;
        op1 &= 0xFF;
        hi = raw >> 24;
        src = OPUS_FLOAT_AT(sub, op1);
        pc += 2;
        v = *src;
        op1 = (sptr)OPUS_FLOAT_AT(tgt, hi);
        goto storeValue; /* DEBT(GOTO): structured if/loop likely original */
    }
    case 0x5000: {
        float *src;
        op1 &= 0xFF;
        pc += 2;
        src = OPUS_FLOAT_AT(sub, op1);
        v = *src;
        op1 = (sptr)OPUS_FLOAT_AT(tgt, op1);
        v = -v;
    }
    storeValue:
        *(float *)op1 = v;
        break;
    }
    if (flags & 0x200) {
        jtbl_00373518[tgt->updateSelector](th, pc);
    }
    return pc;
}

u16 *opu_gw(ScriptThread *th, u16 *pc)
{
    u16 flags = th->flags;
    int dst_off;
    ScriptSub *src;
    ScriptSub *dst;
    float a;
    float b;
    float *dp;

    if (flags & 0x400) {
        src = opus_no_get(&th->pool, EE_GET(ScriptSub *, th->sub), (s16)pc[1]);
        flags = th->flags;
        if ((flags & 0xFF) == 0xA9) {
            dst = src;
        } else {
            dst = EE_GET(ScriptSub *, th->sub);
        }
        pc += 1;
    } else {
        dst = EE_GET(ScriptSub *, th->sub);
        src = dst;
    }
    if (flags & 0x800) {
        u8 *bp = (u8 *)pc;
        u8 o1 = bp[3];
        u8 o2 = bp[4];
        float *p0;
        float *p1;
        dst_off = bp[2];
        p0 = OPUS_FLOAT_AT(dst, o1);
        p1 = OPUS_FLOAT_AT(src, o2);
        a = *p0;
        b = *p1;
    } else {
        u8 *bp = (u8 *)pc;
        sptr imm = (s16)pc[1];
        int o5 = bp[5];
        b = (float)imm;
        dst_off = bp[4];
        imm = (sptr)OPUS_FLOAT_AT(src, o5);
        a = *(float *)imm;
    }
    dp = OPUS_FLOAT_AT(dst, dst_off);
    switch (flags & 0xF000) {
    case 0x0000:
        *dp = a + b;
        break;
    case 0x1000:
        *dp = a - b;
        break;
    case 0x2000:
        *dp = a * b;
        break;
    case 0x3000:
        if (b == 0.0f) {
            *dp = 0.0f;
        } else {
            *dp = a / b;
        }
        break;
    }
    pc += 3;
    if (flags & 0x200) {
        jtbl_00373518[dst->updateSelector](th, pc);
    }
    return pc;
}

u16 *opu_float_cmp(ScriptThread *th, u16 *instruction)
{
    u8 *pc = (u8 *)instruction;
    u8 *p = pc;
    u16 flags = th->flags;
    u8 *orig_pc = p;
    ScriptSub *sub;
    s32 step;
    float a;
    float b;

    if (flags & 0x400) {
        s32 no;
        void *_a0;
        no = *(s16 *)(p + 4);
        _a0 = &th->pool;
        sub = opus_no_get(_a0, EE_GET(ScriptSub *, th->sub), no);
        p += 2;
        flags = th->flags;
    } else {
        sub = EE_GET(ScriptSub *, th->sub);
    }
    if (flags & 0x800) {
        step = 6;
        a = *OPUS_FLOAT_AT(sub, p[4]);
        b = *OPUS_FLOAT_AT(sub, p[5]);
    } else {
        step = 8;
        b = (float)*(s16 *)(p + 6);
        a = *OPUS_FLOAT_AT(sub, *(u16 *)(p + 4));
    }
    switch (flags & 0xF000) {
    case 0x0000: {
        u8 *ret;
        MIPS_SET_ISA3();
        if (a != b) {
            break;
        }
        ret = p + step;
        MIPS_SET_ISA4();
        return (u16 *)ret;
    }
    case 0x1000:
        if (a == b) {
            break;
        }
        return (u16 *)(p + step);
    case 0x2000:
        MIPS_SET_ISA3();
        if (a <= b) {
            break;
        }
        MIPS_SET_ISA4();
        return (u16 *)(p + step);
    case 0x3000:
        if (a < b) {
            break;
        }
        return (u16 *)(p + step);
    case 0x4000:
        MIPS_SET_ISA3();
        if (a >= b) {
            break;
        }
        MIPS_SET_ISA4();
        return (u16 *)(p + step);
    case 0x5000:
        MIPS_SET_ISA3();
        if (!(a > b)) {
            return (u16 *)(p + step);
        }
        MIPS_SET_ISA4();
        break;
    }
    {
        u32 f400 = flags & 0x400;
        if (flags & 0x200) {
            th->yieldTicks = 1;
            if (f400) {
                return (u16 *)(p - 2);
            }
            return (u16 *)p;
        }
    }
    return (u16 *)(orig_pc + *(s16 *)(orig_pc + 2));
}

int MsGetDamageInfo(int a, int b, int *x, int *y, int *z);

u16 *opu_gw_etc(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    s32 op = (s16)th->flags & 0xF000;
    OpEffectStatus *es = &owu_eff_status[sub->effectIndex];
    s32 off = ((u8 *)pc)[2];
    float *dp = OPUS_FLOAT_AT(sub, off);
    s32 val;

    switch (op) {
    case 0x0000: {
        off = es->targetCount;
        pc += 2;
        *dp = (float)off;
        break;
    }
    case 0x1000: {
        float s = 0.00390625f;
        float v = (float)(s16)pc[2];
        pc += 3;
        *dp += op_random(v * s);
        break;
    }
    case 0x2000:
        val = MsGetDamageInfo(es->key, sub->characterId, 0, 0, 0);
        pc += 2;
        goto set_int; /* DEBT(GOTO): preserve ee-gcc CFG */
    case 0x3000: {
        u8 *tbl = (u8 *)pc + (s16)pc[2];
        s16 n = *(s16 *)tbl;
        s16 r = op_irandom_p(n);
        if (r >= n) {
            r = n - 1;
        }
        pc += 3;
        tbl += (r + 1) * 2;
        val = *(s16 *)tbl;
    set_int:
        *dp = (float)val;
        break;
    }
    case 0x4000: {
        s32 lo_i = (s16)pc[2];
        float cur = *dp;
        float lo = (float)lo_i;
        s32 hi_i;
        float hi;
        hi_i = (s16)pc[3];
        hi = (float)hi_i;
        MIPS_SET_ISA3();
        if (cur < lo) {
            cur = lo;
        }
        if (cur > hi) {
            cur = hi;
        }
        MIPS_SET_ISA4();
        *dp = cur;
        pc += 4;
        break;
    }
    }
    return pc;
}

void opus_osu_init_group(u16 i, u16 n) {
    u_long128 *p = (u_long128 *)EE_GET(ScriptSub *, EE_GET(OpusPool *, D_0054D5E8[i])->slots.subs);
    int cnt = n;

    for (; cnt != 0; cnt--) {
        *p = 0;
        p += sizeof(ScriptSub) / sizeof(*p);
    }
}


void opus_osu_init(ScriptSub *b) {
    func_002EF0D0(b, 0, sizeof(*b));
    b->data.draw.color.word = 0x80808080;
}

/* DEBT(CAST): copy each vector and its fourth component with a single quadword load and store. */
void opus_osu_copy(OpusPool *p, ScriptSub *b, ScriptSub *parent)
{
    OPUS_PARAM_QUAD(b->params[0]) = OPUS_PARAM_QUAD(parent->params[0]);
    b->parentIndex = (u32)((u8 *)parent - (u8 *)EE_GET(ScriptSub *, p->slots.subs)) / sizeof(*parent);
    OPUS_PARAM_QUAD(b->params[1]) = OPUS_PARAM_QUAD(parent->params[1]);
    *(u_long128 *)b->pos = *(u_long128 *)parent->pos;
    b->resourceIndex = parent->resourceIndex;
    b->effectIndex = parent->effectIndex;
    b->characterId = parent->characterId;
    b->updateSelector = parent->updateSelector;
    b->flags.drawOffMask = parent->flags.drawOffMask;
}

void opus_copy_1k_save(u_long128 *a, u_long128 *b)
{
    int n = 63;

    do {
        *b++ = *a++;
    } while (--n >= 0);
}

void opus_copy_1k_restore(u_long128 *a, u_long128 *b)
{
    int n = 63;

    do {
        *a++ = *b++;
    } while (--n >= 0);
}

int opus_prog_on(OpusPool *pool, int key)
{
    OpusPool *o = pool;
    u16 max = o->slots.count - 1;
    s16 *list = EE_GET(s16 *, o->slots.lists[key]);
    s16 i;
    s16 j;

    for (i = 0; i < max; i++) {
        if (list[i] < 0) {
            goto found_slot; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
    }
    return -1;
found_slot:
    for (j = 0; j < max; j++) {
        if (opusSlotAt(o, j)->tasks.tagged[0] == 0) {
            goto found_blk; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
    }
    return -1;
found_blk:
    list[i] = j;
    o->cur_used++;
    if (o->slots.max_used < o->cur_used) {
        o->slots.max_used = o->cur_used;
    }
    return j;
}

int opus_prog_on_id(OpusPool *pool, s16 id, int key)
{
    OpusPool *o = pool;
    u16 max = o->slots.count - 1;
    s16 *list = EE_GET(s16 *, o->slots.lists[key]);
    s16 *p;
    s16 i;
    s16 j;

    for (i = 0; i < max; i++) {
        /* DEBT(FAKE): this value is never read (p is set again at found_slot). It gives the element address a
           second use inside the loop; with it the compiler walks one pointer and copies it at the top of the
           loop, as the original does. Without it the loop gets two walking pointers. */
        p = &list[i];
        if (list[i] < 0) {
            goto found_slot; /* DEBT(GOTO): the structured forms tried put the tail inside the loop */
        }
    }
    return -1;
found_slot:
    p = &list[i];
    *p = id;
    o->cur_used++;
    if (o->slots.max_used < o->cur_used) {
        o->slots.max_used = o->cur_used;
    }
    /* DEBT(FAKE): j is never assigned. On this path the original returns whatever $t2 happens to hold, so the
       result has no defined value. Returning an unassigned local reproduces that code, but in C it is undefined
       behaviour: it matches the bytes, it does not define a result, and a native build must not rely on it. */
    HOST_ONLY(j = i;)
    return j;
}

/* Load the work pointer before testing which release path owns it. */
static inline void *slotWorkPointer(ScriptSub *sub)
{
    EE_PTR(void) *ptr = &sub->work.ptr;
    return EE_GET(void *, *ptr);
}

void opus_prog_off(OpusPool *pool, s16 id)
{
    OpusPool *o;
    s16 *p;
    int v;

    if (D_0054D5E0 != 0) {
        o = &D_0054D5E0->pool;
    } else {
        o = pool;
    }
    p = EE_GET(s16 *, o->slots.lists[1]);
    while ((v = *p) >= 0) {
        if (v == id) {
            goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        p++;
    }
    p = EE_GET(s16 *, o->slots.lists[0]);
    while ((v = *p) >= 0) {
        if (v == id) {
            goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        p++;
    }
    p = EE_GET(s16 *, o->slots.lists[2]);
    while ((v = *p) >= 0) {
        if (v == id) {
            goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        p++;
    }
    return;
found:
    {
        ScriptSub *sub;
        while ((v = p[1]) >= 0) {
            *p = v;
            p++;
        }
        *p = -1;
        sub = &EE_GET(ScriptSub *, o->slots.subs)[id];
        {
            OPUS_TASKS_CLEAR(sub->tasks);
        }
        if (slotWorkPointer(sub) != 0) {
            if (sub->drawSelector != 3) {
                op_free(EE_GET(void *, o->heap), EE_GET(void *, sub->work.ptr));
                sub->work.ptr = 0;
            } else {
                EE_GET(void (*)(struct ScriptSub *), EE_GET(OpusCallbacks *, o->callbacks)->pool.releaseSub)(sub);
            }
            sub->work.ptr = 0;
        }
    }
    o->cur_used--;
}

void opus_draw_on(IdList *o, s16 id)
{
    u16 n = o->count - 1;
    s16 *list = EE_GET(s16 *, o->draw_list);
    int i;

    for (i = 0; i < n; i++) {
        if (list[i] < 0) {
            goto done; /* DEBT(GOTO): break gives a different loop layout */
        }
        if (list[i] == id) {
            return;
        }
    }
done:
    list[i] = id;
}

void opus_draw_off(IdList *o, s16 id) {
    s16 *p = EE_GET(s16 *, o->draw_list);
    int value;
    while ((value = *p) >= 0) {
        if (value == id) {
            /* DEBT(GOTO): preserve the original search/removal block layout. */
            goto found;
        }
        p++;
    }
    return;
found:
    while ((value = p[1]) >= 0) {
        *p = value;
        p++;
    }
    *p = -1;
}

ScriptSub *opus_no_get(OpusPool *o, ScriptSub *sub, s16 id)
{
    s32 r2_3_1;
    ScriptSub *cur;
    s16 *p;
    int idx;

    if (id >= 0) {
    search:
        p = EE_GET(s16 *, o->slots.lists[1]);
        while ((idx = *p) >= 0) {
            cur = &EE_GET(ScriptSub *, o->slots.subs)[idx];
            p++;
            r2_3_1 = cur->serial;
            if (r2_3_1 == id && cur->resourceIndex == sub->resourceIndex) {
                return cur;
            }
        }
        p = EE_GET(s16 *, o->slots.lists[0]);
        while ((idx = *p) >= 0) {
            cur = &EE_GET(ScriptSub *, o->slots.subs)[idx];
            p++;
            r2_3_1 = cur->serial;
            if (r2_3_1 == id && cur->resourceIndex == sub->resourceIndex) {
                return cur;
            }
        }
        p = EE_GET(s16 *, o->slots.lists[2]);
        while ((idx = *p) >= 0) {
            cur = &EE_GET(ScriptSub *, o->slots.subs)[idx];
            p++;
            r2_3_1 = cur->serial;
            if (r2_3_1 == id && cur->resourceIndex == sub->resourceIndex) {
                return cur;
            }
        }
        return EE_GET(ScriptSub *, o->slots.subs);
    }
    if (id == -0x100) {
        return sub;
    }
    if (id == -1) {
        cur = &EE_GET(ScriptSub *, o->slots.subs)[sub->parentIndex];
        goto check_live; /* DEBT(GOTO): shares live-check tail with parent-walk loop */
    }
    if (id < -0x3000) {
        if (id >= -0x4FFF) {
            id += (s16)(sub->serial + 0x4000);
            goto search; /* DEBT(GOTO): jumps back to positive-id search */
        }
    }
    if ((id & 0xFF00) == 0xFE00) {
        OpEffectStatus *tbl = owu_eff_status;
        cur = EE_GET(ScriptSub *, tbl[sub->effectIndex].sub);
        id = (cur->serial & 0x7FF0) | (id & 0xF);
        goto search; /* DEBT(GOTO): jumps back to positive-id search */
    }
    cur = sub;
    while (id < 0) {
        cur = &EE_GET(ScriptSub *, o->slots.subs)[cur->parentIndex];
        id++;
    }
check_live:
    if (cur->tasks.tagged[0] != 0) {
        return cur;
    }
    return EE_GET(ScriptSub *, o->slots.subs);
}

ScriptSub *opus_get_osu_by_draw(OpusPool *o, ScriptSub *sub, u8 type, int any)
{
    s16 *p;
    ScriptSub *cur;
    s16 idx;
    u8 id;

    if (o == 0) {
        o = EE_GET(OpusPool *, D_0054D5E8[0]);
        any = 1;
        sub = EE_GET(ScriptSub *, o->slots.subs);
        goto start; /* DEBT(GOTO): return block sits between the default-arg block and the loop */
    } else {
        goto start; /* DEBT(GOTO): preserve ee-gcc CFG */
    }
found:
    return cur;
start:
    p = EE_GET(s16 *, o->slots.draw_list);
    id = sub->resourceIndex;
    for (; (idx = *p) >= 0; p++) {
        cur = &EE_GET(ScriptSub *, o->slots.subs)[idx];
        if (cur->drawSelector == type) {
            if (any != 0 || cur->resourceIndex == id) {
                goto found; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
        }
    }
    return 0;
}

/* NAME guess: find slot index of thread's id in its list */
int opus_en_index(ScriptSub *sub) {
    OpEffectStatus *e = &owu_eff_status[sub->effectIndex];
    int n = sub->serial & 7;
    int i;

    if (n < e->targetCount) {
        return n;
    }
    for (i = 0; i < e->targetCount; i++) {
        if (e->targets[i] == sub->characterId) {
            return (u8)i;
        }
    }
    return 0;
}

int opus_get_monster_index(struct Oef2Hdr *v) {
    int i;

    if (v == 0) {
        return -1;
    }
    for (i = 0; i < 8; i++) {
        if (EE_GET(struct Oef2Hdr *, g_OpusHandlePool.resources[i]) == v) {
            return i;
        }
    }
    return -1;
}

int opus_get_monster_gstex(int k) {
    int b = g_OpusHandlePool.textureMask.bits[k];
    int flag;
    int i;

    if (b == 0) {
        return 0;
    }
    flag = b & 1;
    for (i = 0; ; ) {
        if (flag) {
            break;
        }
        i++;
        if (i >= 2) {
            break;
        }
    }
    return ((i << 6) + 0x3F40) & 0xFFC0;
}

int opus_get_monster_gsclut(int k) {
    int b = g_OpusHandlePool.textureMask.bits[k];
    int flag;
    int i;

    if (b == 0) {
        return 0;
    }
    flag = b & 1;
    for (i = 0; ; ) {
        if (flag) {
            break;
        }
        i++;
        if (i >= 2) {
            break;
        }
    }
    return ((i << 3) + 0x3FC0) & 0xFFF8;
}

int opus_get_weapon_index(struct Oef2Hdr *v) {
    int i;

    for (i = 0; i < 4; i++) {
        if (EE_GET(struct Oef2Hdr *, g_OpusHandlePool.weapon[i]) == v) {
            return i;
        }
    }
    return -1;
}

int opus_get_weapon_index_by_chrid(int v) {
    int i;

    for (i = 0; i < 4; i++) {
        if (g_OpusHandlePool.flags[i] == v) {
            return i;
        }
    }
    return -1;
}

struct Oef2Hdr *opus_get_weapon_a_by_chrid(int flag) {
    int i;

    for (i = 0; i < 4; i++) {
        if (g_OpusHandlePool.flags[i] == flag) {
            return EE_GET(struct Oef2Hdr *, g_OpusHandlePool.weapon[i]);
        }
    }
    return 0;
}

int opus_fullauto_no_get(OpusPool *pool) {
    int n = pool->slots.serial;

    pool->slots.serial = n + 1;
    return n;
}

/* DEBT(TYPE): Ch_GetThickness returns float, but this TU compiled without its prototype (implicit int return converted to float) */

float opus_cscale_get(int id, int live)
{
    Chr *chr = owu_chr_hd[id];
    float a;
    float b;
    float m;
    u8 unused[0x10];

    if (live) {
        a = MsGetChrHeight(id);
        b = MsGetChrWidth(id);
    } else {
        a = T6_INTCALL(Ch_GetFixHeight, chr);
        b = EE_PROTO(int (*)(Chr *), Ch_GetThickness)(chr);
    }
    MIPS_SET_ISA3();
    m = a < b ? b : a;
    MIPS_SET_ISA4();
    return m / 18.0f;
}

float opus_cheight_get(int id, int live)
{
    u8 unused[0x10]; /* DEBT(PADDING): the original frame has an unused 16-byte local */

    if (live) {
        return MsGetChrHeight(id);
    }
    return T6_INTCALL(Ch_GetFixHeight, owu_chr_hd[id]);
}

float opus_cwidth_get(int id, int in_battle)
{
    if (in_battle) {
        return MsGetChrWidth(id);
    } else {
        return EE_PROTO(int (*)(Chr *), Ch_GetThickness)(owu_chr_hd[id]);
    }
}

float opus_cwidth_scale_get(int id, int in_battle)
{
    float w;

    if (in_battle) {
        w = MsGetChrWidth(id);
    } else {
        w = EE_PROTO(int (*)(Chr *), Ch_GetThickness)(owu_chr_hd[id]);
    }
    return w / 6.0f;
}

int opus_chara_center_check(int a, int b) {
    if (b != 0 && (MsGetChrFly(a) || MsBattleWater())) {
        return 1;
    }
    return 0;
}

void opus_clip_off_all_in_battle(void) {
    int i;

    if (MsBattleChrStart()) {
        for (i = 0; i < 0x20; i++) {
            if (owu_chr_hd[i] != 0) {
                Ch_EnClip(owu_chr_hd[i], 0);
            }
        }
    }
}

void opus_clip_on_all_in_battle(void) {
    int i;

    if (MsBattleChrStart()) {
        for (i = 0; i < 0x20; i++) {
            if (owu_chr_hd[i] != 0) {
                Ch_EnClip(owu_chr_hd[i], 1);
            }
        }
    }
}
