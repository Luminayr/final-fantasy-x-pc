#ifndef FFX_09558_PASSADO_STEPS_H
#define FFX_09558_PASSADO_STEPS_H

/* The steps of Passado. The scene task starts the other tasks and steers the caster, the aura and the shots by writing
 * their states; it ends when all of them are PASSADO_DONE. Most steps lead to the next number with `state++`. A step
 * without a name only passes on. */

/* Every task but the scene ends with this state. For the shots, needles and hits it also means that the slot is free. */
enum { PASSADO_DONE = 20000 };

/* The scene, in the order in which it runs. */
enum PassadoSceneStep {
    PASSADO_SCENE_START = 0,
    PASSADO_SCENE_START_AURA = 10,
    PASSADO_SCENE_START_SHOTS = 30,
    PASSADO_SCENE_SHOT_MOTION = 31,     /* the caster starts motion 186 */
    PASSADO_SCENE_END_SHOTS = 32,
    PASSADO_SCENE_WAIT_BRIGHTEN = 20,
    PASSADO_SCENE_BRIGHTEN = 21,
    PASSADO_SCENE_END = 10000
};

/* The caster. MOTION_n starts that motion. */
enum PassadoCasterStep {
    PASSADO_CASTER_MOTION_184 = 0,
    PASSADO_CASTER_MOTION_185 = 1,      /* then waits for the scene task */
    PASSADO_CASTER_MOTION_186 = 10,
    PASSADO_CASTER_MOTION_186_WAITS = 11,
    PASSADO_CASTER_MOTION_187 = 20,
    PASSADO_CASTER_MOTION_187_ENDS = 21
};

/* The glowing copy of the caster, in the order in which it runs. */
enum PassadoGlowStep {
    PASSADO_GLOW_DIM = 0,
    PASSADO_GLOW_DIM_WAITS = 1,
    PASSADO_GLOW_BEFORE_PULSES = 30,
    PASSADO_GLOW_BEFORE_PULSES_WAITS = 31,
    PASSADO_GLOW_PULSES = 32,           /* 16 */
    PASSADO_GLOW_LAST_PULSE_FADES = 33,
    PASSADO_GLOW_AFTER_PULSES = 10,
    PASSADO_GLOW_AFTER_PULSES_WAITS = 11,
    PASSADO_GLOW_BRIGHTEN = 12,         /* then the caster itself is drawn again */
    PASSADO_GLOW_END = 13
};

/* The aura at the caster. */
enum PassadoAuraStep {
    PASSADO_AURA_HOLDS = 0,             /* until the scene task goes on */
    PASSADO_AURA_FADE_OUT = 20,
    PASSADO_AURA_FADES_OUT = 21
};

/* Starts the volley, one at a time, until the scene task ends it. */
enum PassadoEmitterStep {
    PASSADO_EMITTER_START = 0,
    PASSADO_EMITTER_RUNS = 1,
    PASSADO_EMITTER_END = 10000
};

/* The volley of 16 needles. */
enum PassadoVolleyStep {
    PASSADO_VOLLEY_START = 0,
    PASSADO_VOLLEY_START_WAITS = 1,
    PASSADO_VOLLEY_SHOTS = 2,
    PASSADO_VOLLEY_END = 10000
};

/* A needle. */
enum PassadoNeedleStep {
    PASSADO_NEEDLE_START = 0,
    PASSADO_NEEDLE_FADES = 1,
    PASSADO_NEEDLE_END = 10000
};

/* The hit of a needle. */
enum PassadoHitStep {
    PASSADO_HIT_START = 0,
    PASSADO_HIT_START_WAITS = 1,
    PASSADO_HIT_WAIT_PARTICLE = 10000
};

/* What the tasks take from the file of the effect, named after the task that uses it. */
enum PassadoParticle {
    PASSADO_PARTICLE_AURA = 0,
    PASSADO_PARTICLE_VOLLEY = 1,
    PASSADO_PARTICLE_HIT = 2
};

enum { PASSADO_SOUND_START = 0 };       /* at the caster; the code plays no other */
enum { PASSADO_MODEL_NEEDLE = 0 };
enum { PASSADO_TEXTURE_GLOW = 13 };     /* for the glowing copy of the caster */

#endif
