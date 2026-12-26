#ifndef FFX_EFFECT_START_STATES_H
#define FFX_EFFECT_START_STATES_H

/* The loading before an effect runs: g_start_state. */
enum EffectStartState {
    EFFECT_START_WAIT_CUE = 0,      /* op_et_cue_busy_check */
    EFFECT_START_WAIT_TEXTURES = 1,
    EFFECT_START_WAIT_SOUNDS = 2,
    EFFECT_START_WAIT_MOTION = 3,   /* MsEffectMotionLevel; many effects skip it */
    EFFECT_START_READY = 4
};

#endif
