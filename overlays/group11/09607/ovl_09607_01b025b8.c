/* Effect 09607 (Hellfire): one of the two curved beams from bones 0x11 and 0x37 of the caster to the targets. */
#define BEAM_PATH_INIT hellfire_bezier_beam_init
#define BEAM_DIRECTION vec3_dir_to_pitch_yaw
#define BEAM_SETUP particle_mgr_start
#define BEAM_MODEL_TABLE g_particle_mgr
#define BEAM_MODEL_ID HELLFIRE_PARTICLE_BEAM
#include "hellfire_particles.h"
#include "group11/beam_path.inc"
