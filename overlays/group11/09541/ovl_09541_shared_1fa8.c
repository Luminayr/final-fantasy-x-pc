/* Debug aid: prints vectors, for example the rows of a matrix. */
#include "common.h"
#include "ovl_resident.h"

extern char g_msg_vec4_entry[];

void effect_debug_print_vec4_array(float (*m)[4], int count)
{
    int i;

    for (i = 0; i < count; i++, m++) {
        printf(g_msg_vec4_entry, (*m)[0], (*m)[1], (*m)[2], (*m)[3], i);
    }
}
