#ifndef OVL_09415_EXTERNS_H
#define OVL_09415_EXTERNS_H

/* Shared extern declarations for overlay container 09415. */
#include "animated_particle.h"

struct Chr;
extern struct Chr *g_monster_chrs[];
extern int g_effect_frame;
extern struct Oef2Hdr *g_effect_oef2;
extern void *g_ppp_packet_buf;
extern void *g_shape_packet_buf;
extern void *g_shape_packet_ptr;
extern AnimatedParticle *g_bubble_particles;

/* The particles of the effect, named after the debug messages of the functions that start them. */
enum SahaginDiveParticle {
    SAHAGIN_DIVE_PARTICLE_SPLASH = 0,        /* also "landsplash" */
    SAHAGIN_DIVE_PARTICLE_TIDUS_SPLASH = 2
};

/* Sprites in OEF2_TABLE_MODELS. */
enum {
    SAHAGIN_DIVE_SPRITE_BUBBLE = 0
};

#endif /* OVL_09415_EXTERNS_H */
