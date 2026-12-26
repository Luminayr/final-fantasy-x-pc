#ifndef FFX_09612_IFRIT_PARTICLES_H
#define FFX_09612_IFRIT_PARTICLES_H

/* The scene has three particle files, each with its own numbers. The names follow the functions that start the
 * particles. File of g_particle_mgr_cfg0: */
enum {
    IFRIT_PARTICLE_ERUPTION_1 = 1,
    IFRIT_PARTICLE_ERUPTION_2 = 2   /* 50 frames later */
};

/* File of g_particle_mgr_cfg1: */
enum {
    IFRIT_PARTICLE_ROCK_UPPER = 0   /* the pieces of the upper part of one round rock, started together with ROCK_LOWER */
};

/* File of g_particle_mgr_cfg2: */
enum {
    IFRIT_PARTICLE_ROCK_LOWER = 0,  /* the pieces around its foot */
    IFRIT_PARTICLE_PILLAR_FLAME = 1,
    IFRIT_PARTICLE_LANDING = 2
};

/* Sprites, named after their pictures. */
enum { IFRIT_SPRITE_SPARK = 2 };   /* in the file of g_particle_mgr_cfg1; an orange point that flickers */
enum { IFRIT_SPRITE_ROCK = 3 };    /* in the file of g_particle_mgr_cfg2; a brown piece of rock */

#endif
