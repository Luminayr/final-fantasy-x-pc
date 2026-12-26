/* Effect 09493 (Energy Rain, underwater): init of the scene; an effect script drives the rest. The caster swims back
 * and up in 60 frames while a particle follows the weapon, then sends out 16 curved beams that land around the centre
 * of the targets. An explosion throws back the targets that can move, small ones tumbling; they take their damage
 * when that ends, the others after 4 frames (ovl_09493_integrate_motion.c). 09436 is the version above water. */
#include "ffx/types.h"
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "scene.h"

extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern void energy_rain_script_task(P8Task *);
extern void energy_rain_uw_particle_task(P8Task *);
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern void *g_shape_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

extern void energy_rain_uw_init_state(void);

#define INIT_STATE energy_rain_uw_init_state
#define PARTICLE_TASK energy_rain_uw_particle_task
#include "shared/func_01B00EC8_09436.inc.c"
#undef INIT_STATE
#undef PARTICLE_TASK
