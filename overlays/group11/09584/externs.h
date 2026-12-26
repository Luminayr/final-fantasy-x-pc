#include "timed_effect.h"
#ifndef OVL_09584_EXTERNS_H
#define OVL_09584_EXTERNS_H

/* Shared extern declarations for overlay container 09584. */
extern u8 *g_pppPacketPtr;
extern u8 *g_ppp_packet_buf;
extern int g_effect_frame;
extern void *g_scene_chrs[9];
extern TtRing g_dark_tt_scene;

/* The particles of the effect, named after the debug messages of the functions that start them:
 * "genko" there is SWARM here, "tame" is CHARGE. A number at the end is ours. */
enum PyreflyParticle {
    PYREFLY_PARTICLE_SWARM_0 = 0,
    PYREFLY_PARTICLE_SWARM_1 = 1,    /* of slot 3 */
    PYREFLY_PARTICLE_SEYMOUR_0 = 3,  /* of slot 0 */
    PYREFLY_PARTICLE_SEYMOUR_1 = 4,
    PYREFLY_PARTICLE_CHARGE = 5,
    PYREFLY_PARTICLE_DARK = 6
};

#endif /* OVL_09584_EXTERNS_H */
