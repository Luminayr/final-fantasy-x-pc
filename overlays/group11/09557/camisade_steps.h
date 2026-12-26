#ifndef FFX_09557_CAMISADE_STEPS_H
#define FFX_09557_CAMISADE_STEPS_H

/* The steps of Camisade. The scene task starts the bursts and chooses the motions of the caster by writing the state of
 * the caster's task; it ends when that task is DONE. Most steps lead to the next number with `state++`. */

/* The scene, in the order in which it runs. */
enum CamisadeSceneStep {
    CAMISADE_SCENE_START = 0,
    CAMISADE_SCENE_CHARGE = 10,
    CAMISADE_SCENE_CHARGE_WAITS = 11,
    CAMISADE_SCENE_JUMP = 30,           /* the caster gets a speed upwards */
    CAMISADE_SCENE_START_LEAP_BURST = 31,
    CAMISADE_SCENE_JUMP_WAITS = 32,
    CAMISADE_SCENE_FALL = 20,           /* from here on the caster is pulled down */
    CAMISADE_SCENE_FALL_MOVES = 21,     /* and moves over to the target */
    CAMISADE_SCENE_WAIT_LANDING = 22,
    CAMISADE_SCENE_GO_BACK = 60,
    CAMISADE_SCENE_GO_BACK_WAITS = 61,  /* then the background gets its light back */
    CAMISADE_SCENE_END = 10000
};

/* The caster. MOTION_n starts that motion. 184, 186, 188 and 181 begin at once when the scene chooses them, the others when
 * the one before has ended; HOLDS waits for the scene task. */
enum CamisadeCasterStep {
    CAMISADE_CASTER_MOTION_184 = 0,     /* the charge */
    CAMISADE_CASTER_MOTION_185 = 1,
    CAMISADE_CASTER_MOTION_185_HOLDS = 2,
    CAMISADE_CASTER_MOTION_186 = 10,    /* the jump */
    CAMISADE_CASTER_MOTION_187 = 11,
    CAMISADE_CASTER_MOTION_187_HOLDS = 12,
    CAMISADE_CASTER_MOTION_188 = 30,    /* the fall */
    CAMISADE_CASTER_MOTION_189 = 31,
    CAMISADE_CASTER_MOTION_189_HOLDS = 32,
    CAMISADE_CASTER_MOTION_181 = 10000, /* the way back */
    CAMISADE_CASTER_MOTION_182 = 10001,
    CAMISADE_CASTER_GOES_BACK = 10002,  /* during motion 182, then starts motion 183 */
    CAMISADE_CASTER_MOTION_183_ENDS = 10003,
    CAMISADE_CASTER_DONE = 20000
};

/* The four bursts. Those of the leap and the landing have their particles from the start and only RUN; the charge and
 * the hit wait before they start theirs. */
enum CamisadeBurstStep {
    CAMISADE_BURST_RUNS = 0,
    CAMISADE_BURST_START = 0,
    CAMISADE_BURST_WAIT_START = 1,
    CAMISADE_BURST_WAIT_PARTICLE = 2,
    CAMISADE_BURST_END = 10000,
    CAMISADE_BURST_DONE = 20000
};

/* The particles and sounds in the file of the effect. The particles are named after the burst that they belong to, the
 * sounds after the moment at which the scene starts them. */
enum CamisadeParticle {
    CAMISADE_PARTICLE_LEAP = 0,
    CAMISADE_PARTICLE_HIT = 1,
    CAMISADE_PARTICLE_LANDING = 2,
    CAMISADE_PARTICLE_CHARGE = 3
};

enum CamisadeSound {
    CAMISADE_SOUND_START = 0,           /* at the caster, before the charge */
    CAMISADE_SOUND_FALL = 1,
    CAMISADE_SOUND_LANDING = 2
};

#endif
