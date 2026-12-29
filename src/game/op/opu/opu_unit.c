/* tu_319 0x2a0820-0x2a2220: medium; ~opu (config/tu_map.tsv) */
/* Commands of the effect scripts, called by opu_main_host in opus.c. They create script units, one per target
 * if wanted, and extra tasks in a unit; choose the motion type of a unit or move it along a spline; and start a shape
 * animation, a trail of shapes along its past positions, an animation list or a full-screen flash. The last group
 * sets the color of a unit and of the map with its background color, which can be restored. Nothing calls func_002A08D0. */
#include "common.h"
#include "ffx/opus_operand.h"
#include "ffx/op_trail.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_light.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_packed_resource.h"
#include "opu_vu0.h"

VU0_CHECK_OFFSET(ScriptSub, params, 0x30);
VU0_CHECK_OFFSET(AnimWork, finishArgs, 0x40);

/* Half a tick in the duration of a shape frame, which counts 512ths of a tick of the script */
enum { SHAPE_TICK = 0x100 };

/* yiRenderEnable, yiRenderDisable */
enum { MAP_DRAW = 1, MAP_COLOR_SCALE = 4 };

/* yiSetRenderParam: how yiPalette_Update changes the palettes of the map */
enum { MAP_PALETTE_HSV = 4, MAP_PALETTE_MUL_ADD = 8 };

/* A free unit of the pool as a copy of parent, with pc as its first task, in one of the execution lists. NULL if no unit is free. */
ScriptSub *opus_osu_set(OpusPool *pool, ScriptSub *parent, u16 *pc, int list)
{
    int slot = opus_prog_on(pool, list);
    ScriptSub *unit;

    if (slot < 0) {
        return 0;
    }
    unit = &EE_GET(ScriptSub *, pool->slots.subs)[slot];
    opus_osu_init(unit);
    opus_osu_copy(pool, unit, parent);
    unit->serial = pool->slots.serial;
    if ((u16)++pool->slots.serial > 0xFFEF) {
        pool->slots.serial = -0x8000;
    }
    unit->tasks[0] = EE_PUT(pc);
    return unit;
}

void func_002A08D0(void) {
}

/* Starts a unit at the jump target. In a paused tick the result is the thread itself, which later commands may write to. */
u16 *opu_unit(ScriptThread *th, u16 *pc)
{
    OpusPool *pool;
    ScriptSub *parent;
    ScriptSub *unit;
    int serial;

    if (th->updatesPaused != 0) {
        th->result.self = EE_PUT(th);
        return pc + 2;
    }
    pool = &th->pool;
    parent = EE_GET(ScriptSub *, th->sub);
    unit = &EE_GET(ScriptSub *, th->pool.slots.subs)[opus_prog_on(pool, (th->flags & 0x3000) >> 12)];
    opus_osu_init(unit);
    opus_osu_copy(pool, unit, parent);
    unit->serial = (u16)th->pool.slots.serial;
    serial = (u16)th->pool.slots.serial + 1;
    th->pool.slots.serial = serial;
    if ((u16)serial > 0xFFEF) {
        th->pool.slots.serial = -0x8000;
    }
    unit->tasks[0] = EE_PUT(opusJumpAt(pc, 1));
    th->result.unit = EE_PUT(unit);
    return pc + 2;
}

enum {
    UNIT_PER_TARGET = 0,            /* one for each target of the effect, serials in a row from a multiple of 16 */
    UNIT_RELATIVE_SERIAL = 0x4000   /* one, its serial relative to that of this unit */
};

/* Starts units whose serials follow a rule. */
u16 *opu_unit_en(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    OpEffectStatus *effect = &owu_eff_status[sub->effectIndex];
    u16 firstSerial;
    int i;
    u8 target;
    ScriptSub *unit;

    switch ((s16)th->flags & 0xC000) {
    case UNIT_PER_TARGET:
        firstSerial = (th->pool.slots.serial + 0x10) & 0xFFF0;
        if (firstSerial > 0xFF7F) {
            firstSerial = 0x8000;
        }
        for (i = 0; i < effect->targetCount; i++) {
            opu_unit(th, pc);
            unit = EE_GET(ScriptSub *, th->result.unit);
            target = effect->targets[i];
            unit->serial = firstSerial + i;
            unit->characterId = target;
        }
        th->pool.slots.serial = firstSerial + 0x10;
        pc += 2;
        break;
    case UNIT_RELATIVE_SERIAL:
        opu_unit(th, pc);
        unit = EE_GET(ScriptSub *, th->result.unit);
        unit->serial = sub->serial + pc[2];
        pc += 3;
        break;
    }
    return pc;
}

/* Script parameters are signed halfwords expanded into two float vectors. */
typedef struct {
    s16 xyz[3];
    s16 w;
} OpuPackedParameter;

typedef struct {
    u16 opcode;
    s16 table;
    s16 entry;
} OpuEffectStart;

typedef struct {
    u16 opcode;
    s16 serial;
    union {
        s16 jump;
        s16 fieldOffset;
    } operand;
} OpuSlotCommand;

typedef struct {
    u16 opcode;
    s16 slotOffset;
    u16 task;
    s16 jump;
} OpuTaskRedirect;

typedef struct {
    u16 opcode;
    u8 selector;
    u8 pad;
    OpusMotionOperands operands;
} OpuMotionCommand;

