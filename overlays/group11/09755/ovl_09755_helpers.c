/* Overlay 09755: vector and matrix helpers, the compiled-out debug output and the ring of timed effects without messages. */
#define VECTOR_HELPERS_COPY_ROW2
#include "vector_helpers.inc.c"

void effect_debug_unused_1(void)
{
}

void effect_debug_unused_2(void)
{
}

void effect_debug_screen_locate(int a, int b)
{
}

void effect_debug_unused_3(void)
{
}

void effect_debug_unused_4(void)
{
}

void effect_debug_unused_5(void)
{
}

#define TT_RING_FN_INIT timed_effect_ring_init_quiet
#define TT_RING_FN_END timed_effect_ring_end_quiet
#include "timed_effect_ring.inc.c"
