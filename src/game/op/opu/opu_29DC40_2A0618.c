/* tu_318 0x2a0618-0x2a0820: low; ~opu; split at 0x2a0618: flag split: 0x2A0618-0x2A0718 needs -Btools/cc/ee-as-delay/ -Wa,-mips4 (config/cflags.txt), opu_ground does not (config/tu_map.tsv) */
/* Small helpers for the vector commands of the effect scripts in opu_29DC40.c. Two convert an angle between radians,
 * as characters use them, and the script unit of 4096 steps per turn, which runs the other way and starts a quarter
 * turn off. The other four read or set the position and direction of a character by its number; setting goes to the
 * battle code during a battle, else to the character module. */
#include "common.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/particle_light.h"
#include "ffx/particle_prog_ext.h"
#include "ffx/particle_work_ext.h"

/* The value of the character code for half a turn; it is not the float next to pi. */
#define CHARACTER_PI 3.141592f

/* Angles of the scripts */
#define SCRIPT_HALF_TURN 2048.0f
#define SCRIPT_QUARTER_TURN 0x400
#define SCRIPT_ANGLE_MASK 0xFFF

float opus_ffxdeg_to_normaldeg(float angle)
{
    int value;

    angle *= SCRIPT_HALF_TURN;
    angle /= CHARACTER_PI;
    value = (int)angle;
    value &= SCRIPT_ANGLE_MASK;
    value = -value;
    value += SCRIPT_QUARTER_TURN;
    value &= SCRIPT_ANGLE_MASK;
    return (float)value;
}

float opus_normaldeg_to_ffxdeg(float x)
{
    int i = (int)x;

    return (float)((-(i & SCRIPT_ANGLE_MASK) + SCRIPT_QUARTER_TURN) & SCRIPT_ANGLE_MASK) * CHARACTER_PI * (1.0f / SCRIPT_HALF_TURN);
}

int opus_get_chr_pos(int id, float *out)
{
    Chr *chr;

    MMI_SQ_ZERO(0x0, out);
    chr = (Chr *)owu_chr_hd[id];
    if (chr != 0) {
        Ch_GetPos(chr, out, out + 1, out + 2);
    }
    NO_RESULT;
}

void opus_get_chr_dirf(int id, float *out)
{
    Chr *chr = (Chr *)owu_chr_hd[id];

    if (chr != 0) {
        *out = Ch_GetRot(chr);
    }
}

void opus_set_chr_pos(int id, float *pos)
{
    Chr *chr;

    if (MsBattleChrStart() != 0) {
        MsSetChrPos(id, pos);
    } else {
        chr = (Chr *)owu_chr_hd[id];
        if (chr != 0) {
            Ch_SetPos3(chr, pos[0], pos[1], pos[2]);
        }
    }
}

void opus_set_chr_dirf(int id, float v)
{
    Chr *chr;

    if (MsBattleChrStart() != 0) {
        MsSetChrDirF(id, v);
    } else {
        chr = (Chr *)owu_chr_hd[id];
        if (chr != 0) {
            Ch_SetDirF(chr, v);
        }
    }
}
