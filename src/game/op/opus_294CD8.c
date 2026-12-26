/* tu_315 0x294cd8-0x2967e8: medium; ~opus (config/tu_map.tsv) */
/* Interpreter of the effect scripts (opus). The main loop walks one execution list of a pool, runs every task of each
 * script slot up to its next wait through the command table, and then moves the slot by its velocity; op_2B1720.c
 * calls it for lists 0, 1 and 2, effect overlays for pools of their own.
 * The file also has the flow, wait and float commands, the functions that start, stop
 * and find slots, and lookups of monster and weapon effect files and character sizes. */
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

/* 4x4 matrix copy with the scratch registers $2..$5: the original keeps both addresses out of them. */
#define O4_M_COPY(d, s) memcpy(d, s, 0x40)

/* Life of a unit. A unit is one of the 0x100-byte slots of a pool (ScriptSub).
 * Start: opu_init and opu_et_unit (op_2967E8.c) start the first unit of an effect, opu_unit and its relatives
 *   (opu_2A0820.c) one that belongs to the running unit. opus_prog_on takes a free slot, opus_osu_init clears it,
 *   opus_osu_copy copies the vectors and the effect of the parent, and task 0 gets the PC of the script. Slot 0 holds the
 *   first unit of the pool; the search functions return it for "no such unit".
 * Lists: the slot number stands in one of three execution lists, which run at different points of a frame: 0 in
 *   op_effect_run_before, 1 in op_effect_run_after, 2 in opu_run_battle_host. A unit that shows something also stands in
 *   the draw list, for opp_main. Every list ends with -1. New numbers go to the end, removed ones leave no gap.
 * Serials: a unit is known to scripts by its serial, which counts only within one effect file (resourceIndex). Those below
 *   0x8000 are chosen when the unit starts, the pool counts from 0x8000 on for the others. opus_no_get has the rules.
 * Tasks: a unit has up to four PCs, each with its own wait counter. Task 0 is the unit: opu_end in it ends all four and
 *   frees the slot, in another task it ends only that task.
 * A tick (opu_main_host): a task whose wait counter is not 0 only counts down. Otherwise it runs commands until one of
 *   them sets yieldTicks to n; it goes on n ticks later. In the first of the two passes each unit is moved after its tasks: velocity
 *   += acceleration, params += velocity, pos = params[1] / 16, then the update function of its updateSelector. In a pause
 *   the first pass and the integration stop, the tasks of the second pass go on.
 * End: opus_prog_off takes the number out of its execution list, stops the tasks and frees the work buffer, opus_draw_off
 *   takes it out of the draw list. A slot with an empty task 0 is free. */

/* Runs the unit under the cursor of the active list and calls itself for the next one, until the second walk is over.
 * The walks over tasks and commands go by labels: in real loops the compiler keeps the table addresses in saved registers,
 * which the original does not do. */
static inline void opus_run_list(ScriptThread *th, OpusPool *original)
{
    ScriptSub *sub;
    u16 *pc = 0;
    s32 word; /* the PC of a task as it is stored, with OPUS_PC_SECOND_PASS */
    s32 slot;
    u8 *waitTicks;
    u8 value; /* wait or yield ticks, a flag of the slot, or its update selector */

    slot = EE_GET(s16 *, th->activeList)[th->listCursor];
    if (slot == -1) {
        if (th->secondPass) {
            return;
        }
        th->secondPass = -1;
        th->listCursor = 0;
    } else {
        th->slotIndex = slot;
        sub = &EE_GET(ScriptSub *, th->pool.slots.subs)[slot];
        th->taskIndex = 0;
        th->sub = EE_PUT(sub);
    inner:
        if (th->skipFirstPass == 0 || th->secondPass) {
            word = sub->tasks[th->taskIndex];
            if (word != 0) {
                if (!th->secondPass) {
                    if (word <= 0 || th->updatesPaused != 0) {
                        goto skip; /* DEBT(GOTO): with the opposite tests gcc puts the two halves in another order (11 instructions off) */
                    }
                } else {
                    if (word >= 0) {
                        goto skip; /* DEBT(GOTO): with the opposite tests gcc puts the two halves in another order (11 instructions off) */
                    }
                    word &= ~OPUS_PC_SECOND_PASS;
                }
                pc = EE_GET(u16 *, word);
                goto run; /* DEBT(GOTO): with the block in its place 112 instructions off */
            }
        skip:
            th->taskIndex++;
            if (th->taskIndex < OPUS_TASK_COUNT) {
                goto inner; /* DEBT(GOTO): in a do while gcc moves the masking of pc behind the loop (7 instructions off) */
            }
        }
        if (!th->secondPass) {

            OpusParameterVector *params;
            u8 *mode;

            params = sub->params;
            mode = &sub->flags.mode;

            {
                u32 flags = *mode;
                u32 scale = 0x3D800000; /* 1.0f / 16.0f; DEBT(REG): scratch register of the block */
                u32 skipIntegration;

                OPUS_MOTION_LOAD_POSITION(params);
                skipIntegration = flags & OPUS_SKIP_INTEGRATION;
                OPUS_MOTION_SET_SCALE(scale);
                if (skipIntegration == 0) {
                    u32 paused = (u16)th->updatesPaused;

                    OPUS_MOTION_LOAD_VELOCITY(params);
                    if (paused == 0) {
                        OPUS_MOTION_INTEGRATE(params);
                    }
                }
            }

            /* DEBT(FAKE): load and mask in two steps; in one 2 instructions off */
            value = sub->flags.mode;
            value &= OPUS_SKIP_POSITION_UPDATE;
            if (value == 0) {
                OPUS_MOTION_STORE_POS(params);
                value |= sub->updateSelector; /* DEBT(FAKE): value is 0 here; the original has the OR, a plain test is 7 instructions off */
                if (value != 0) {
                    jtbl_00373518[sub->updateSelector](th, pc);
                }
            }
        }
        th->listCursor++;
    }
    opus_run_list(th, original);
    return;

run:
    waitTicks = sub->waitTicks;
    value = waitTicks[th->taskIndex];
    if (value != 0) {
        waitTicks[th->taskIndex]--;
    } else {
    op_loop:
        {
            s16 opcode = *pc;

            th->flags = opcode;
            if (opcode & OPUS_OP_OVERLAY) {
                pc = EE_GET(OpusCommandHandler, EE_GET(u32 *, EE_GET(OpusCallbacks *, original->callbacks)->commands)[opcode & OPUS_OP_COMMAND])(th, pc);
            } else {
                pc = g_OpusCommandHandlerTable[opcode & OPUS_OP_COMMAND](th, pc);
            }
        }
        if (th->yieldTicks == 0) {
            goto op_loop; /* DEBT(GOTO): a do while moves the table addresses into saved registers (87 instructions off) */
        }
        value = th->yieldTicks;
        value--; /* DEBT(FAKE): in two steps; yieldTicks - 1 at once 19 instructions off */
        waitTicks[th->taskIndex] += value;
        th->yieldTicks = 0;
        word = EE_PUT(pc);
        if (word != 0 && th->secondPass) {
            word |= OPUS_PC_SECOND_PASS;
        }
        sub->tasks[th->taskIndex] = word;
    }
    goto skip; /* DEBT(GOTO): the way back from run; goes only together with it */
}

