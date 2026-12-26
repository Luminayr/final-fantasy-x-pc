/* Effect 09607 (Hellfire): the caster holds the slab, small particles at bones 0x92 and 0xA3; then it flies off. */
#define JOINT_COUNT 2
#define LOWERED_ORIGIN
#define PARTICLE_SCENE ParticleScene9607
#define EMIT_JOINT hellfire_slab_emitter_hold_step
#define ANIMATION_ID HELLFIRE_SPRITE_LIMB_SPARK
#include "hellfire_particles.h"
#include "../../emit_joint_slots.inc.c"
