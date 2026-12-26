/* Overlay 09531: the compiled-out debug output and the ring of timed effects. */
#include "effect_debug_output.inc.c"

void effect_debug_unused_1(void)
{
}

void effect_debug_unused_2(void)
{
}

void effect_debug_screen_locate(int x, int y)
{
}

#define TT_RING_STR_END g_msg_tt_scene_end
#include "timed_effect_ring_debug_init.inc.c"
