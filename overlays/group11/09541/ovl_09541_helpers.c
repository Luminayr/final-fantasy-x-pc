/* Overlay 09541: vector and matrix helpers, the compiled-out debug output and the ring of timed effects. */
#include "vector_helpers.inc.c"

void effect_debug_unused_1(void)
{
}

void effect_debug_unused_2(void)
{
}

void effect_debug_screen_locate(int x, int y)
{
}

void effect_debug_unused_3(void)
{
}

#include "timed_effect_ring_debug.inc.c"

void effect_debug_pad_transform_ctrl(float *pos, s32 *rot, float *scale) {}

/* Nothing refers to this function, and its original name is not known. */
void effect_debug_pad_unused_2(void) {}
