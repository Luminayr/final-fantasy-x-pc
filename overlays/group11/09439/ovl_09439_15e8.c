/* Effect 09439 (Dragon Fang): the init starts the scene script and the particle task of ovl_09439_16e8.c. The script
 * waits for the overdrive input first; then a particle starts in front of the caster, and one burst after the other
 * appears at the targets, each with damage and a screen shake. If the input was good, other burst particles are used,
 * the shakes are stronger and the battle map is dark from the first particle until after the bursts begin. */
#include "effect_script.h"
#include "ffx/oef2.h"
#include "scene.h"
#include "p8_api.h"

extern u8 g_particle_prop_ops[];
extern EffectScriptWord g_scene_script_code[];
extern void *g_particle_heap_buf;
extern EffectScript g_scene_script;
extern u8 *g_framebuffer_save_buf;
extern Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];

void dragon_fang_init_state(void);

#define SCENE g_scene_work
#define INIT_STATE dragon_fang_init_state
#define SCRIPT_TASK dragon_fang_script_task
#define PARTICLE_TASK dragon_fang_particle_task
#include "shared/func_01B015E8_09439.inc.c"
#undef SCENE
#undef INIT_STATE
#undef SCRIPT_TASK
#undef PARTICLE_TASK
