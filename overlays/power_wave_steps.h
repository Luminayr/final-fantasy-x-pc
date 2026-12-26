#ifndef FFX_POWER_WAVE_STEPS_H
#define FFX_POWER_WAVE_STEPS_H

/* The steps of Power Wave, the same in 09622 and 09693. Every task runs by its own timers; the scene ends when both
 * casters and both beams are finished. Most steps lead to the next number with `state++`. */

enum { POWER_WAVE_FINISHED = 20000 };       /* state of a task that has unlinked itself; tested as a mask */

enum PowerWaveSceneStep {
    POWER_WAVE_SCENE_SETUP = 0,             /* starts the casters */
    POWER_WAVE_SCENE_FLASH = 1,
    POWER_WAVE_SCENE_WAIT_BEAMS = 10,
    POWER_WAVE_SCENE_START_BEAMS = 11,
    POWER_WAVE_SCENE_START_GLOW = 12,
    POWER_WAVE_SCENE_WAIT_END = 13,         /* 09622: for the motion of the leader, then shows the others again */
    POWER_WAVE_SCENE_END = 10000
};

/* The two at the sides. The steps are named after the motion that they play or wait for. */
enum PowerWaveCasterStep {
    POWER_WAVE_CASTER_PLAY_178 = 0,
    POWER_WAVE_CASTER_PLAY_179 = 1,         /* and starts the first particle */
    POWER_WAVE_CASTER_HOLDS_179 = 2,
    POWER_WAVE_CASTER_SECOND_PARTICLE = 10,
    POWER_WAVE_CASTER_WAIT_PARTICLE = 11,
    POWER_WAVE_CASTER_PLAY_180 = 20,
    POWER_WAVE_CASTER_WAIT_180 = 21
};

/* The beams between one of them and the leader: two in 09622, one in 09693, where the first target is the leader.
 * In the order in which the steps run. */
enum PowerWaveBeamStep {
    POWER_WAVE_BEAM_RAMP = 0,
    POWER_WAVE_BEAM_RAMPS = 1,              /* raises PairPalette.f24 to 0.7 */
    POWER_WAVE_BEAM_HOLD = 10,
    POWER_WAVE_BEAM_HOLDS = 11,
    POWER_WAVE_BEAM_WAIT_FADE = 40,
    POWER_WAVE_BEAM_START_FADE = 41,
    POWER_WAVE_BEAM_FADES = 42,
    POWER_WAVE_BEAM_END = 20
};

/* The glowing copy of the leader's model. */
enum PowerWaveGlowStep {
    POWER_WAVE_GLOW_START = 0,
    POWER_WAVE_GLOW_APPEARS = 1,
    POWER_WAVE_GLOW_HOLDS = 2,
    POWER_WAVE_GLOW_FADES = 3,
    POWER_WAVE_GLOW_DONE = 10,
    POWER_WAVE_GLOW_END = 11
};

#endif
