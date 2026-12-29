/* tu_315 0x294cd8-0x2967e8: medium; ~opus (config/tu_map.tsv) */
/* Interpreter of the effect scripts (opus). The main loop walks one execution list of a pool, runs every task of each
 * script slot up to its next wait through the command table, and then moves the slot by its velocity; op_effect_run.c
 * calls it for lists 0, 1 and 2. The file also has the flow, wait and float commands, the functions that start, stop
 * and find slots, and lookups of monster and weapon effect files and character sizes. */
#include "common.h"
#include "ffx/op_debug.h"
#include "ffx/opus_operand.h"
#include "ffx/opus_commands.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_sif_ext.h"
#include "opp_vu0.h"

#include "vu0.h"

extern float g_OpCameraMatrix[];
extern float g_OpScreenMatrix[];

/* Command words carry an eight-bit dispatch index and a separate bit
 * selecting the pool's command table. The other bits depend on the opcode. */
enum {
    OPUS_OPCODE_MASK = 0xFF,
    OPUS_POOL_COMMAND = 0x100,
    OPUS_GW_LOCAL = 0xA9,
    OPUS_GW_CROSS = 0xAD,
    OPUS_FLOAT_UPDATE = 0x200,
    OPUS_COMPARE_RETRY = 0x200,
    OPUS_FLOAT_OTHER = 0x400,
    OPUS_FLOAT_TWO_SLOTS = 0x800
};

#ifndef FFX_PARTIAL_EE
/* The full PAL link owns the resident dispatch tables. The regional links
 * supply their own callback slices. Unassigned opcode slots are null. */
OpusCommandHandler g_OpusCommandHandlerTable[256] = {
    [0x00] = opu_end,
    [0x01] = opu_end_all,
    [0x02] = opu_jump,
    [0x03] = opu_call,
    [0x04] = opu_ret,
    [0x05] = opu_f,
    [0x09] = opu_wait,
    [0x0A] = opu_v, [0x0B] = opu_v, [0x0C] = opu_v,
    [0x0D] = opu_v, [0x0E] = opu_v, [0x0F] = opu_v,
    [0x12] = opu_vran, [0x13] = opu_vran, [0x14] = opu_vran,
    [0x15] = opu_vran, [0x16] = opu_vran, [0x17] = opu_vran,
    [0x1A] = opu_matrix_chara,
    [0x1D] = opu_end_no,
    [0x1E] = opu_sloop,
    [0x1F] = opu_jloop,
    [0x21] = opu_mem,
    [0x22] = opu_damage,
    [0x23] = opu_alpha,
    [0x24] = ope_anm,
    [0x25] = ope_anm,
    [0x26] = opu_task,
    [0x27] = opu_tc_load,
    [0x28] = opu_clut_load,
    [0x29] = opu_texture_load,
    [0x2A] = opu_task_off,
    [0x2B] = opu_se,
    [0x2E] = opu_fu,
    [0x2F] = opu_f0,
    [0x32] = opu_unit,
    [0x33] = opu_no,
    [0x35] = opu_death,
    [0x36] = opu_v_u2,
    [0x37] = opu_vzero,
    [0x38] = opu_rgba_en,
    [0x39] = opu_camera,
    [0x3A] = ope_dbg_draw,
    [0x3C] = ope_md,
    [0x3D] = opu_dbg,
    [0x3E] = opu_fc,
    [0x3F] = opu_motion,
    [0x40] = opu_rgba,
    [0x41] = opu_motion_etc,
    [0x44] = ope_draw,
    [0x48] = opu_v_en_move,
    [0x4A] = ope_anm_sippo,
    [0x4D] = ope_flash,
    [0x4E] = opu_mimic,
    [0x4F] = opu_sys,
    [0x51] = opu_otz,
    [0x52] = opu_et_etc,
    [0x53] = opu_mfifo,
    [0x54] = opu_mdmap,
    [0x55] = opu_et_eff,
    [0x56] = opu_damage_motion,
    [0x57] = opu_nop,
    [0x5A] = ope_fin,
    [0x5C] = opu_signal,
    [0x5D] = opu_unit_en,
    [0x5F] = opu_v_en,
    [0x61] = opu_v_get,
    [0x63] = opu_length,
    [0x64] = opu_en_lock,
    [0x67] = opu_local_etc,
    [0x68] = opu_local_link,
    [0x6B] = opu_anm_etc,
    [0x6C] = opu_vibration,
    [0x6D] = opu_astatus,
    [0x6E] = opu_r_etc,
    [0x6F] = opu_md_etc,
    [0x70] = opu_level,
    [0x71] = opu_v_2d,
    [0x72] = opu_r_en,
    [0x73] = opu_s_div,
    [0x7D] = opu_unit_max,
    [0x7E] = opu_et_no,
    [0x7F] = opu_et_end,
    [0x80] = opu_unit_etc,
    [0x81] = opu_v_scale,
    [0x82] = opu_mdc_break,
    [0x83] = opu_unit_ex,
    [0x84] = opu_encount,
    [0x85] = opu_weapon_etc,
    [0x86] = opu_spl,
    [0x88] = opu_etc,
    [0x89] = opu_mdc,
    [0x8A] = opu_matrix_etc,
    [0x8C] = opu_v_etc,
    [0x8E] = opu_ground,
    [0x8F] = ope_anmm,
    [0x90] = opu_rgba_map,
    [0x92] = opu_v_lerp,
    [0x96] = ope_blur,
    [0x97] = opu_en_on,
    [0x98] = opu_v_en_bone,
    [0x99] = opu_v_en_bone,
    [0x9C] = opu_float_move,
    [0xA1] = opu_jump_etc,
    [0xA2] = opu_jump_etc2,
    [0xA4] = opu_float_cmp,
    [0xA8] = opu_ffxlight,
    [OPUS_GW_LOCAL] = opu_gw,
    [0xAA] = opu_matrix_bone,
    [0xAB] = opu_gs_etc,
    [0xAC] = opu_vran_etc,
    [OPUS_GW_CROSS] = opu_gw,
    [0xAF] = opu_gw_etc,
    [0xB0] = opu_wait_cond,
    [0xC0] = opu_ffx,
    [0xC9] = opu_en_etc,
    [0xCA] = opu_r_u,
    [0xD2] = opu_v_rev,
    [0xD3] = opu_situation,
    [0xD4] = opu_bind2,
    [0xD5] = opu_et_ovl,
    [0xD6] = opu_vr, [0xD7] = opu_vr, [0xD8] = opu_vr,
    [0xD9] = opu_vr, [0xDA] = opu_vr, [0xDB] = opu_vr,
    [0xDC] = opu_part_init,
    [0xDD] = opu_part_run,
    [0xDE] = opu_part_kill,
    [0xDF] = opu_file,
    [0xE0] = opu_v_256,
    /* The original empty stub leaves the EE return register untouched. */
    [0xE1] = (OpusCommandHandler)opu_vran_256,
    [0xF2] = opu_fin_type,
    [0xFE] = opu_dvd,
    [0xFF] = opu_world
};

