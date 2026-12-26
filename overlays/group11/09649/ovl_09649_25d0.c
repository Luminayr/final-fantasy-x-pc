/* Effect 09649 (Hellfire): particles at the 18 pieces for 96 frames, every 16th frame, at the end every second one. */
#define PARTICLE_SCENE ParticleScene9649
#define EMIT_SLOTS hellfire_slab_pieces_emit_task
#define ANIMATION_ID 5
#include "../../emit_timed_slots.inc.c"
