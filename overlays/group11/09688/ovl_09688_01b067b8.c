#include "seeded_trail.h"
#include "vu0.h"
#include "ffx/types.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern ShapeDrawParams g_shape_draw_work;

extern void *op_shape_draw(void *, ShapeDrawParams *);

#define SEEDED_TRAIL_DRAW seeded_trail_draw_zbias
#define TRAIL_ZBIAS
#include "../../seeded_trail_draw.inc.c"