/* Motion dispatch ignores the returned PC. Only the spline has a void prototype. */
OpusUpdateHandler jtbl_00373518[12] = {
    [0] = (OpusUpdateHandler)opf_normal,
    [3] = (OpusUpdateHandler)opf_cir,
    [4] = (OpusUpdateHandler)opf_sph,
    [5] = (OpusUpdateHandler)opf_cir_y,
    [6] = (OpusUpdateHandler)opf_rel,
    [7] = (OpusUpdateHandler)opf_cir2,
    [8] = (OpusUpdateHandler)opf_cir_gw,
    [9] = (OpusUpdateHandler)opf_cirz_gw,
    [10] = opf_spl_gw,
    [11] = (OpusUpdateHandler)opf_rel2
};
#endif

/* Life of a unit. A unit is one of the 0x100-byte slots of a pool (ScriptSub).
 * Start: opu_init and opu_et_unit (op_effect.c) start the first unit of an effect, opu_unit and its relatives
 *   (opu_unit.c) one that belongs to the running unit. opus_prog_on takes a free slot, opus_osu_init clears it,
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
                        goto skip; /* DEBT(GOTO): share the increment with inactive tasks. */
                    }
                } else {
                    if (word >= 0) {
                        goto skip; /* DEBT(GOTO): share the increment with inactive tasks. */
                    }
                    word &= ~OPUS_PC_SECOND_PASS;
                }
                pc = EE_GET(u16 *, word);
                goto run; /* DEBT(GOTO): dispatch follows the motion block in the ELF. */
            }
        skip:
            th->taskIndex++;
            if (th->taskIndex < OPUS_TASK_COUNT) {
                goto inner; /* DEBT(GOTO): a loop would align the task test. */
            }
        }
        if (!th->secondPass) {

            OpusParameterVector *params EE_ONLY();
            u8 *mode EE_ONLY();

            params = sub->params;
            mode = &sub->flags.mode;

            {
                u32 flags = *mode;
                u32 scale EE_ONLY() = 0x3D800000;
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
            if (opcode & OPUS_POOL_COMMAND) { /* a command of the overlay */
                pc = EE_GET(OpusCommandHandler, EE_GET(u32 *, EE_GET(OpusCallbacks *, original->callbacks)->commands)[opcode & OPUS_OPCODE_MASK])(th, pc);
            } else {
                pc = g_OpusCommandHandlerTable[opcode & OPUS_OPCODE_MASK](th, pc);
            }
        }
        if (th->yieldTicks == 0) {
            goto op_loop; /* DEBT(GOTO): the opcode read is four bytes off loop alignment. */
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
    goto skip; /* DEBT(GOTO): join the task advance after yielding. */
}

/* Runs one slot list of a pool for one tick, on a copy of the pool in the scratchpad. The list is walked twice: first the
 * tasks with a plain PC and the motion of every slot, then the tasks whose PC has OPUS_PC_SECOND_PASS. */
void opu_main_host(u16 poolIndex, u8 list)
{
    ScriptThread *th = op_spr_alloc(OPUS_THREAD_SIZE);
    OpusPool *original;

    g_OpActiveThread = th;
    original = EE_GET(OpusPool *, g_OpusPools[poolIndex]); /* the original of the copy in th->pool */
    OPP_COPY_MATRIX(th->localMatrix, g_OpCameraMatrix);
    OPP_COPY_MATRIX(th->screenMatrix, g_OpScreenMatrix);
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

/* Ends the task, with task 0 the whole unit. The first unit of a bind effect stays: it stops its tasks and comes back
 * to this command every 120 ticks. */
u16 *opu_end(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    OpEffectStatus *status;

    if (th->taskIndex == 0) {
        opusClearTasks(sub);
        status = &owu_eff_status[sub->effectIndex];
        if (EE_GET(ScriptSub *, status->sub) == sub && (status->key & OP_KEY_TYPE_MASK) == OP_KEY_BIND) {
            th->yieldTicks = 120;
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
        type = key & OP_KEY_TYPE_MASK;
        if (type == 0) {
            status->terminationSent = 1;
            DebugPrintf(g_OpuEtEndEffectTerminateFmt, key);
            MsEffectTerminate(key);
        } else {
            if (type == OP_KEY_BIND) {
                OpDebugPrintf(g_OpuEtEndBindTerminateFmt, key);
            }
            if (type == OP_KEY_BIND2) {
                OpDebugPrintf(g_OpuEtEndBind2TerminateFmt, key);
            }
            if (type == OP_KEY_WEAPON) {
                OpDebugPrintf(g_OpuEtEndWeaponTerminateFmt, key);
            }
        }
    }
    if (((s16)th->flags & OPUS_MODE_MASK) != 0) {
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
    WAIT_RANDOM = 0, WAIT_TARGET_INTERVAL = 0x1000, WAIT_FLOAT_SLOT = 0x2000,
    WAIT_CHARACTER_STATUS = 0x3000, WAIT_UNIT_END = 0x8000, WAIT_EVENT_EFFECT = 0x9000
};

/* A pending condition yields one tick and leaves the PC on the wait. */
u16 *opu_wait_cond(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);

    switch ((s16)th->flags & OPUS_MODE_MASK) {
    case WAIT_RANDOM:
        th->yieldTicks = op_irandom_p((s16)pc[1]);
        pc += 2;
        break;
    case WAIT_TARGET_INTERVAL:
        th->yieldTicks = (s16)pc[1] * opus_en_index(sub);
        pc += 2;
        break;
    case WAIT_FLOAT_SLOT:
        th->yieldTicks = *OPUS_FLOAT_AT(sub, (s16)pc[1]);
        pc += 2;
        break;
    case WAIT_CHARACTER_STATUS:
        if (opus_get_chr_status_index_by_chrno((s16)pc[1]) < 0) {
            th->yieldTicks = 1;
        } else {
            pc += 2;
        }
        break;
    case WAIT_UNIT_END:
        if (opus_no_get(&th->pool, sub, (s16)pc[1]) == EE_GET(ScriptSub *, th->pool.slots.subs)) {
            pc += 2;
        } else {
            th->yieldTicks = 1;
        }
        break;
    case WAIT_EVENT_EFFECT:
        if (g_OpEventEffect) {
            pc++;
        } else {
            th->yieldTicks = 1;
        }
        break;
    }
    return pc;
}

enum {
    FLOAT_IMMEDIATE = 0, FLOAT_COPY = 0x1000, FLOAT_SWAP = 0x2000,
    FLOAT_FROM_OTHER = 0x3000, FLOAT_TO_OTHER = 0x4000, FLOAT_NEGATE_TO_OTHER = 0x5000
};

/* Except in the immediate form, one halfword packs the byte offsets of both slots. */
u16 *opu_float_move(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *target;
    u16 flags = th->flags;
    s16 packed;
    s16 immediate;
    u8 high;
    u8 low;
    float *src;
    float *dst;
    float value;

    if (flags & OPUS_FLOAT_OTHER) {
        target = opus_no_get(&th->pool, sub, (s16)pc[1]);
        pc++;
        flags = th->flags;
    } else {
        target = sub;
    }
    packed = pc[1];
    immediate = pc[2];
    switch (flags & OPUS_MODE_MASK) {
    case FLOAT_IMMEDIATE:
        value = (float)immediate;
        *OPUS_FLOAT_AT(target, packed) = value;
        pc += 3;
        break;
    case FLOAT_COPY:
        high = packed >> 8;
        low = packed;
        *OPUS_FLOAT_AT(target, low) = *OPUS_FLOAT_AT(target, high);
        pc += 2;
        break;
    case FLOAT_SWAP:
        high = packed >> 8;
        low = packed;
        src = OPUS_FLOAT_AT(target, high);
        dst = OPUS_FLOAT_AT(target, low);
        value = *dst;
        *dst = *src;
        *src = value;
        pc += 2;
        break;
    case FLOAT_FROM_OTHER:
        high = packed >> 8;
        low = packed;
        *OPUS_FLOAT_AT(sub, low) = *OPUS_FLOAT_AT(target, high);
        pc += 2;
        break;
    case FLOAT_TO_OTHER:
        high = packed >> 8;
        low = packed;
        *OPUS_FLOAT_AT(target, high) = *OPUS_FLOAT_AT(sub, low);
        pc += 2;
        break;
    case FLOAT_NEGATE_TO_OTHER:
        low = packed;
        *OPUS_FLOAT_AT(target, low) = -*OPUS_FLOAT_AT(sub, low);
        pc += 2;
        break;
    }
    if (flags & OPUS_FLOAT_UPDATE) {
        jtbl_00373518[target->updateSelector](th, pc);
    }
    return pc;
}

enum { GW_ADD = 0, GW_SUBTRACT = 0x1000, GW_MULTIPLY = 0x2000, GW_DIVIDE = 0x3000 };

/* Both forms occupy three halfwords after skipping the optional unit ID. */
typedef struct OpusArithmetic {
    u16 opcode;
    union {
        struct { u8 result, left, right, pad; } slots;
        struct { s16 value; u8 result, left; } immediate;
    } args;
} OpusArithmetic;

/* GW_LOCAL writes back to the selected unit. GW_CROSS writes to the caller. */
u16 *opu_gw(ScriptThread *th, u16 *pc)
{
    u16 flags = th->flags;
    const OpusArithmetic *command;
    int resultOffset;
    int operandOffset;
    ScriptSub *src;
    ScriptSub *dst;
    float left;
    float right;
    float *result;

    if (flags & OPUS_FLOAT_OTHER) {
        src = opus_no_get(&th->pool, EE_GET(ScriptSub *, th->sub), (s16)pc[1]);
        flags = th->flags;
        if ((flags & OPUS_OPCODE_MASK) == OPUS_GW_LOCAL) {
            dst = src;
        } else {
            dst = EE_GET(ScriptSub *, th->sub);
        }
        pc++;
    } else {
        src = dst = EE_GET(ScriptSub *, th->sub);
    }
    command = (const OpusArithmetic *)pc;
    if (flags & OPUS_FLOAT_TWO_SLOTS) {
        resultOffset = command->args.slots.result;
        operandOffset = command->args.slots.left;
        left = *OPUS_FLOAT_AT(dst, operandOffset);
        right = *OPUS_FLOAT_AT(src, command->args.slots.right);
        result = OPUS_FLOAT_AT(dst, resultOffset);
    } else {
        right = (float)command->args.immediate.value;
        resultOffset = command->args.immediate.result;
        operandOffset = command->args.immediate.left;
        left = *OPUS_FLOAT_AT(src, operandOffset);
        result = OPUS_FLOAT_AT(dst, resultOffset);
    }
    switch (flags & OPUS_MODE_MASK) {
    case GW_ADD:
        *result = left + right;
        break;
    case GW_SUBTRACT:
        *result = left - right;
        break;
    case GW_MULTIPLY:
        *result = left * right;
        break;
    case GW_DIVIDE:
        if (right == 0.0f) {
            *result = 0.0f;
        } else {
            *result = left / right;
        }
        break;
    }
    pc += 3;
    if (flags & OPUS_FLOAT_UPDATE) {
        jtbl_00373518[dst->updateSelector](th, pc);
    }
    return pc;
}

/* An empty statement between equal returns: without it the compiler joins them into one, which the original does not do.
 * One jump to a common return at the end (goto) gives the same code. */
#define OPUS_SEPARATE_RETURN() (void)0

/* These are failure predicates. A failed test branches or waits one tick
 * and retries the same instruction. Keep the original NaN comparisons. */
enum {
    CMP_FAIL_NE = 0, CMP_FAIL_EQ = 0x1000, CMP_FAIL_LE = 0x2000,
    CMP_FAIL_LT = 0x3000, CMP_FAIL_GE = 0x4000, CMP_FAIL_GT = 0x5000
};

/* Compares two float slots, or a slot and an immediate. The result decides between the next instruction and a jump by
 * the offset in the second halfword, which counts from the start of the instruction. */
u16 *opu_float_cmp(ScriptThread *th, u16 *pc)
{
    int flags = th->flags;
    u16 *start = pc;
    ScriptSub *sub;
    int step; /* length of the instruction without the slot number, in bytes */
    float left;
    float right;

    if (flags & OPUS_FLOAT_OTHER) {
        s16 no = pc[2];

        pc++;
        sub = opus_no_get(&th->pool, EE_GET(ScriptSub *, th->sub), no);
        flags = th->flags;
    } else {
        sub = EE_GET(ScriptSub *, th->sub);
    }
    if (flags & OPUS_FLOAT_TWO_SLOTS) {
        step = 6;
        left = *OPUS_FLOAT_AT(sub, ((u8 *)pc)[4]);
        right = *OPUS_FLOAT_AT(sub, ((u8 *)pc)[5]);
    } else {
        step = 8;
        right = (float)(s16)pc[3];
        left = *OPUS_FLOAT_AT(sub, pc[2]);
    }
    switch (flags & OPUS_MODE_MASK) {
    case CMP_FAIL_NE:
        if (left != right) {
            break;
        }
        return (u16 *)((u8 *)pc + step);
    case CMP_FAIL_EQ:
        if (left == right) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_FAIL_LE:
        if (left <= right) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_FAIL_LT:
        if (left < right) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_FAIL_GE:
        if (left >= right) {
            break;
        }
        OPUS_SEPARATE_RETURN();
        return (u16 *)((u8 *)pc + step);
    case CMP_FAIL_GT:
        if (left > right) {
            break;
        }
        return (u16 *)((u8 *)pc + step);
    }
    {
        int moved = flags & OPUS_FLOAT_OTHER;

        if (flags & OPUS_COMPARE_RETRY) {
            th->yieldTicks = 1;
            if (moved) {
                return pc - 1;
            }
            return pc;
        }
    }
    pc = opusJumpAt(start, 1);
    return pc;
}

int MsGetDamageInfo(int effectKey, int characterId, int *outA, int *outB, int *outC);

enum {
    GW_TARGET_COUNT = 0, GW_ADD_RANDOM = 0x1000, GW_DAMAGE = 0x2000,
    GW_CHOICE = 0x3000, GW_CLAMP = 0x4000
};

/* More operations on one float slot. */
u16 *opu_gw_etc(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    s32 op = (s16)th->flags & OPUS_MODE_MASK;
    OpEffectStatus *status = &owu_eff_status[sub->effectIndex];
    s32 offset = ((u8 *)pc)[2];
    float *destination = OPUS_FLOAT_AT(sub, offset);
    s32 result;
    float value;
    float lower;
    float range; /* random range or upper clamp bound */

    switch (op) {
    case GW_TARGET_COUNT: {
        offset = status->targetCount;
        pc += 2;
        *destination = (float)offset;
        break;
    }
    case GW_ADD_RANDOM: {
        range = (float)(s16)pc[2];
        pc += 3;
        *destination += op_random(range * (1.0f / 256.0f));
        break;
    }
    case GW_DAMAGE:
    case GW_CHOICE:
        if (op == GW_DAMAGE) {
            result = MsGetDamageInfo(status->key, sub->characterId, 0, 0, 0);
            pc += 2;
        } else {
            u8 *choices = (u8 *)pc + (s16)pc[2];
            s16 count = *(s16 *)choices;
            s16 index = op_irandom_p(count);
            if (index >= count) {
                index = count - 1;
            }
            pc += 3;
            choices += (index + 1) * 2;
            result = *(s16 *)choices;
        }
        *destination = (float)result;
        break;
    case GW_CLAMP:
        value = *destination;
        lower = (s16)pc[2];
        range = (s16)pc[3];
        if (value < lower) {
            value = lower;
        }
        if (value > range) {
            value = range;
        }
        *destination = value;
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
            goto found_slot; /* DEBT(GOTO): skip the full-list return with the entry address live. */
        }
    }
    return -1;
found_slot:
    for (slot = 0; slot < last; slot++) {
        if (opusSlotAt(pool, slot)->tasks[0] == 0) {
            goto found_blk; /* DEBT(GOTO): skip the no-slot return without a second bounds test. */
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
    /* DEBT(GOTO): all three scans enter one compaction with the matched cursor. */
    entry = EE_GET(s16 *, current->slots.lists[OPUS_LIST_AFTER]);
    while ((value = *entry) >= 0) {
        if (value == slot) {
            goto found;
        }
        entry++;
    }
    entry = EE_GET(s16 *, current->slots.lists[OPUS_LIST_BEFORE]);
    while ((value = *entry) >= 0) {
        if (value == slot) {
            goto found;
        }
        entry++;
    }
    entry = EE_GET(s16 *, current->slots.lists[OPUS_LIST_BATTLE]);
    while ((value = *entry) >= 0) {
        if (value == slot) {
            goto found;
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
        slots = &EE_GET(OpusPool *, g_OpusPools[OP_POOL_RESIDENT])->slots;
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
    for (i = 0; i < OP_MONSTER_COUNT; i++) {
        if (EE_GET(struct Oef2Hdr *, g_OpusHandlePool.resources[i]) == effect) {
            return i;
        }
    }
    return -1;
}

enum { OP_MONSTER_TEXTURE_BASE = 0x3F40, OP_MONSTER_CLUT_BASE = 0x3FC0 };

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
        if (i >= OP_MONSTER_TEX_SLOTS) {
            break;
        }
    }
    return ((i << 6) + OP_MONSTER_TEXTURE_BASE) & 0xFFC0;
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
        if (i >= OP_MONSTER_TEX_SLOTS) {
            break;
        }
    }
    return ((i << 3) + OP_MONSTER_CLUT_BASE) & 0xFFF8;
}

/* The effect files of the four weapons: place of a file, place and file by character */
int opus_get_weapon_index(struct Oef2Hdr *effect) {
    int i;

    for (i = 0; i < OP_WEAPON_COUNT; i++) {
        if (EE_GET(struct Oef2Hdr *, g_OpusHandlePool.weapon[i]) == effect) {
            return i;
        }
    }
    return -1;
}

int opus_get_weapon_index_by_chrid(int characterId) {
    int i;

    for (i = 0; i < OP_WEAPON_COUNT; i++) {
        if (g_OpusHandlePool.flags[i] == characterId) {
            return i;
        }
    }
    return -1;
}

struct Oef2Hdr *opus_get_weapon_a_by_chrid(int characterId) {
    int i;

    for (i = 0; i < OP_WEAPON_COUNT; i++) {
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

float opus_cscale_get(int id, int inBattle)
{
    Chr *chr = (Chr *)owu_chr_hd[id];
    float height;
    float width;
    float larger;

    if (inBattle) {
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
float opus_cheight_get(int id, int inBattle)
{
    if (inBattle) {
        return MsGetChrHeight(id);
    }
    return opus_fix_height((Chr *)owu_chr_hd[id]);
}

float opus_cwidth_get(int id, int inBattle)
{
    if (inBattle) {
        return MsGetChrWidth(id);
    } else {
        return EE_PROTO(int (*)(Chr *), Ch_GetThickness)((Chr *)owu_chr_hd[id]);
    }
}

float opus_cwidth_scale_get(int id, int inBattle)
{
    float width;

    if (inBattle) {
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
