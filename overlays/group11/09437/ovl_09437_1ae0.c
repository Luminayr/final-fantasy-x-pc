/* Effect 09437 (Blitz Ace): the init starts the scene script and the particle task. The caster dashes at the target,
 * hits with eight particles and jumps back. The woman of the party who likes Tidus best appears with the ball;
 * without her the ball flies in alone. Then the script waits for the overdrive input: with a hit the caster shoots
 * the ball at the target, with a miss he falls back to his place upside down. The underwater version is 09494. */
#include "scene.h"

#define BLITZ_ACE_INIT_STATE blitz_ace_init_state
#define BLITZ_ACE_PARTICLE_TASK blitz_ace_particle_task
#include "shared/blitz_ace_scene_start.inc.c"
