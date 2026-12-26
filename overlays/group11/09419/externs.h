#ifndef OVL_09419_EXTERNS_H
#define OVL_09419_EXTERNS_H

/* Shared extern declarations for overlay container 09419. */
extern int g_motion_ready;
extern void *g_anim_particle_packet_ptr;
extern int g_effect_id;
extern struct Oef2Hdr *g_effect_oef2;
extern int g_effect_frame;
extern void effect_debug_error(char *, ...);

/* The particles in the file of the effect, after the debug messages of the functions that start them; "hamon" there is
 * RIPPLE here. S1 to S3 is the timeline, where two have a particle of the same name. */
enum EscapeParticle {
    ESCAPE_PARTICLE_RIPPLE_S2 = 0,
    ESCAPE_PARTICLE_SPLASH = 1,
    ESCAPE_PARTICLE_ROOF = 3,
    ESCAPE_PARTICLE_FALLROCK = 4,
    ESCAPE_PARTICLE_SHOCK = 5,
    ESCAPE_PARTICLE_SMOKE_S2 = 6,
    ESCAPE_PARTICLE_RIPPLE_S1 = 7,
    ESCAPE_PARTICLE_BUBBLE = 8,
    ESCAPE_PARTICLE_DISTORTION = 9,
    ESCAPE_PARTICLE_SMOKE_S3 = 10
};

enum { ESCAPE_SPRITE_BUBBLE = 2 };     /* at Tidus */

#endif /* OVL_09419_EXTERNS_H */
