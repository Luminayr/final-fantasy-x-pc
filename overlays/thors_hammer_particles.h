#ifndef FFX_THORS_HAMMER_PARTICLES_H
#define FFX_THORS_HAMMER_PARTICLES_H

/* The particles of the short versions of Thor's Hammer (09653, 09657), which have the same particle file. Named after
 * what the scene task does with them. */
enum ThorParticle {
    THOR_PARTICLE_STRIKE = 0,
    THOR_PARTICLE_TARGET_HIT = 1,      /* 09653: one for each target, when it lands */
    THOR_PARTICLE_BALL = 3,            /* ball of lightning in the middle of the targets, from before
                                        * the charge until the strike ends */
    THOR_PARTICLE_CHARGE = 4,
    THOR_PARTICLE_LIGHTNING_HEAD = 6,  /* flies at the head of the lightning */
    THOR_PARTICLE_CHARGE_BURST = 10    /* where the lightning starts; from before the charge until
                                        * the strike ends, gets smaller */
};

enum {
    THOR_SE_CHARGE = 2,
    THOR_SE_STRIKE = 3,
    THOR_SE_TARGET_HIT = 4,
    THOR_SE_LIGHTNING = 5
};

#endif
