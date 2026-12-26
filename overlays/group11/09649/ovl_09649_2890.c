/* Effect 09649 (Hellfire): the caster holds the slab, with small particles at bone 0x92; then it flies off. */
#define JOINT_COUNT 1
#define PARTICLE_SCENE ParticleScene9649
#define EMIT_JOINT hellfire_slab_emitter_hold_step
#define ANIMATION_ID 5
#include "../../emit_joint_slots.inc.c"
