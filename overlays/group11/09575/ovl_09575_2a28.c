#include "ovl_resident.h"
/* 09574 and 09575 (Blaster): the debug print of a list of points, and a spline that is a straight line. */
extern char g_msg_vec4_entry[];

void effect_debug_print_vec4_array(float (*v)[4], int n)
{
    int i;
    for (i = 0; i < n; i++, v++) {
        printf(g_msg_vec4_entry, (*v)[0], (*v)[1], (*v)[2], (*v)[3], i);
    }
}

#define SPLINE_INIT_LINE spline_init_linear_segment
#include "spline_line.inc.c"
#undef SPLINE_INIT_LINE