/* Runs one slot list of a pool for one tick, on a copy of the pool in the scratchpad. The list is walked twice: first the
 * tasks with a plain PC and the motion of every slot, then the tasks whose PC has OPUS_PC_SECOND_PASS. */
void opu_main_host(u16 poolIndex, u8 list)
{
    ScriptThread *th = op_spr_alloc(OPUS_THREAD_SIZE);
    OpusPool *original;

    g_OpActiveThread = th;
    original = EE_GET(OpusPool *, g_OpusPools[poolIndex]); /* the original of the copy in th->pool */
    O4_M_COPY(th->localMatrix, g_OpCameraMatrix);
    O4_M_COPY(th->screenMatrix, g_OpScreenMatrix);
    OPUS_POOL_COPY(&th->pool, original);
    MMI_SQ_ZERO(0, &th->yieldTicks); /* the 16 bytes up to skipFirstPass */
    th->listIndex = list;
    th->activeList = th->pool.slots.lists[list];
    if (MsBattleChrStart()) {
        th->inBattle = 1;
    }
    if (Sg_GetCurExecFrames() == 0 || (g_OpRuntimeState.paused & g_OpRuntimeState.pauseHeld)) {
        th->updatesPaused = 1;
        th->skipFirstPass = -1;
    } else {
        th->updatesPaused = 0;
    }
    opus_run_list(th, original);
    OPUS_POOL_COPY(original, &th->pool);
    g_OpActiveThread = 0;
    op_spr_free(OPUS_THREAD_SIZE);
}

enum { BIND_WAIT_TICKS = 120 };

/* Ends the task, with task 0 the whole unit. The first unit of a bind effect stays: it stops its tasks and comes back
 * to this command every BIND_WAIT_TICKS. */