/* opu_unit, then both parameter vectors from the packed table at the second jump target */
u16 *opu_unit_ex(ScriptThread *th, u16 *pc)
{
    OpuPackedParameter *packed;
    ScriptSub *unit;

    if ((th->flags & 0xF00) == 0) {
        opu_unit(th, pc);
        packed = (OpuPackedParameter *)opusJumpAt(pc, 2);
        unit = EE_GET(ScriptSub *, th->result.unit);
        pc += 3;
        unit->params[0].xyz[0] = packed[0].xyz[0];
        unit->params[0].xyz[1] = packed[0].xyz[1];
        unit->params[0].xyz[2] = packed[0].xyz[2];
        unit->params[0].w = packed[0].w;
        unit->params[1].xyz[0] = packed[1].xyz[0];
        unit->params[1].xyz[1] = packed[1].xyz[1];
        unit->params[1].xyz[2] = packed[1].xyz[2];
        unit->params[1].w = packed[1].w;
    }
    return pc;
}

/* Starts a task of this unit at the jump target, in the task slot of the flags. 0 takes the first free slot from 1 on. */
u16 *opu_task(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    u32 secondPass = (th->flags & 0x8000) ? OPUS_PC_SECOND_PASS : 0;
    u8 task = (th->flags & 0x3000) >> 12;

    if (task == 0) {
        for (task = 1; task < OPUS_TASK_COUNT; task++) {
            if (sub->tasks[task] == 0) {
                goto found; /* goto: to the store of the other arm; with a break and a test behind the loop 23 instructions off */
            }
        }
    } else {
found:
        sub->tasks[task] = EE_PUT(opusJumpAt(pc, 1)) | secondPass;
        sub->waitTicks[task] = 0;
    }
    return pc + 2;
}

/* Stops one task, or with 0 all tasks but the first */
u16 *opu_task_off(ScriptThread *th, u16 *pc) {
    u16 task = th->flags >> 12;
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);

    if (task == 0) {
        sub->tasks[3] = 0;
        sub->tasks[2] = 0;
        sub->tasks[1] = 0;
    } else {
        sub->tasks[task] = 0;
    }
    return pc + 1;
}

enum {
    ET_EFF_START = 0,        /* table and entry of its script */
    ET_EFF_SIGNAL = 0x1000,  /* op_et_eff_send_signal without a signal */
    ET_EFF_OFF = 0x2000      /* op_et_eff_off_signal */
};

/* An effect of the current battle file with the key -2. */
u16 *opu_et_eff(ScriptThread *th, u16 *pc)
{
    int unused[4]; /* DEBT(PADDING): the original frame has 16 more bytes */
    OpuEffectStart *start = (OpuEffectStart *)pc;

    switch ((s16)th->flags & OPUS_OP_VARIANT) {
    case ET_EFF_START:
        opu_et_unit(EE_GET(struct Oef2Hdr *, g_OpusHandlePool.cur), start->table, start->entry, -2);
        pc += 3;
        break;
    case ET_EFF_SIGNAL:
        op_et_eff_send_signal(-2, 0);
        pc += 2;
        break;
    case ET_EFF_OFF:
        op_et_eff_off_signal(-2);
        pc += 1;
        break;
    }
    return pc;
}

enum {
    UNIT_JUMP_IF_FOUND = 0,        /* jump if another unit has the serial */
    UNIT_TO_SECOND_LIST = 0x1000,  /* move this unit from the first execution list to the second */
    UNIT_STORE_SLOT = 0x2000,      /* store the own slot number in a field of another unit */
    UNIT_REDIRECT_TASK = 0x3000,   /* let a task of the unit whose slot number stands in a field go on elsewhere */
    UNIT_SET_CALLBACK = 0x4000,    /* when the timed callback of the pool runs */
    UNIT_WOT_TRIGGER = 0x5000      /* op_wot_triger */
};

/* opus_no_get gives slot 0 if there is no unit with the serial, so UNIT_JUMP_IF_FOUND compares serial 0 once more. The operand of
 * UNIT_SET_CALLBACK chooses op_func_before_ot (0), _after_ot3d (1), _before_wot (2) or _final (3). */
