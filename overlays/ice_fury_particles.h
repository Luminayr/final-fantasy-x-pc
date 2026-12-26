#ifndef FFX_ICE_FURY_PARTICLES_H
#define FFX_ICE_FURY_PARTICLES_H

/* The particles of Blizzaga Fury (09484) and of Icefall and others (09724), which have the same particle file. Named
 * after what the scene does with them. */
enum IceFuryParticle {
    ICE_FURY_PARTICLE_GROUND_ICE = 0,  /* 20 frames after HIT */
    ICE_FURY_PARTICLE_HIT = 1,         /* the target stands on the ground */
    ICE_FURY_PARTICLE_HIT_FLYING = 2
};

#endif
