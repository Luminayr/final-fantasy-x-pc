#ifndef FFX_OPUS_OPERAND_H
#define FFX_OPUS_OPERAND_H

/* Access to the operands of an effect script command. */

#include "ffx/types.h"

/* The top bit of a stored task pc marks an instruction of the second pass. No valid pointer has this bit. */
#define OPUS_PC_SECOND_PASS 0x80000000u

/* The opcode is the first halfword of a command, kept in ScriptThread.flags. The low byte is the number of the command, the bits above
 * it choose a form of it. Many commands use them as here, but some give the bits from 9 up other meanings. */
enum {
    OPUS_OP_COMMAND = 0xFF,
    OPUS_OP_OVERLAY = 0x100,    /* the number belongs to the table of the overlay (OpusCallbacks.commands) */
    OPUS_OP_UPDATE = 0x200,     /* run the update function of the unit afterwards */
    OPUS_OP_OTHER_UNIT = 0x400, /* the number of another unit follows, for opus_no_get */
    OPUS_OP_TWO_SLOTS = 0x800,  /* the operands are two float slots, else a slot and a number */
    OPUS_OP_VARIANT = 0xF000
};

/* The numbers by which a script names a unit (opus_no_get). From 0 on: a serial. From -1 down: that many steps to the parent. */
enum {
    OPUS_NO_PARENT = -1,
    OPUS_NO_SELF = -0x100,
    OPUS_NO_GROUP = 0xFE00,     /* upper byte; the low four bits choose a unit of the group of the first unit */
    OPUS_NO_RELATIVE = -0x4000, /* plus the distance to the serial of the unit itself, up to 0xFFF each way */
    OPUS_NO_RELATIVE_MAX = 0xFFF
};

/* Units that start together, one for each target, have serials from a multiple of 16 on (opu_unit_en). */
enum {
    OPUS_SERIAL_GROUP = 0x7FF0,
    OPUS_SERIAL_MEMBER = 0xF,
    OPUS_SERIAL_TARGET = 7      /* there are at most eight targets */
};

static inline u8 *opusSlotByte(const void *sub, int offset)
{
    return (u8 *)sub + offset;
}

/* Both branches and slot operands count bytes. The command decides from where (its opcode, the slot or the scratch area
 * of the slot) and whether the number is signed.
 * The stream supplies aligned addresses for halfwords and floats. */
#define OPUS_BYTES_AT(base, displacement) opusSlotByte(base, displacement)
#define OPUS_SCRATCH(sub) OPUS_BYTES_AT(sub, offsetof(ScriptSub, scratch))
#define OPUS_FLOAT_AT(sub, offset) ((float *)OPUS_BYTES_AT(sub, offset))
#define OPUS_HALFWORDS_AT(sub, offset) ((u16 *)OPUS_BYTES_AT(sub, offset))

/* DEBT(CAST): EE copies a parameter in one aligned lq/sq pair. A struct
 * assignment on this compiler splits the transfer into smaller loads. */
#define OPUS_PARAM_QUAD(param) (*(u_long128 *)&(param))

/* A branch stores a signed 16-bit displacement in bytes from its opcode. */
static inline u16 *opusJumpAt(u16 *pc, int operand)
{
    return OPUS_HALFWORDS_AT(pc, (s16)pc[operand]);
}

#endif
