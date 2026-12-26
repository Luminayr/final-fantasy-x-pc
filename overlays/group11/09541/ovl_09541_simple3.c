/* Two debug functions that are empty in every overlay with effect_debug_draw_axis_cross, right behind it. */
#include "ffx/types.h"

void effect_debug_draw_matrix_axes(float (*mtx)[4], float length)
{

}

/* The name is a guess: the callers hand over a position and a size, or a light and its radius. */
void effect_debug_draw_point(float *pos, float size)
{

}
