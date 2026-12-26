/* Effect 09436 (Energy Rain): start of the scene. The effect script then drives the caster: a dash to the nearest
 * target, a leap onto it and a jump back into the air, where a particle orb is charged at the tip of the weapon. 16
 * beams fall from there around the center of the targets, and an explosion throws up every target that can jump.
 * These get their damage at the end of the flight, the others after 4 frames. The underwater version is 09493. */
#include "ffx/types.h"
#include "effect_script.h"
#include "p8_particle_setup.h"
#include "p8_api.h"
#include "scene.h"

extern PppPropOps g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern void energy_rain_script_task(P8Task *);
extern void energy_rain_particle_task(P8Task *);
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern u8 *g_shape_packet_buf;
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

extern void energy_rain_init_state(void);

#define INIT_STATE energy_rain_init_state
#define PARTICLE_TASK energy_rain_particle_task
#include "shared/func_01B00EC8_09436.inc.c"
#undef INIT_STATE
#undef PARTICLE_TASK
