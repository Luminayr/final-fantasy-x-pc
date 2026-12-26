#ifndef OVL_09414_EXTERNS_H
#define OVL_09414_EXTERNS_H

/* Shared extern declarations for overlay container 09414. */
extern int g_motion_ready;
extern int g_effect_frame;
extern void *g_shape_packet_ptr;

/* The particles of the effect, named after the debug messages of the functions that start them. */
enum SahaginEatenParticle {
    SAHAGIN_EATEN_PARTICLE_POLE = 0,
    SAHAGIN_EATEN_PARTICLE_SAHAGIN = 1,
    SAHAGIN_EATEN_PARTICLE_SMOKE = 2,
    SAHAGIN_EATEN_PARTICLE_ROCK = 3      /* after the name of its function */
};

/* Sprites in OEF2_TABLE_MODELS. */
enum {
    SAHAGIN_EATEN_SPRITE_BLOOD_0 = 0,
    SAHAGIN_EATEN_SPRITE_BLOOD_1 = 1
};

#endif /* OVL_09414_EXTERNS_H */