u16 *opu_unit_etc(ScriptThread *th, u16 *pc)
{
    OpusPool *pool = &th->pool;
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    s16 flags = th->flags;
    ScriptSub *other;
    int operand; /* one variable for the operands of all cases */

    switch (flags & OPUS_OP_VARIANT) {
    case UNIT_JUMP_IF_FOUND: {
        OpuSlotCommand *cmd = (OpuSlotCommand *)pc;
        int id = cmd->serial;

        operand = cmd->operand.jump;
        other = opus_no_get(pool, sub, id);
        if (other == EE_GET(ScriptSub *, pool->slots.subs)) {
            if (id != 0) {
                pc += 3;
            } else if (sub == other) {
                pc += 3;
            } else if (other->serial == 0) {
                pc = OPUS_HALFWORDS_AT(pc, operand);
                break;
            } else {
                pc += 3;
            }
        } else {
            if (sub != other) {
                pc = OPUS_HALFWORDS_AT(pc, operand);
            } else {
                pc += 3;
            }
        }
        break;
    }
    case UNIT_TO_SECOND_LIST: {
        ScriptSub *first = EE_GET(ScriptSub *, pool->slots.subs);
        s16 *list = EE_GET(s16 *, pool->slots.lists[0]);
        int self = (s16)(sub - first);
        int slot = *list;

        if (slot >= 0) {
            pc += 1;
            do {
                if (slot == self) {
                    goto case1_found; /* goto: the loop left with a test behind it is 8 instructions off */
                }
                slot = *++list;
            } while (slot >= 0);
            return pc;
        }
        pc += 1;
        break;
    case1_found:
        opus_prog_off(pool, slot);
        opus_prog_on_id(pool, slot, 1);
        th->yieldTicks = 1;
        th->taskIndex = 0;
        th->listCursor--;
        break;
    }
    case UNIT_STORE_SLOT: {
        OpuSlotCommand *cmd = (OpuSlotCommand *)pc;

        other = opus_no_get(pool, sub, cmd->serial);
        operand = cmd->operand.fieldOffset;
        *OPUS_HALFWORDS_AT(other, operand) = (u16)th->slotIndex;
        pc += 3;
        break;
    }
    case UNIT_REDIRECT_TASK: {
        OpuTaskRedirect *redirect = (OpuTaskRedirect *)pc;

        operand = redirect->slotOffset;
        operand = (s16)*OPUS_HALFWORDS_AT(sub, operand); /* slot number, then the task */
        if (operand != 0) {
            u32 next; /* the PC as a task stores it, with its OPUS_PC_SECOND_PASS */

            other = EE_GET(ScriptSub *, pool->slots.subs) + operand;
            operand = redirect->task & (OPUS_TASK_COUNT - 1);
            next = other->tasks[operand] & OPUS_PC_SECOND_PASS;
            next = EE_PUT(pc) + next + redirect->jump;
            other->tasks[operand] = next;
            other->waitTicks[operand] = 1;
        }
        pc += 4;
        break;
    }
    case UNIT_SET_CALLBACK: {
        OpTimedHandler callback = EE_GET(OpTimedHandler, EE_GET(OpusCallbacks *, pool->callbacks)->timed);
        operand = (s16)pc[1];

        if (operand == 0) {
            op_func_before_ot_set(callback, 0, 0, 1);
        }
        if (operand == 1) {
            op_func_after_ot3d_set(callback, 0, 0, 1);
        }
        if (operand == 2) {
            op_func_before_wot_set(callback, 0, 0, 1);
        }
        if (operand == 3) {
            op_func_final_set(callback, 0, 0, 1);
        }
        pc += 2;
        break;
    }
    case UNIT_WOT_TRIGGER:
        {
            u32 trigger = th->flags & 0x800;
            trigger <<= 16;
            op_wot_triger(trigger >> 16);
        }
        pc += 1;
        break;
    }
    return pc;
}

/* Selects how the unit moves (updateSelector) and the two operands of that motion. Some motions start at the position of now. */
u16 *ope_fin(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    int mode;
    OpuMotionCommand *motion = (OpuMotionCommand *)pc;

    sub->updateSelector = motion->selector;
    mode = sub->updateSelector;
    sub->motion.id[0] = motion->operands.id[0];
    sub->motion.id[1] = motion->operands.id[1];
    switch (mode) {
    case OPUS_MOVE_CIRCLE:
    case OPUS_MOVE_CIRCLE_Z:
        sub->params[1].xyz[0] = sub->pos[0] * OPU_POS_UNITS;
        sub->params[1].xyz[1] = sub->pos[1] * OPU_POS_UNITS;
        sub->params[1].xyz[2] = sub->pos[2] * OPU_POS_UNITS;
        break;
    case OPUS_MOVE_TO_UNIT:
        sub->interpolationStartX = sub->pos[0];
        sub->params[1].xyz[1] = sub->pos[1];
        sub->params[1].xyz[2] = sub->pos[2];
        break;
    }
    return pc + 4;
}

void op_vector_m_to(float *a, void *b, void *c);

typedef struct {
    u16 opcode;
    s16 count;
    s16 serialsOffset;
    s16 mode;
} OpuSplineBuild;

typedef struct {
    u16 opcode;
    s16 source;
    s16 scale;
} OpuSplineSample;

enum {
    SPLINE_BUILD = 0,           /* through the units of a list */
    SPLINE_MOVE = 0x1000,       /* go to the point params[1].w / 256 of it */
    SPLINE_MOVE_TURN = 0x2000,  /* the same, and turn along the curve */
    SPLINE_FOLLOW = 0x3000      /* do it on every tick */
};

/* Moves the unit along a spline. The points of SPLINE_BUILD: with mode 0 the parameters of the units, 16 to a unit of length,
 * else their positions. */
