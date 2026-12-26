#ifndef FFX_REAPER_PARTICLES_H
#define FFX_REAPER_PARTICLES_H

/* The particles of the reaper (09487, 09730), which have the same particle file. Named after the functions that start
 * them. */
enum ReaperParticle {
    REAPER_PARTICLE_PORTAL = 0,  /* the gate that the reaper comes from */
    REAPER_PARTICLE_TARGET = 1,  /* at a target */
    REAPER_PARTICLE_AURA = 2,
    REAPER_PARTICLE_LIGHT = 3    /* a light in front of the reaper; it stands still, the function
                                  * that should move it is empty */
};

#endif
