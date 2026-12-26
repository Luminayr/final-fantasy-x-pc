/* Effect 09649 (Hellfire): the slab flies to its place and breaks into 18 pieces, with two flashes and a blur. */
#define PARTICLE_SCENE ParticleScene9649
#define MODEL_ID 4
#define ROTATION (-7.0f * PI / 180.0f)
#define HORIZONTAL_SPEED 0.05f
#define VERTICAL_SPEED -2.0f
#define VERTICAL_JITTER 0.5f
#define EMIT_PARTICLES hellfire_slab_phase1_update
#include "p8_math.h"
#include "../../emit_model_particles.inc.c"