u16 *opu_spl(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    OpuSplBuf *spline;
    s16 i;

    switch ((s16)th->flags & OPUS_OP_VARIANT) {
    case SPLINE_BUILD: {
        const OpuSplineBuild *cmd = (const OpuSplineBuild *)pc;
        OpuSplBuf *created;
        s16 count;
        s16 mode;
        s16 *serials;
        OpuSplinePoint *point;

        count = cmd->count;
        op_free(EE_GET(void *, th->pool.heap), EE_GET(void *, sub->work.ptr));
        created = op_malloc(EE_GET(void *, th->pool.heap), sizeof(OpuSplBuf) + count * (sizeof(OpuSplinePoint) + 4 * sizeof(float)));
        sub->work.spline = EE_PUT(created);
        spline = created;
        spline->count = count;
        spline->path.points = EE_PUT((OpuSplinePoint *)(spline + 1));
        spline->table = EE_PUT((float *)(EE_GET(OpuSplinePoint *, spline->path.points) + count));
        point = EE_GET(OpuSplinePoint *, spline->path.points);
        serials = (s16 *)((u8 *)pc + cmd->serialsOffset);
        mode = cmd->mode;
        for (i = 0; i < count; i++, serials++) {
            ScriptSub *source = opus_no_get(&th->pool, sub, *serials);
            if (mode == 0) {
                point->x = source->params[1].xyz[0];
                point->y = source->params[1].xyz[1];
                point->z = source->params[1].xyz[2];
            } else {
                point->x = source->pos[0];
                point->y = source->pos[1];
                point->z = source->pos[2];
            }
            point++;
        }
        pc += 4;
        op_spline_xyz_table(EE_GET(float *, created->table), EE_GET(float *, created->path.values), count);
        if (mode == 0) {
            created->local = 1;
        } else {
            created->local = 0;
        }
        break;
    }
    case SPLINE_MOVE: {
        const OpuSplineSample *cmd = (const OpuSplineSample *)pc;
        ScriptSub *source;
        i = cmd->source;
        if (i != 0) {
            source = opus_no_get(&th->pool, sub, i);
        } else {
            source = sub;
        }
        spline = EE_GET(struct OpuSplBuf *, source->work.spline);
        op_spline_xyz(th->result.values[0], sub->params[1].w * (1.0f / OPU_FACTOR_ONE), EE_GET(float *, spline->path.values), EE_GET(float *, spline->table),
            spline->count);
        if (cmd->scale == 0) {
            op_xyz_scale(sub->params[1].xyz, th->result.values[0], 1.0f);
        } else {
            op_xyz_scale(sub->params[1].xyz, th->result.values[0], OPU_POS_UNITS);
        }
        op_xyz_scale(sub->pos, sub->params[1].xyz, 1.0f / OPU_POS_UNITS);
        pc += 3;
        break;
    }
    case SPLINE_MOVE_TURN: {
        const OpuSplineSample *cmd = (const OpuSplineSample *)pc;
        ScriptSub *source;
        float position;
        i = cmd->source;
        if (i != 0) {
            source = opus_no_get(&th->pool, sub, i);
        } else {
            source = sub;
        }
        spline = EE_GET(struct OpuSplBuf *, source->work.spline);
        position = sub->params[1].w;
        op_spline_xyz(th->result.values[0], position * (1.0f / OPU_FACTOR_ONE), EE_GET(float *, spline->path.values), EE_GET(float *, spline->table),
            spline->count);
        if (sub->velocity[1].w == 0.0f) {
            position += 0.000001f;
        } else {
            position += sub->velocity[1].w;
        }
        op_spline_xyz(th->result.values[1], position * (1.0f / OPU_FACTOR_ONE), EE_GET(float *, spline->path.values), EE_GET(float *, spline->table),
            spline->count);
        if (cmd->scale == 0) {
            op_xyz_scale(sub->params[1].xyz, th->result.values[0], 1.0f);
        } else {
            op_xyz_scale(sub->params[1].xyz, th->result.values[0], OPU_POS_UNITS);
            op_xyz_scale(th->result.values[1], th->result.values[1], OPU_POS_UNITS);
        }
        op_xyz_scale(sub->pos, sub->params[1].xyz, 1.0f / OPU_POS_UNITS);
        op_xyz_scale(th->result.values[1], th->result.values[1], 1.0f / OPU_POS_UNITS);
        op_vector_m_to(th->workMatrix.values[0], sub->pos, th->result.values[1]);
        op_mul_m(sub->data.localMatrix, th->localMatrix, th->workMatrix.values);
        pc += 3;
        break;
    }
    case SPLINE_FOLLOW:
        sub->updateSelector = OPUS_MOVE_SPLINE;
        sub->motion.id[0] = pc[1];
        sub->motion.id[1] = pc[2];
        pc += 3;
        break;
    }
    return pc;
}

/* Draws the unit as a shape animation, see opp_anm */
u16 *ope_anm(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ShapeAnimation *animation = (ShapeAnimation *)op_oef2_a_get(EE_GET(struct Oef2Hdr *, th->pool.resources[sub->resourceIndex].effect), OEF2_TABLE_MODELS, pc[1]);

    sub->drawSelector = OPUS_SHAPE_DRAW;
    sub->data.draw.flags = OPP_SHAPE_DEFAULT_FLAGS;
    sub->data.draw.mode.alphaBlend = OPU_ALPHA_ADD;
    sub->data.draw.playback.anim.animation = EE_PUT(animation);
    sub->data.draw.playback.anim.scale = OPU_FACTOR_ONE;
    sub->data.draw.playback.anim.rotation = 0;
    sub->data.draw.params.word = 0;
    {
        u8 *modes = sub->scratch.ub;
        modes[0] = ((s16)th->flags & 0xE000) >> 13;
        modes[1] = (th->flags & 0xE00) >> 9;
        modes[2] = *(u8 *)&th->flags - 0x24; /* the opcode: one command without and one with rotation by params[0] */
    }
    opus_draw_on(&th->pool.slots, th->slotIndex);
    sub->data.draw.playback.anim.current = EE_PUT(animation->frames);
    sub->data.draw.playback.anim.packet = EE_PUT((OpShapePacket *)(animation->frames[0].offset + (sptr)animation));
    /* the first update uses up the delay and goes on to frame 0 */
    sub->data.draw.playback.anim.index = 0xFFFF;
    sub->data.draw.playback.anim.delay = OPP_FRAME_TICKS;
    sub->data.draw.playback.anim.tick = OPP_FRAME_TICKS;
    return pc + 2;
}

