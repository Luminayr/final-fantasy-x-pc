/* Effect 09441 (Tornado): the init starts the scene script and the particle task. A whirlwind starts at the caster
 * and moves to the middle of the enemies, where the targets are lifted and circle in it. Then the script waits for
 * the overdrive input: if it is good, a burst applies damage to all targets. In both cases the targets then drop from
 * above and take damage when they land; those that cannot be lifted take it where they stand. */
#include "effect_script.h"
#include "ffx/oef2.h"
#include "scene.h"
#include "p8_api.h"

extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern void *g_particle_heap_buf;
extern void *g_ppp_packet_buf;
extern EffectScript g_scene_script;
extern u8 *g_framebuffer_save_buf;
extern Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

void tornado_init_state(void);

#define SCENE g_scene
#define INIT_STATE tornado_init_state
#define SCRIPT_TASK tornado_script_task
#define PARTICLE_TASK tornado_particle_task
#include "shared/func_01B015E8_09439.inc.c"
#undef SCENE
#undef INIT_STATE
#undef SCRIPT_TASK
#undef PARTICLE_TASK
