#include "p4_overlay.h"

static float op_deg_get_5(float *dist, float x0, float z0, float x1, float z1) __asm__(PORT_SYMBOL("op_deg_get"));

#define SHARED_FN opus_shards_init
#include "shared/func_01B01A60_09044.inc.c"
#undef SHARED_FN
