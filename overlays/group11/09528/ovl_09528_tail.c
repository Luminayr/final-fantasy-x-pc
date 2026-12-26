/* Overlay 09528: two callbacks without work, the compiled-out debug output and the ring of timed effects. */
int effect_callback3c_stub(void)
{
    return 1;
}

int effect_optional_callbacks_stub(void)
{
    return 1;
}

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
