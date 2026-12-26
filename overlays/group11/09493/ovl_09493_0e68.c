#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"
#include "vector_ops.h"
#include "scene.h"
#include "ffx/types_shape.h"

extern ShapeDrawWork g_shape_draw_work;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;
extern void *g_shape_packet_buf;

extern void energy_rain_uw_cleanup_stub(void);

#define ENERGY_RAIN_CLEANUP energy_rain_uw_cleanup_stub
#include "shared/energy_rain_script_task.inc.c"
#undef ENERGY_RAIN_CLEANUP
