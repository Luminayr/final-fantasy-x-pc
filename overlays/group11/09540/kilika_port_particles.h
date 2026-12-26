#ifndef FFX_09540_KILIKA_PORT_PARTICLES_H
#define FFX_09540_KILIKA_PORT_PARTICLES_H

/* The particles of the effect, named after the debug messages of the functions that start them
 * ("smk" there is SMOKE here); the first slot takes the one with 0 at the end, all
 * others the one with 1. */
enum KilikaPortParticle {
    KILIKA_PORT_PARTICLE_RIPPLE_0 = 0,    /* of slot 0 */
    KILIKA_PORT_PARTICLE_RIPPLE_1 = 1,    /* of the others */
    KILIKA_PORT_PARTICLE_SMOKE_ALL = 2,
    KILIKA_PORT_PARTICLE_SMOKE_FALL = 3,
    KILIKA_PORT_PARTICLE_SMOKE_VIB = 4,
    KILIKA_PORT_PARTICLE_SPLASH_0 = 5,    /* of slot 0 */
    KILIKA_PORT_PARTICLE_SPLASH_1 = 6     /* of the others */
};

#endif
