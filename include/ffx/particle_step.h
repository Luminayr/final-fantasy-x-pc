#ifndef FFX_PARTICLE_STEP_H
#define FFX_PARTICLE_STEP_H

/* Two flags: which hooks run before and after a step of a particle. */

/* _pppRunPart and _pppRunPartFp dispatch the manager's PppPropOps hooks. */
enum {
    PARTICLE_BEFORE_STEP = 0x10,
    PARTICLE_AFTER_STEP = 0x20,
    PARTICLE_STEP_CALLBACKS = PARTICLE_BEFORE_STEP | PARTICLE_AFTER_STEP
};

#endif
