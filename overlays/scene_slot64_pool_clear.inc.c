/* Frees all line trails. */
#include "scene_objects.h"

extern LineTrail g_line_trail_pool[512];
extern int g_line_trail_next_index, g_line_trail_wrap_index;

void scene_slot64_pool_clear(void)
{
    int i;
    LineTrail *trail = g_line_trail_pool;
    for (i = 512; i != 0; i--, trail++) {
        trail->shape = 0;
    }
    g_line_trail_next_index = 0;
    g_line_trail_wrap_index = 0;
}
