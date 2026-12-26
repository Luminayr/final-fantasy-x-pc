#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"
#include "scene.h"
#include "vector_ops.h"
#include "ffx/types_shape.h"

extern u8 *g_shape_packet_buf;
extern ShapeDrawWork g_shape_draw_work;
extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;

extern void energy_rain_clear_caster_mtx(void);

#define ENERGY_RAIN_CLEANUP energy_rain_clear_caster_mtx
#include "shared/energy_rain_script_task.inc.c"
#undef ENERGY_RAIN_CLEANUP
