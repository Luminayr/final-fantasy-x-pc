#ifndef FFX_09404_MORTAR_PARTICLES_H
#define FFX_09404_MORTAR_PARTICLES_H

/* The particles of the effect, named after the functions that start them. */
enum MortarParticle {
    MORTAR_PARTICLE_GROUND_BLAST = 0,
    MORTAR_PARTICLE_MUZZLE = 1,
    MORTAR_PARTICLE_SHELL = 2,
    MORTAR_PARTICLE_CHARGE = 3
};

enum {
    MORTAR_SE_CHARGE = 0,
    MORTAR_SE_IMPACT = 1
};

#endif
