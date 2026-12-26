#ifndef FFX_09607_HELLFIRE_PARTICLES_H
#define FFX_09607_HELLFIRE_PARTICLES_H

/* The particles of the effect, named after the functions that start them. */
enum HellfireParticle {
    HELLFIRE_PARTICLE_FRONT_FLAME = 0,        /* at the place that the caster leaps from */
    HELLFIRE_PARTICLE_HAND_FLAME = 1,         /* one in each hand */
    HELLFIRE_PARTICLE_BEAM = 2,               /* two, from the hands to the targets */
    HELLFIRE_PARTICLE_GROUND_BURST = 4,
    HELLFIRE_PARTICLE_GROUND_BURST_HIGH = 5,  /* 60 above the ground, with GROUND_BURST */
    HELLFIRE_PARTICLE_FRONT_STANCE = 6,       /* at the place that the caster moves to */
    HELLFIRE_PARTICLE_TARGET_HIT = 9          /* three at every target */
};

/* Sprites in the particle file. */
enum {
    HELLFIRE_SPRITE_SPARK = 5,
    HELLFIRE_SPRITE_LIMB_SPARK = 9            /* at hands or feet near the ground */
};

#endif
