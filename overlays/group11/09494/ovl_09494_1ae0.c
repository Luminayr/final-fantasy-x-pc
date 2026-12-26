/* Effect 09494 (Blitz Ace, underwater): init of the scene; an effect script drives the rest. The caster goes to the
 * first target and eight slashes each damage all targets. Then the game pauses for the timed input of the overdrive.
 * If it succeeds, the prop model 0x4029 is shot at the first target and damages all targets once more; otherwise that
 * part is left out. 09437 is the version above water. */
#include "scene.h"

#define BLITZ_ACE_INIT_STATE blitz_ace_uw_init_state
#define BLITZ_ACE_PARTICLE_TASK blitz_ace_uw_particle_task
#include "shared/blitz_ace_scene_start.inc.c"
