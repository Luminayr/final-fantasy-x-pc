#ifndef FFX_OVERLAY_LIMIT_WINDOW_STAGES_H
#define FFX_OVERLAY_LIMIT_WINDOW_STAGES_H

/* The window for the input of an overdrive: g_limit_stage. */
enum LimitWindowStage {
    LIMIT_WINDOW_FADES_IN = 0,
    LIMIT_WINDOW_RUNS = 1,      /* until MsEffectLimitSync has a result */
    LIMIT_WINDOW_FADES_OUT = 2,
    LIMIT_WINDOW_DONE = 3
};

#endif