enum {
    ANM_REPEAT = 0,
    ANM_SCALE_ROTATION = 0x1000,  /* from fields of the unit */
    ANM_DEPTH_BIAS = 0x2000,
    ANM_TABLE_INDEX = 0x3000      /* index in the ordering table */
};

/* Settings of a shape animation. */
u16 *opu_anm_etc(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    u16 flags = th->flags;
    int scaleOffset;
    int rotationOffset;
    s16 depthBias;
    float value;

    switch ((s16)th->flags & OPUS_OP_VARIANT) {
    case ANM_REPEAT:
        sub->data.draw.flags |= OPP_SHAPE_REPEAT;
        pc += 1;
        break;
    case ANM_SCALE_ROTATION:
        scaleOffset = ((u8 *)pc)[2];
        rotationOffset = ((u8 *)pc)[3];
        if (scaleOffset != 0) {
            value = *OPUS_FLOAT_AT(sub, scaleOffset);
            sub->data.draw.playback.anim.scale = value;
        }
        if (rotationOffset != 0) {
            float rotation = *OPUS_FLOAT_AT(sub, rotationOffset);

            sub->data.draw.playback.anim.rotation = rotation;
        }
        pc += 3;
        break;
    case ANM_DEPTH_BIAS:
        depthBias = pc[1];
        if (flags & 0x200) {
            value = depthBias;
            depthBias = value * opus_cwidth_scale_get(sub->characterId, th->inBattle);
        }
        sub->data.draw.params.half[1] = depthBias;
        pc += 2;
        break;
    case ANM_TABLE_INDEX:
        sub->data.draw.params.half[0] = pc[1];
        pc += 2;
        break;
    }
    return pc;
}

/* 0x1000: index of the shape in the ordering table, otherwise its depth bias */
u16 *opu_otz(ScriptThread *th, u16 *pc) {
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    s16 value = pc[1];

    if (th->flags & 0x1000) {
        sub->data.draw.params.half[0] = value;
    } else {
        sub->data.draw.params.half[1] = value;
    }
    return pc + 2;
}

/* ALPHA register for the unit, the low byte the blend mode and the high byte the fixed alpha */
u16 *opu_alpha(ScriptThread *th, u16 *pc) {
    EE_GET(ScriptSub *, th->sub)->data.draw.mode.alphaBlend = pc[1];
    return pc + 2;
}

void ope_flash_final(void *slot, void *command);

enum {
    FLASH_EVERY_TICK = 0,
    FLASH_NOW = 0x1000,     /* once */
    FLASH_AT_END = 0x2000   /* once, through op_func_final_set */
};

/* Full-screen flash in the colour of the unit. */
u16 *ope_flash(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);

    sub->scratch.operands[0] = pc[1];
    switch ((s16)th->flags & OPUS_OP_VARIANT) {
    case FLASH_EVERY_TICK:
        sub->drawSelector = OPUS_FLASH_DRAW;
        opus_draw_on(&th->pool.slots, th->slotIndex);
        break;
    case FLASH_NOW: {
        u32 rgba;
        u32 blend;
        u32 color;
        OPU_PACK_COLOR(rgba, sub);
        blend = ((u8 *)pc)[2];
        MIPS_COPY_REG(color, rgba);
        op_flash_path3(color, blend, ((u8 *)pc)[3]);
        break;
    }
    case FLASH_AT_END:
        op_func_final_set(ope_flash_final, sub, pc, 1);
        break;
    }
    return pc + 2;
}

/* The flash of FLASH_AT_END, command is the script command itself */
void ope_flash_final(void *slot, void *command)
{
    ScriptSub *sub = slot;
    u8 *params = command;
    u32 rgba;
    u32 fix;
    u32 color;
    OPU_PACK_COLOR(rgba, sub);
    fix = params[3];
    MIPS_COPY_REG(color, rgba);
    op_flash_path3(color, params[2], fix);
}

enum {
    ANM_TRAIL = 0,      /* opp_anm_sippo */
    ANM_DRIP = 0x1000   /* opp_anm_yodare, with a second set of points */
};

/* Draws a shape animation as a trail along the last positions. Behind the points stands a table with the packet of the animation for
 * each half tick. */