u16 *opu_end(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    OpEffectStatus *status;

    if (th->taskIndex == 0) {
        opusClearTasks(sub);
        status = &owu_eff_status[sub->effectIndex];
        if (EE_GET(ScriptSub *, status->sub) == sub && (status->key & EFFECT_KEY_TYPE) == EFFECT_KEY_BIND) {
            th->yieldTicks = BIND_WAIT_TICKS;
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

/* Tells the battle, once, that the effect of the unit is over, and ends the unit; in a variant other
 * than 0 the unit goes on. For the effects of weapons and binds (EFFECT_KEY_*) it only prints a line. */
u16 *opu_et_end(ScriptThread *th, u16 *pc)
{
    OpEffectStatus *status = &owu_eff_status[EE_GET(ScriptSub *, th->sub)->effectIndex];
    int key = status->key;
    int type;

    if (key >= 0 && status->terminationSent == 0) {
        type = key & EFFECT_KEY_TYPE;
        if (type == 0) {
            status->terminationSent = 1;
            DebugPrintf(g_OpuEtEndEffectTerminateFmt, key);
            MsEffectTerminate(key);
        } else {
            if (type == EFFECT_KEY_BIND) {
                DebugPrintf(g_OpuEtEndBindTerminateFmt, key);
            }
            if (type == EFFECT_KEY_BIND2) {
                DebugPrintf(g_OpuEtEndBind2TerminateFmt, key);
            }
            if (type == EFFECT_KEY_WEAPON) {
                DebugPrintf(g_OpuEtEndWeaponTerminateFmt, key);
            }
        }
    }
    if (((s16)th->flags & OPUS_OP_VARIANT) != 0) {
        return pc + 2;
    }
    opus_free_eff_status(key);
    return opu_end(th, pc);
}

/* Waits until another unit is gone, then ends. */
u16 *opu_end_no(ScriptThread *th, u16 *pc)
{
    OpusPool *pool = &th->pool;

    if (opus_no_get(pool, EE_GET(ScriptSub *, th->sub), (s16)pc[1]) == EE_GET(ScriptSub *, pool->slots.subs)) {
        return opu_end(th, pc);
    }
    th->yieldTicks = 1;
    return pc;
}

/* The seven bits above OPUS_OP_OVERLAY are the number of ticks. */
u16 *opu_wait(ScriptThread *th, u16 *pc) {
    th->yieldTicks = th->flags >> 9;
    return pc + 1;
}

enum {
    WAIT_RANDOM = 0,            /* up to the operand */
    WAIT_BY_TARGET = 0x1000,    /* the operand times the number of the target */
    WAIT_SLOT = 0x2000,         /* the time is in a float slot */
    WAIT_CHR_STATUS = 0x3000,   /* until the character has a status record */
    WAIT_UNIT_GONE = 0x8000,
    WAIT_EVENT_EFFECT = 0x9000  /* until g_OpEventEffect is set */
};

u16 *opu_wait_cond(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);

    switch ((s16)th->flags & OPUS_OP_VARIANT) {
    case WAIT_RANDOM:
        th->yieldTicks = op_irandom_p((s16)pc[1]);
        pc += 2;
        break;
    case WAIT_BY_TARGET:
        th->yieldTicks = (s16)pc[1] * opus_en_index(sub);
        pc += 2;
        break;
    case WAIT_SLOT:
        th->yieldTicks = *OPUS_FLOAT_AT(sub, (s16)pc[1]);
        pc += 2;
        break;
    case WAIT_CHR_STATUS:
        if (opus_get_chr_status_index_by_chrno((s16)pc[1]) < 0) {
            th->yieldTicks = 1;
        } else {
            pc += 2;
        }
        break;
    case WAIT_UNIT_GONE:
        if (opus_no_get(&th->pool, sub, (s16)pc[1]) == EE_GET(ScriptSub *, th->pool.slots.subs)) {
            pc += 2;
        } else {
            th->yieldTicks = 1;
        }
        break;
    case WAIT_EVENT_EFFECT:
        if (g_OpEventEffect) {
            pc += 1;
        } else {
            th->yieldTicks = 1;
        }
        break;
    }
    return pc;
}

enum {
    MOVE_NUMBER = 0,                /* slot = number */
    MOVE_COPY = 0x1000,             /* within the unit */
    MOVE_SWAP = 0x2000,             /* within the unit */
    MOVE_FROM_OTHER = 0x3000,
    MOVE_TO_OTHER = 0x4000,
    MOVE_TO_OTHER_NEGATED = 0x5000  /* into the same slot */
};

/* Copies, swaps or negates float slots. Except in MOVE_NUMBER, one halfword packs the byte offsets of both slots. */
u16 *opu_float_move(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *target;
    u16 flags = th->flags;
    s16 packed;
    s16 number;
    u8 high;
    u8 low;
    float *src;
    float *dst;
    float value;

    if (flags & OPUS_OP_OTHER_UNIT) {
        target = opus_no_get(&th->pool, sub, (s16)pc[1]);
        pc += 1;
        flags = th->flags;
    } else {
        target = sub;
    }
    packed = pc[1];
    number = pc[2];
    switch (flags & OPUS_OP_VARIANT) {
    case MOVE_NUMBER:
        value = (float)number;
        *OPUS_FLOAT_AT(target, packed) = value;
        pc += 3;
        break;
    case MOVE_COPY:
        high = packed >> 8;
        low = packed;
        *OPUS_FLOAT_AT(target, low) = *OPUS_FLOAT_AT(target, high);
        pc += 2;
        break;
    case MOVE_SWAP:
        high = packed >> 8;
        low = packed;
        src = OPUS_FLOAT_AT(target, high);
        dst = OPUS_FLOAT_AT(target, low);
        value = *dst;
        *dst = *src;
        *src = value;
        pc += 2;
        break;
    case MOVE_FROM_OTHER:
        high = packed >> 8;
        low = packed;
        *OPUS_FLOAT_AT(sub, low) = *OPUS_FLOAT_AT(target, high);
        pc += 2;
        break;
    case MOVE_TO_OTHER:
        high = packed >> 8;
        low = packed;
        *OPUS_FLOAT_AT(target, high) = *OPUS_FLOAT_AT(sub, low);
        pc += 2;
        break;
    case MOVE_TO_OTHER_NEGATED:
        low = packed;
        *OPUS_FLOAT_AT(target, low) = -*OPUS_FLOAT_AT(sub, low);
        pc += 2;
        break;
    }
    if (flags & OPUS_OP_UPDATE) {
        jtbl_00373518[target->updateSelector](th, pc);
    }
    return pc;
}

enum {
    GW_ADD = 0,
    GW_SUBTRACT = 0x1000,
    GW_MULTIPLY = 0x2000,
    GW_DIVIDE = 0x3000
};

/* opu_gw has two numbers. With OPUS_OP_OTHER_UNIT this one works on the other unit alone, 0xAD reads from it and writes to its own. */
enum { GW_ONE_UNIT = 0xA9 };

/* Arithmetic on two float slots, or on a slot and a number; the result goes to a slot. */
u16 *opu_gw(ScriptThread *th, u16 *pc)
{
    u16 flags = th->flags;
    u8 *operands;
    int resultOffset;
    int operandOffset;
    ScriptSub *src;
    ScriptSub *dst;
    float a;
    float b;
    float *result;

    if (flags & OPUS_OP_OTHER_UNIT) {
        src = opus_no_get(&th->pool, EE_GET(ScriptSub *, th->sub), (s16)pc[1]);
        flags = th->flags;
        if ((flags & OPUS_OP_COMMAND) == GW_ONE_UNIT) {
            dst = src;
        } else {
            dst = EE_GET(ScriptSub *, th->sub);
        }
        pc += 1;
    } else {
        src = dst = EE_GET(ScriptSub *, th->sub);
    }
    operands = (u8 *)pc;
    if (flags & OPUS_OP_TWO_SLOTS) {
        resultOffset = operands[2];
        operandOffset = operands[3];
        a = *OPUS_FLOAT_AT(dst, operandOffset);
        b = *OPUS_FLOAT_AT(src, operands[4]);
        result = OPUS_FLOAT_AT(dst, resultOffset);
    } else {
        b = (float)(s16)pc[1];
        resultOffset = operands[4];
        operandOffset = operands[5];
        a = *OPUS_FLOAT_AT(src, operandOffset);
        result = OPUS_FLOAT_AT(dst, resultOffset);
    }
    switch (flags & OPUS_OP_VARIANT) {
    case GW_ADD:
        *result = a + b;
        break;
    case GW_SUBTRACT:
        *result = a - b;
        break;
    case GW_MULTIPLY:
        *result = a * b;
        break;
    case GW_DIVIDE:
        if (b == 0.0f) {
            *result = 0.0f;
        } else {
            *result = a / b;
        }
        break;
    }
    pc += 3;
    if (flags & OPUS_OP_UPDATE) {
        jtbl_00373518[dst->updateSelector](th, pc);
    }
    return pc;
}

/* An empty statement between equal returns: without it the compiler joins them into one, which the original does not do.
 * One jump to a common return at the end (goto) gives the same code. */
#define OPUS_SEPARATE_RETURN() (void)0

enum {
    CMP_EQUAL = 0,
    CMP_NOT_EQUAL = 0x1000,
    CMP_GREATER = 0x2000,
    CMP_GREATER_EQUAL = 0x3000,
    CMP_LESS = 0x4000,
    CMP_LESS_EQUAL = 0x5000
};

/* The bit of OPUS_OP_UPDATE means here: do not jump, compare again on the next tick. */
enum { CMP_WAIT = 0x200 };

/* Compares two float slots, or a slot and a number. If the condition holds, the script goes on behind the instruction, else it jumps by
 * the offset in the second halfword, which counts from the start of the instruction. */
u16 *opu_float_cmp(ScriptThread *th, u16 *pc)
{
    int flags = th->flags;
    u16 *start = pc;
    ScriptSub *sub;
    int step; /* length of the instruction without the slot number, in bytes */
    float a;
    float b;

    if (flags & OPUS_OP_OTHER_UNIT) {
        sub = opus_no_get(&th->pool, EE_GET(ScriptSub *, th->sub), (s16)pc[2]);
        pc += 1;
        flags = th->flags;
    } else {
        sub = EE_GET(ScriptSub *, th->sub);
    }
    if (flags & OPUS_OP_TWO_SLOTS) {
        step = 6;
        a = *OPUS_FLOAT_AT(sub, ((u8 *)pc)[4]);
        b = *OPUS_FLOAT_AT(sub, ((u8 *)pc)[5]);
    } else {
        step = 8;
        b = (float)(s16)pc[3];
        a = *OPUS_FLOAT_AT(sub, pc[2]);
    }
    switch (flags & OPUS_OP_VARIANT) {
    case CMP_EQUAL:
        if (a != b) {
            break;
        }
        return (u16 *)((u8 *)pc + step);
    case CMP_NOT_EQUAL:
        if (a == b) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_GREATER:
        if (a <= b) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_GREATER_EQUAL:
        if (a < b) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_LESS:
        if (a >= b) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_LESS_EQUAL:
        if (a > b) {
            break;
        }
        return (u16 *)((u8 *)pc + step);
    }
    {

        int moved = flags & OPUS_OP_OTHER_UNIT;

        if (flags & CMP_WAIT) {
            th->yieldTicks = 1;
            if (moved) {
                return pc - 1;
            }
            return pc;
        }
    }
    pc = (u16 *)((u8 *)start + (s16)start[1]);
    return pc;
}

int MsGetDamageInfo(int id, int target, int *x, int *y, int *z);

enum {
    GW_TARGET_COUNT = 0,    /* slot = number of targets */
    GW_ADD_RANDOM = 0x1000, /* slot += a random number, the operand is its range in 1/256 */
    GW_DAMAGE = 0x2000,     /* slot = MsGetDamageInfo for the character of the unit */
    GW_TABLE = 0x3000,      /* slot = a random entry of a table in the script */
    GW_CLAMP = 0x4000       /* slot limited to the two operands */
};

/* More operations on one float slot. */
u16 *opu_gw_etc(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    s32 op = (s16)th->flags & OPUS_OP_VARIANT;
    OpEffectStatus *status = &owu_eff_status[sub->effectIndex];
    s32 offset = ((u8 *)pc)[2]; /* GW_TARGET_COUNT: then the count */
    float *slot = OPUS_FLOAT_AT(sub, offset);
    s32 number;
    int i;
    float value;
    float lower;
    float upper; /* the range of the random number, or the bound */

    switch (op) {
    case GW_TARGET_COUNT: {
        /* DEBT(FAKE): the variable of the slot offset is used again; without it 22 instructions off */
        offset = status->targetCount;
        pc += 2;
        *slot = (float)offset;
        break;
    }
    case GW_ADD_RANDOM: {
        upper = (float)(s16)pc[2];
        pc += 3;
        *slot += op_random(upper * (1.0f / 256.0f));
        break;
    }
    case GW_DAMAGE:
    case GW_TABLE:
        if (op == GW_DAMAGE) {
            number = MsGetDamageInfo(status->key, sub->characterId, 0, 0, 0);
            pc += 2;
        } else {
            s16 *table = (s16 *)((u8 *)pc + (s16)pc[2]); /* the number of entries, then the entries */
            s16 count = *table;
            s16 index = op_irandom_p(count);
            if (index >= count) {
                index = count - 1;
            }
            pc += 3;
            i = index + 1;
            table += i;
            number = *table;
        }
        *slot = (float)number;
        break;
    case GW_CLAMP:
        value = *slot;
        lower = (s16)pc[2];
        upper = (s16)pc[3];
        if (value < lower) {
            value = lower;
        }
        if (value > upper) {
            value = upper;
        }
        *slot = value;
        pc += 4;
        break;
    }
    return pc;
}

/* Marks the first count slots of a pool as free. */
void opus_osu_init_group(u16 kind, u16 count) {
    ScriptSub *subs = EE_GET(ScriptSub *, EE_GET(OpusPool *, g_OpusPools[kind])->slots.subs);
    int i;

    for (i = 0; i < count; i++) {
        opusClearTasks(&subs[i]);
    }
}

/* Clears a slot. The quadword stores take $zero itself, an instruction that gcc never writes (docs/ASM_POLICY.md, sq-zero). */
int opus_osu_init(ScriptSub *sub) {
    OPUS_SLOT_CLEAR(sub);
    sub->data.draw.color.word = 0x80808080; /* 0x80 is the factor 1 */
    NO_RESULT;
}

/* What a new unit takes from the unit that starts it.
 * DEBT(CAST): copy each vector and its fourth component with a single quadword load and store. */
void opus_osu_copy(OpusPool *pool, ScriptSub *sub, ScriptSub *parent)
{
    OPUS_PARAM_QUAD(sub->params[0]) = OPUS_PARAM_QUAD(parent->params[0]);
    sub->parentIndex = (u32)((u8 *)parent - (u8 *)EE_GET(ScriptSub *, pool->slots.subs)) / sizeof(*parent);
    OPUS_PARAM_QUAD(sub->params[1]) = OPUS_PARAM_QUAD(parent->params[1]);
    *(u_long128 *)sub->pos = *(u_long128 *)parent->pos;
    sub->resourceIndex = parent->resourceIndex;
    sub->effectIndex = parent->effectIndex;
    sub->characterId = parent->characterId;
    sub->updateSelector = parent->updateSelector;
    sub->flags.drawOffMask = parent->flags.drawOffMask;
}

enum { SAVED_QUADWORDS = 1024 / 16 };

/* opu_situation keeps the first 1024 bytes of the thread with these two while Ch_DrawMainSituation runs. */
void opus_copy_1k_save(u_long128 *source, u_long128 *saved)
{
    int i;

    for (i = 0; i < SAVED_QUADWORDS; i++) {
        *saved++ = *source++;
    }
}

void opus_copy_1k_restore(u_long128 *target, u_long128 *saved)
{
    int i;

    for (i = 0; i < SAVED_QUADWORDS; i++) {
        *target++ = *saved++;
    }
}

/* Takes a free slot and enters it at the end of an execution list. Returns its number, or -1 if there is no room. */
int opus_prog_on(OpusPool *pool, int listIndex)
{
    u16 last = pool->slots.count - 1;
    s16 *list = EE_GET(s16 *, pool->slots.lists[listIndex]);
    s16 entry;
    s16 slot;

    for (entry = 0; entry < last; entry++) {
        s16 value = list[entry];

        if (value < 0) {
            goto found_slot; /* DEBT(GOTO): a break with the test behind the loop, or a for (;;), tests the first entry before the loop (20 and 21 instructions off) */
        }
    }
    return -1;
found_slot:
    for (slot = 0; slot < last; slot++) {
        if (opusSlotAt(pool, slot)->tasks[0] == 0) {
            goto found_blk; /* goto: with the bound tested in a for (;;) 22 instructions off, with a break and the test behind the loop 36 */
        }
    }
    return -1;
found_blk:
    list[entry] = slot;
    pool->cur_used++;
    if (pool->slots.max_used < pool->cur_used) {
        pool->slots.max_used = pool->cur_used;
    }
    return slot;
}

/* Enters a slot in use at the end of an execution list: opu_unit_etc moves a unit from OPUS_LIST_BEFORE to
 * OPUS_LIST_AFTER with it. */
int opus_prog_on_id(OpusPool *pool, s16 slot, int listIndex)
{
    u16 last = pool->slots.count - 1;
    s16 *list = EE_GET(s16 *, pool->slots.lists[listIndex]);
    s16 entry;
    s16 j;

    for (entry = 0; entry < last; entry++) {
        s16 value = list[entry];

        if (value < 0) {
            goto found_slot; /* goto: with a break and the test behind the loop gcc computes &list[entry] again (35 instructions off), a for (;;) is 32 off */
        }
    }
    return -1;
found_slot:
    list[entry] = slot;
    pool->cur_used++;
    if (pool->slots.max_used < pool->cur_used) {
        pool->slots.max_used = pool->cur_used;
    }
    /* DEBT(FAKE): j is never set. The function matches only if the variable it returns is never set: slot, entry or no
     * value at all give other code. opus_prog_on returns its second loop variable at the same place, so this is perhaps a
     * slip in the original. The result is whatever $t2 holds, undefined in C: a native build must not rely on it. */
    HOST_ONLY(j = entry;)
    return j;
}

/* Frees a block and clears the pointer to it. */
static inline void opusFreeBlock(void *heap, EE_PTR(void) *block)
{
    op_free(heap, EE_GET(void *, *block));
    *block = 0;
}

/* Ends the unit of a slot: takes it out of its execution list, stops its tasks and frees its work buffer. While
 * opu_main_host runs, the pool is the copy in the thread. */
void opus_prog_off(OpusPool *pool, s16 slot)
{
    OpusPool *current;
    s16 *entry;
    int value;

    if (g_OpActiveThread != 0) {
        current = &g_OpActiveThread->pool;
    } else {
        current = pool;
    }
    entry = EE_GET(s16 *, current->slots.lists[OPUS_LIST_AFTER]);
    while ((value = *entry) >= 0) {
        if (value == slot) {
            goto found; /* goto: three searches, one tail; with a break gcc tests the result again (18 instructions off) */
        }
        entry++;
    }
    entry = EE_GET(s16 *, current->slots.lists[OPUS_LIST_BEFORE]);
    while ((value = *entry) >= 0) {
        if (value == slot) {
            goto found; /* goto: three searches, one tail; with a break gcc tests the result again (18 instructions off) */
        }
        entry++;
    }
    entry = EE_GET(s16 *, current->slots.lists[OPUS_LIST_BATTLE]);
    while ((value = *entry) >= 0) {
        if (value == slot) {
            goto found; /* goto: three searches, one tail; with a break gcc tests the result again (18 instructions off) */
        }
        entry++;
    }
    return;
found:
    {
        ScriptSub *sub;
        EE_PTR(void) *work;
        while ((value = entry[1]) >= 0) {
            *entry = value;
            entry++;
        }
        *entry = -1;
        sub = &EE_GET(ScriptSub *, current->slots.subs)[slot];
        opusClearTasks(sub);
        work = &sub->work.ptr;
        if (*work != 0) {
            if (sub->drawSelector != OPUS_PARTICLE_DRAW) {
                opusFreeBlock(EE_GET(void *, current->heap), work);
            } else {
                EE_GET(void (*)(struct ScriptSub *), EE_GET(OpusCallbacks *, current->callbacks)->pool.releaseSub)(sub);
            }
            sub->work.ptr = 0;
        }
    }
    current->cur_used--;
}

/* Enters a slot in the draw list, unless it is there. */
void opus_draw_on(IdList *slots, s16 slot)
{
    u16 last = slots->count - 1;
    s16 *list = EE_GET(s16 *, slots->draw_list);
    int i = 0;

    /* DEBT(FAKE): a for loop taken apart; as for 18 instructions off */
    if (i < last) {
        do {
            if (list[i] < 0) {
                break;
            }
            if (list[i] == slot) {
                return;
            }
            i++;
        } while (i < last);
    }
    list[i] = slot;
}

void opus_draw_off(IdList *slots, s16 slot)
{
    s16 *entry = EE_GET(s16 *, slots->draw_list);
    int value;

    while ((value = *entry) >= 0) {
        if (value != slot) {
            entry++;
            continue;
        }
        while ((value = entry[1]) >= 0) {
            *entry = value;
            entry++;
        }
        *entry = value = -1;
        return;
    }
}

/* The unit that a script means by a number, or slot 0 if there is none:
 *   0 or more           the unit with this serial and the resource of sub
 *   -1, -2 ...          the parent of sub, its parent ...
 *   -0x100              sub itself
 *   -0x200 to -0x101    in the group of the first unit of the effect (serials with the same upper bits), the low four bits
 *   -0x4FFF to -0x3001  the serial of sub + number + 0x4000
 * A serial of 0x8000 or more never compares equal, id is signed. */
ScriptSub *opus_no_get(OpusPool *pool, ScriptSub *sub, s16 id)
{
    ScriptSub *unit;
    s16 *entry;
    int slot;

    if (id >= 0) {
    search:
        for (entry = EE_GET(s16 *, pool->slots.lists[OPUS_LIST_AFTER]); (slot = *entry) >= 0; entry++) {
            unit = &EE_GET(ScriptSub *, pool->slots.subs)[slot];
            if (unit->serial == id && unit->resourceIndex == sub->resourceIndex) {
                return unit;
            }
        }
        for (entry = EE_GET(s16 *, pool->slots.lists[OPUS_LIST_BEFORE]); (slot = *entry) >= 0; entry++) {
            unit = &EE_GET(ScriptSub *, pool->slots.subs)[slot];
            if (unit->serial == id && unit->resourceIndex == sub->resourceIndex) {
                return unit;
            }
        }
        for (entry = EE_GET(s16 *, pool->slots.lists[OPUS_LIST_BATTLE]); (slot = *entry) >= 0; entry++) {
            unit = &EE_GET(ScriptSub *, pool->slots.subs)[slot];
            if (unit->serial == id && unit->resourceIndex == sub->resourceIndex) {
                return unit;
            }
        }
        return EE_GET(ScriptSub *, pool->slots.subs);
    }
    if (id == OPUS_NO_SELF) {
        return sub;
    }
    if (id == OPUS_NO_PARENT) {
        unit = &EE_GET(ScriptSub *, pool->slots.subs)[sub->parentIndex];
    } else {
        if (id <= OPUS_NO_RELATIVE + OPUS_NO_RELATIVE_MAX) {
            if (id >= OPUS_NO_RELATIVE - OPUS_NO_RELATIVE_MAX) {
                id += (s16)(sub->serial - OPUS_NO_RELATIVE);
                goto search; /* goto: back behind the sign test; an inline step that calls itself tests the sign again (21 instructions off), a for (;;) with continue is 48 off */
            }
        }
        if ((id & 0xFF00) == OPUS_NO_GROUP) {
            OpEffectStatus *status = &owu_eff_status[sub->effectIndex];

            unit = EE_GET(ScriptSub *, status->sub);
            id = (unit->serial & OPUS_SERIAL_GROUP) | (id & OPUS_SERIAL_MEMBER);
            goto search; /* goto: back behind the sign test; an inline step that calls itself tests the sign again (21 instructions off), a for (;;) with continue is 48 off */
        }
        unit = sub;
        while (id < 0) {
            unit = &EE_GET(ScriptSub *, pool->slots.subs)[unit->parentIndex];
            id++;
        }
    }
    if (unit->tasks[0] != 0) {
        return unit;
    }
    return EE_GET(ScriptSub *, pool->slots.subs);
}

/* The first unit in the draw list with this draw selector, of the effect file of sub or of any. Without a pool: of any
 * file in pool 0. */
ScriptSub *opus_get_osu_by_draw(OpusPool *pool, ScriptSub *sub, u8 type, int any)
{
    s16 *entry;
    ScriptSub *unit;
    int slot;
    u8 resourceIndex;
    IdList *slots;

    if (pool == 0) {
        slots = &EE_GET(OpusPool *, g_OpusPools[0])->slots;
        any = 1;
        sub = EE_GET(ScriptSub *, slots->subs);
    } else {
        slots = &pool->slots;
    }
    resourceIndex = sub->resourceIndex;
    for (entry = EE_GET(s16 *, slots->draw_list); (slot = *entry) >= 0; entry++) {
        unit = &EE_GET(ScriptSub *, slots->subs)[slot];
        if (unit->drawSelector == type) {
            if (any != 0) {
                return unit;
            }
            if (unit->resourceIndex == resourceIndex) {
                return unit;
            }
        }
    }
    return 0;
}

/* Number of the target that a unit stands for: opu_unit_en puts it into the low bits of the serial. If it is too large, the
 * place of the character of the unit among the targets. DEBT(NAME) */
int opus_en_index(ScriptSub *sub) {
    OpEffectStatus *status = &owu_eff_status[sub->effectIndex];
    int number = sub->serial & OPUS_SERIAL_TARGET;
    int i;

    if (number < status->targetCount) {
        return number;
    }
    for (i = 0; i < status->targetCount; i++) {
        if (status->targets[i] == sub->characterId) {
            return (u8)i;
        }
    }
    return 0;
}

/* Place of an effect file among the eight loaded for monsters */
int opus_get_monster_index(struct Oef2Hdr *effect) {
    int i;

    if (effect == 0) {
        return -1;
    }
    for (i = 0; i < OP_MONSTER_FILES; i++) {
        if (EE_GET(struct Oef2Hdr *, g_OpusHandlePool.resources[i]) == effect) {
            return i;
        }
    }
    return -1;
}

/* Where monsters have their textures and palettes at the end of GS memory, in blocks */
enum {
    MONSTER_TEXTURE_BASE = 0x3F40,
    MONSTER_CLUT_BASE = 0x3FC0
};

/* GS address for the textures of a monster: 0x3F40 if bit 0 of its mask is set, 0x3FC0 for another mask, 0 for none. The
 * loop tests the same bit again and does not look at bit 1. opus_get_monster_gsclut: 0x3FC0 or 0x3FD0 for the palettes. */
int opus_get_monster_gstex(int monster) {
    int mask = g_OpusHandlePool.textureMask.bits[monster];
    int flag;
    int i;

    if (mask == 0) {
        return 0;
    }
    flag = mask & 1;
    i = 0;
    while (!flag) {
        i++;
        if (i >= 2) {
            break;
        }
    }
    return ((i << 6) + MONSTER_TEXTURE_BASE) & 0xFFC0;
}

int opus_get_monster_gsclut(int monster) {
    int mask = g_OpusHandlePool.textureMask.bits[monster];
    int flag;
    int i;

    if (mask == 0) {
        return 0;
    }
    flag = mask & 1;
    i = 0;
    while (!flag) {
        i++;
        if (i >= 2) {
            break;
        }
    }
    return ((i << 3) + MONSTER_CLUT_BASE) & 0xFFF8;
}

/* The effect files of the four weapons: place of a file, place and file by character */
int opus_get_weapon_index(struct Oef2Hdr *effect) {
    int i;

    for (i = 0; i < OP_WEAPON_FILES; i++) {
        if (EE_GET(struct Oef2Hdr *, g_OpusHandlePool.weapon[i]) == effect) {
            return i;
        }
    }
    return -1;
}

int opus_get_weapon_index_by_chrid(int characterId) {
    int i;

    for (i = 0; i < OP_WEAPON_FILES; i++) {
        if (g_OpusHandlePool.flags[i] == characterId) {
            return i;
        }
    }
    return -1;
}

struct Oef2Hdr *opus_get_weapon_a_by_chrid(int characterId) {
    int i;

    for (i = 0; i < OP_WEAPON_FILES; i++) {
        if (g_OpusHandlePool.flags[i] == characterId) {
            return EE_GET(struct Oef2Hdr *, g_OpusHandlePool.weapon[i]);
        }
    }
    return 0;
}

/* The next serial of the pool; opu_et_unit takes it for an effect with a negative key. */
int opus_fullauto_no_get(OpusPool *pool) {
    int serial = pool->slots.serial;

    pool->slots.serial = serial + 1;
    return serial;
}

/* DEBT(TYPE): Ch_GetThickness returns float, but this TU compiled without its prototype (implicit int return converted to float) */

/* The height of the model. Both callers have 16 bytes in their frame that nothing uses, the functions for the width have not,
 * so the bytes probably belong to a helper around this call (its name is ours).
 * DEBT(PADDING): the original frame has an unused 16-byte local */
static inline float opus_fix_height(Chr *chr)
{
    u8 unused[0x10];

    return T6_INTCALL(Ch_GetFixHeight, chr);
}

/* The size of a character as a factor for effects: the larger of height and width, 18 is 1. */
float opus_cscale_get(int id, int live)
{
    Chr *chr = (Chr *)owu_chr_hd[id];
    float height;
    float width;
    float larger;

    if (live) {
        height = MsGetChrHeight(id);
        width = MsGetChrWidth(id);
    } else {
        height = opus_fix_height(chr);
        width = EE_PROTO(int (*)(Chr *), Ch_GetThickness)(chr);
    }
    larger = height < width ? width : height;
    return larger / 18.0f;
}

/* Height and width of a character: from the battle data, or from the model */
float opus_cheight_get(int id, int live)
{
    if (live) {
        return MsGetChrHeight(id);
    }
    return opus_fix_height((Chr *)owu_chr_hd[id]);
}

float opus_cwidth_get(int id, int live)
{
    if (live) {
        return MsGetChrWidth(id);
    } else {
        return EE_PROTO(int (*)(Chr *), Ch_GetThickness)((Chr *)owu_chr_hd[id]);
    }
}

/* The width as a factor, 6 is 1. */
float opus_cwidth_scale_get(int id, int live)
{
    float width;

    if (live) {
        width = MsGetChrWidth(id);
    } else {
        width = EE_PROTO(int (*)(Chr *), Ch_GetThickness)((Chr *)owu_chr_hd[id]);
    }
    return width / 6.0f;
}

/* In a battle: does the character fly, or is the battle in water? The callers pass only the id; inBattle is what $5 holds. */
int opus_chara_center_check(int id, int inBattle) {
    if (inBattle != 0 && (MsGetChrFly(id) || MsBattleWater())) {
        return 1;
    }
    return 0;
}

void opus_clip_off_all_in_battle(void) {
    int i;

    if (MsBattleChrStart()) {
        for (i = 0; i < OP_BATTLE_HANDLES; i++) {
            if (owu_chr_hd[i] != 0) {
                Ch_EnClip((Chr *)owu_chr_hd[i], 0);
            }
        }
    }
}

void opus_clip_on_all_in_battle(void) {
    int i;

    if (MsBattleChrStart()) {
        for (i = 0; i < OP_BATTLE_HANDLES; i++) {
            if (owu_chr_hd[i] != 0) {
                Ch_EnClip((Chr *)owu_chr_hd[i], 1);
            }
        }
    }
}
