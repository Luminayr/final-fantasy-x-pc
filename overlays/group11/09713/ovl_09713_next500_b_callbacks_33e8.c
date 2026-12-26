/* Overlays 09713 and 09730: debug functions that are empty in the retail game.
 * effect_debug_pad_transform_step (a guess) takes what effect_debug_pad_transform_ctrl takes, a step, and two
 * values that every caller passes as 0. Nothing refers to the other functions, and their original names are not known. */
#include "common.h"

void effect_debug_pad_transform_step(float *pos, s32 *rot, float *scale, float step, int arg4, float arg5)
{
}

int effect_debug_step_unused_1(void)
{
    return 0;
}

void effect_debug_step_unused_2(void)
{
}

int effect_debug_step_unused_3(void)
{
    return 0;
}

void effect_debug_step_unused_4(void)
{
}

int effect_debug_step_unused_5(void)
{
    return 0;
}

void effect_debug_step_unused_6(void)
{
}

void effect_debug_step_unused_7(void)
{
}

void effect_debug_step_unused_8(void)
{
}