u16 *ope_anm_sippo(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ShapeAnimation *animation = op_oef2_a_get(EE_GET(struct Oef2Hdr *, th->pool.resources[sub->resourceIndex].effect), OEF2_TABLE_MODELS, pc[1]);
    int i;
    int count;
    int copySize;
    int fifoSize;
    u8 *cursor;

    opus_draw_on(&th->pool.slots, th->slotIndex);
    sub->data.draw.flags = OPP_SHAPE_DEFAULT_FLAGS;
    sub->data.draw.mode.alphaBlend = OPU_ALPHA_ADD;
    sub->data.draw.params.word = 0;
    sub->data.draw.playback.yodare.count = 0;

    {
        ShapeFrame *frame = animation->frames;
        ShapeFrame *frames = frame;
        int ticks = 0;
        int tableSize;

        for (i = 0; i < animation->packetCount; i++) {
            ticks += frame->duration;
            frame++;
        }
        ticks /= SHAPE_TICK;
        sub->data.draw.playback.yodare.count = ticks;
        tableSize = (ticks * (int)sizeof(DISC_WORD(OpShapePacket *)) + 0xF) & 0x7FFFFFF0;
        count = (s16)pc[2];
        copySize = count * (int)sizeof(OpFifoPoint);
        fifoSize = copySize + sizeof(OpPointFifo);
        if ((th->flags & ANM_DRIP) == 0) {
            copySize = 0;
        }
        sub->work.fifo = EE_PUT(op_malloc(EE_GET(void *, th->pool.heap), fifoSize + tableSize + copySize));
        op_mfifo_init(EE_GET(struct OpPointFifo *, sub->work.fifo), 0, OP_FIFO_TRACK_DISTANCE | 1, count);
        {
            u8 *base = EE_GET(u8 *, sub->work.bytes);
            frame = frames;
            i = 0;
            cursor = (base + fifoSize) + copySize;
            sub->data.draw.playback.yodare.packets = EE_PUT(cursor);
            for (; i < animation->packetCount; i++) {
                OpShapePacket *packet = shapePacketAt(animation, frame->offset);
                int tick;
                for (tick = 0; tick < frame->duration; tick += SHAPE_TICK) {
                    *(DISC_WORD(OpShapePacket *) *)cursor = EE_PUT(packet);
                    cursor += sizeof(DISC_WORD(OpShapePacket *));
                }
                frame++;
            }
        }
    }

    switch (th->flags & OPUS_OP_VARIANT) {
    case ANM_TRAIL:
        sub->drawSelector = OPUS_SHAPE_TRAIL_DRAW;
        pc += 3;
        break;
    case ANM_DRIP: {
        u8 *base;
        sub->drawSelector = OPUS_SHAPE_DRIP_DRAW;
        op_mfifo_reset_data(EE_GET(struct OpPointFifo *, sub->work.fifo), sub->pos, 0);
        base = EE_GET(u8 *, sub->work.bytes);
        cursor = base + fifoSize;
        for (i = 0; i < count; i++) {
            *(u_long128 *)cursor = *(u_long128 *)sub->pos;
            cursor += sizeof(u_long128);
        }
        sub->scratch.operands[0] = pc[3];
        sub->scratch.operands[1] = pc[4];
#if !(defined(FFX_TARGET_JP) || defined(FFX_TARGET_OPM) || defined(FFX_TARGET_EUDEMO) || defined(FFX_TARGET_EUBETA))
        if (owu_chr_drawoff_back[sub->characterId] & sub->flags.drawOffMask) {
            sub->flags.events |= 1;
        }
#endif
        pc += 5;
        break;
    }
    }
    return pc;
}

enum {
    ANMM_LIST = 0,              /* make the list */
    ANMM_START = 0x1000,        /* start one */
    ANMM_START_OTHER = 0x2000   /* start one in the list of another unit */
};

/* Small animations in a list of the unit. */
u16 *ope_anmm(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *origin = sub;
    OppAnimList *list;
    AnimWork *entry HOST_ONLY(= 0);
    s32 step;

    switch (th->flags & 0x7000) {
    case ANMM_LIST: {
        u16 count;

        sub->drawSelector = OPUS_ANIM_LIST_DRAW;
        count = pc[1];
        {
            OppAnimList *created = op_malloc(EE_GET(void *, th->pool.heap), count * sizeof(AnimWork) + sizeof(OppAnimList) + sizeof(AnimWork));
            sub->work.animations = EE_PUT(created);
            list = created;
        }
        list->count = count;
        entry = list->entries;
        list->writeCursor = 0;
        list->drawParams.half[0] = sub->data.draw.params.half[0];
        list->drawParams.half[1] = sub->data.draw.params.half[1];
        list->color.word = sub->data.draw.color.word;
        sub->scratch.animations = EE_PUT(list);
        while (count != 0) {
            entry->pc = 0;
            count--;
            entry++;
        }
        opus_draw_on(&th->pool.slots, th->slotIndex);
        pc += 2;
        break;
    }
    case ANMM_START:
        step = 4;
    common:
        if (th->updatesPaused == 0) {
            if (sub->drawSelector == OPUS_ANIM_LIST_DRAW) {
                u16 cursor;
                u16 capacity;
                u32 nextCursor;
                u32 index;
                uptr value;
                u_long128 lanes;

                list = EE_GET(struct OppAnimList *, sub->scratch.animations);
                cursor = list->writeCursor;
                capacity = list->count;
                nextCursor = cursor + 1;
                index = cursor % capacity;

                list->writeCursor = nextCursor;
                entry = &list->entries[index];
                OPU_CLEAR_ANIM_HEAD(entry);
                value = (s16)pc[1];
                entry->control.state.commandDelay = 1;
                entry->animation = 0;
                entry->pc = EE_PUT((u8 *)pc + value);
                OPU_CLEAR_ANIM_TAIL(entry);
                /* slot number of the source unit: a ScriptSub has 0x100 bytes on the EE, and retail shifts */
                value = (uptr)EE_GET(ScriptSub *, th->pool.slots.subs);
                value = (uptr)origin - value;
                EE_ONLY(value >>= 8;)
                HOST_ONLY(value /= sizeof(ScriptSub);)
                entry->subIndex = value;
                /* the unions keep these copies behind the store of subIndex */
                lanes = ((OppAnimVelocity *)&origin->velocity[1])->quad;
                entry->velocity.quad = lanes;
                lanes = ((OppAnimAcceleration *)&origin->acceleration[1])->quad;
                entry->acceleration.quad = lanes;
                value = (s16)th->flags;
                value &= 0x8000;
                if (value) {
                    op_xyz_scale(entry->position.parts.xyz, origin->pos, OPU_POS_UNITS);
                } else {
                    entry->position.quad = OPUS_PARAM_QUAD(origin->params[1]);
                }
            }
            /* Bug of the original: the store is unconditional, so entry may be unset here
             * (when the target does not have draw selector 9). */
            HOST_ONLY(if (entry != 0))
            entry->acceleration.parts.angle.word = 0;
        }
        pc = (u16 *)((u8 *)pc + step);
        break;
    case ANMM_START_OTHER:
        sub = opus_no_get(&th->pool, sub, (s16)pc[2]);
        step = 6;
        goto common; /* goto: as ANMM_START from here on; as one case with a test 42 instructions off */
    }
    return pc;
}

enum { /* the upper four bits of the opcode */
    RGBA_OTHER_PARAM1 = 0,  /* params[1] of another unit */
    RGBA_OTHER_SHADED = 1,  /* params[1] of another unit, times its w / 128, alpha 128 */
    RGBA_OPERANDS = 2,      /* four operands */
    RGBA_PARAM0 = 3,        /* params[0] */
    RGBA_OTHER_PARAM0 = 4,  /* params[0] of another unit */
    RGBA_ALPHA = 5          /* only a new alpha */
};

/* Colour of the unit. */
u16 *opu_rgba(ScriptThread *th, u16 *pc)
{
    OpusPool *pool = &th->pool;
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *source;
    u32 rgba;

    switch (th->flags >> 12) {
    case RGBA_OTHER_PARAM1:
        source = opus_no_get(pool, sub, (s16)pc[1]);
        OPU_COLOR_LOAD_PARAM(source, 1);
        pc += 2;
        break;
    case RGBA_OTHER_SHADED:
        source = opus_no_get(pool, sub, (s16)pc[1]);
        OPU_COLOR_LOAD_SHADED(source, th);
        pc += 2;
        break;
    case RGBA_OPERANDS:
        th->result.words[0] = (s16)pc[1];
        th->result.words[1] = (s16)pc[2];
        th->result.words[2] = (s16)pc[3];
        th->result.words[3] = (s16)pc[4];
        OPU_COLOR_LOAD_WORDS(th);
        pc += 5;
        break;
    case RGBA_PARAM0:
        OPU_COLOR_LOAD_PARAM(sub, 0);
        pc += 1;
        break;
    case RGBA_OTHER_PARAM0:
        source = opus_no_get(pool, sub, (s16)pc[1]);
        OPU_COLOR_LOAD_PARAM(source, 0);
        pc += 2;
        break;
    case RGBA_ALPHA:
        th->result.words[0] = sub->data.draw.color.channel[0];
        th->result.words[1] = sub->data.draw.color.channel[1];
        th->result.words[2] = sub->data.draw.color.channel[2];
        th->result.words[3] = (s16)pc[1];
        OPU_COLOR_LOAD_WORDS(th);
        pc += 2;
        break;
    }

    OPU_COLOR_PACK(rgba);
    sub->data.draw.color.word = rgba;
    return pc;
}

void yiSetRenderParam(int v);
void yiSetPaletteHsv(float a, float b, float c, float d);
void yiSetPaletteMulAdd(float a, float b, float c, float d, float e, float f);
void YiRenderStatus_clearBit8(void);
void yiApplyPaletteMulAdd(const float *mul, const float *add);
void opus_map_rgba_free(void);
void opus_map_back_color_restore(void);
void opus_map_back_color_set(const float *rgba);

enum {
    MAP_RGBA_SCALE = 0,                 /* by params[1] */
    MAP_RGBA_RESET = 0x1000,            /* no change again */
    MAP_RGBA_SHOW = 0x2000,             /* draw the map again, unchanged */
    MAP_RGBA_HIDE = 0x3000,             /* do not draw it, background black */
    MAP_RGBA_HSV = 0x4000,              /* palettes with new hue, saturation and value from params[1] and params[0].w */
    MAP_RGBA_PALETTES_BACK = 0x5000,    /* palettes as they were */
    MAP_RGBA_BACKGROUND = 0x6000,
    MAP_RGBA_MASK_ON = 0x7000,          /* bit 2 of the draw mask */
    MAP_RGBA_MASK_OFF = 0x8000,
    MAP_RGBA_MUL_ADD = 0x9000,          /* palettes times params[1] plus params[0] */
    MAP_RGBA_PALETTES_BACK_2 = 0xA000,  /* the same as MAP_RGBA_PALETTES_BACK */
    MAP_RGBA_MUL_ADD_ONCE = 0xB000      /* MAP_RGBA_MUL_ADD, once and for good */
};

/* Colour of the map. */
u16 *opu_rgba_map(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);

    switch (th->flags & OPUS_OP_VARIANT) {
    case MAP_RGBA_SCALE:
        OPU_COLOR_LOAD_PARAM(sub, 1);
        pc += 1;
        break;
    case MAP_RGBA_RESET:
        opus_map_rgba_free();
        return pc + 1;
    case MAP_RGBA_SHOW:
        yiRenderDisable(MAP_COLOR_SCALE);
        yiRenderEnable(MAP_DRAW);
        th->result.vectors[0].x = th->result.vectors[0].y = th->result.vectors[0].z = th->result.vectors[0].w = 1.0f;
        yiSetColorScale(th->result.values[0]);
        EE_PROTO(void (*)(void *), opus_map_back_color_restore)(EE_ONLY(sub->params[1].xyz));
        return pc + 1;
    case MAP_RGBA_HIDE:
        yiRenderEnable(MAP_COLOR_SCALE);
        yiRenderDisable(MAP_DRAW);
        MMI_SQ_ZERO(0, th);
        yiSetColorScale(th->result.values[0]);
        opus_map_back_color_set(th->result.values[0]);
        return pc + 1;
    case MAP_RGBA_HSV:
        yiSetRenderParam(MAP_PALETTE_HSV);
        yiSetPaletteHsv(
            sub->params[1].xyz[0] * (1.0f / 4096.0f),
            sub->params[1].xyz[1] * (1.0f / 4096.0f),
            sub->params[1].xyz[2] * (1.0f / 4096.0f),
            sub->params[0].w * (1.0f / 4096.0f));
        return pc + 1;
    case MAP_RGBA_PALETTES_BACK:
    case MAP_RGBA_PALETTES_BACK_2:
        YiRenderStatus_clearBit8();
        return pc + 1;
    case MAP_RGBA_BACKGROUND:
        opus_map_back_color_set(sub->params[1].xyz);
        return pc + 1;
    case MAP_RGBA_MASK_ON:
        yiSetDrawMask(yiGetDrawMask() | 4);
        return pc + 1;
    case MAP_RGBA_MASK_OFF:
        yiSetDrawMask(yiGetDrawMask() & 0xFFFFFFFBu);
        return pc + 1;
    case MAP_RGBA_MUL_ADD:
        yiSetRenderParam(MAP_PALETTE_MUL_ADD);
        yiSetPaletteMulAdd(
            sub->params[1].xyz[0] * (1.0f / OPU_FACTOR_ONE),
            sub->params[1].xyz[1] * (1.0f / OPU_FACTOR_ONE),
            sub->params[1].xyz[2] * (1.0f / OPU_FACTOR_ONE),
            sub->params[0].xyz[0] * (1.0f / 16.0f),
            sub->params[0].xyz[1] * (1.0f / 16.0f),
            sub->params[0].xyz[2] * (1.0f / 16.0f));
        return pc + 1;
    case MAP_RGBA_MUL_ADD_ONCE: {
        float mul[4];
        float add[4];
        mul[0] = sub->params[1].xyz[0] * (1.0f / OPU_FACTOR_ONE);
        mul[1] = sub->params[1].xyz[1] * (1.0f / OPU_FACTOR_ONE);
        mul[2] = sub->params[1].xyz[2] * (1.0f / OPU_FACTOR_ONE);
        mul[3] = 1.0f;
        add[0] = sub->params[0].xyz[0] * (1.0f / 16.0f);
        add[1] = sub->params[0].xyz[1] * (1.0f / 16.0f);
        add[2] = sub->params[0].xyz[2] * (1.0f / 16.0f);
        add[3] = 1.0f;
        yiApplyPaletteMulAdd(mul, add);
        YiRenderStatus_clearBit8();
        return pc + 1;
    }
    }
    OPU_COLOR_STORE_UNIT(th);
    yiRenderEnable(MAP_COLOR_SCALE);
    yiSetColorScale(th->result.values[0]);
    return pc;
}

/* The map and its background colour as they were */
void opus_map_rgba_free(void)
{
    float white[8]; /* DEBT(PADDING): only the first 4 floats are used, 32 bytes needed for the frame */

    white[0] = white[1] = white[2] = white[3] = 1.0f;
    yiRenderDisable(MAP_COLOR_SCALE);
    yiSetColorScale(white);
    opus_map_back_color_restore();
}

void opus_map_back_color_restore(void) {
    if (g_OpSysFlags.hasSavedBackColor) {
        yiSetBackColor(g_OpSysFlags.savedBackColor);
        g_OpSysFlags.hasSavedBackColor = 0;
    }
}

/* New background colour. The first call keeps the old one for opus_map_back_color_restore. */
void opus_map_back_color_set(const float *rgba) {
    s32 color[4];
    if (g_OpSysFlags.hasSavedBackColor == 0) {
        g_OpSysFlags.hasSavedBackColor = 1;
        yiGetBackColor(g_OpSysFlags.savedBackColor);
    }
    color[0] = (s32)rgba[0];
    color[1] = (s32)rgba[1];
    color[2] = (s32)rgba[2];
    color[3] = (s32)rgba[3];
    yiSetBackColor(color);
}
