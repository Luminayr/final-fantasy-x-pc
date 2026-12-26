#ifndef FFX_09621_JECHT_SHOT_STEPS_H
#define FFX_09621_JECHT_SHOT_STEPS_H

/* The steps of the tasks of Jecht Shot. The scene waits for steps of the camera and sets those of the targets; the
 * other tasks run by their own timers. Most steps lead to the next number with `state++`; a step without a name only
 * passes on or does nothing. The groups are listed in the order in which they run, which is not that of the numbers. */

enum { JECHT_TASK_FINISHED = 20000 };       /* state of a task that has unlinked itself */
enum { JECHT_DEBRIS_COUNT = 20 };           /* pieces of the broken meteor */

enum JechtSceneStep {
    JECHT_SCENE_SETUP = 0,
    JECHT_SCENE_SETUP_EYE_GLOWS = 10,

    JECHT_SCENE_WAIT_EFFECT = 20,
    JECHT_SCENE_START_EFFECT = 21,

    JECHT_SCENE_WAIT_BURST = 40,
    JECHT_SCENE_START_BURST = 42,

    JECHT_SCENE_WAIT_FLASH = 30,
    JECHT_SCENE_START_FLASH = 31,
    JECHT_SCENE_START_METEOR = 32,

    JECHT_SCENE_HIDE_EFFECT = 50,           /* as soon as the camera shows the meteor */
    JECHT_SCENE_SHOW_EFFECT = 51,           /* as soon as the camera is above the caster */

    JECHT_SCENE_WAIT_IMPACT = 60,
    JECHT_SCENE_IMPACT = 62,                /* particle at the point the camera looks at, first hit */
    JECHT_SCENE_SECOND_IMPACT = 63,
    JECHT_SCENE_SECOND_IMPACT_ENDS = 64,
    JECHT_SCENE_DAMAGE = 65,
    JECHT_SCENE_WAIT_END = 66,

    JECHT_SCENE_END = 10000,
    JECHT_SCENE_END_FREE = 10001            /* when caster and meteor are finished */
};

enum JechtCameraStep {
    JECHT_CAMERA_SETUP = 0,

    JECHT_CAMERA_OPENING = 100,
    JECHT_CAMERA_OPENING_MOVES = 101,

    JECHT_CAMERA_EFFECT = 150,              /* looks at the caster; stands beside the place where the scene starts its effect */
    JECHT_CAMERA_EFFECT_TURNS = 151,

    JECHT_CAMERA_BURST = 160,               /* the place where the energy bursts */
    JECHT_CAMERA_BURST_MOVES = 161,
    JECHT_CAMERA_BURST_MOVES_FAST = 162,

    JECHT_CAMERA_METEOR = 170,              /* follows the falling meteor up to 173 */
    JECHT_CAMERA_METEOR_FALLS = 171,
    JECHT_CAMERA_METEOR_SHAKES = 172,
    JECHT_CAMERA_METEOR_SHAKE_FADES = 173,

    JECHT_CAMERA_ABOVE_CASTER = 410,
    JECHT_CAMERA_ABOVE_FREE_FLARE = 411,
    JECHT_CAMERA_ABOVE_MOVES = 412,
    JECHT_CAMERA_ABOVE_TURNS = 413,
    JECHT_CAMERA_ABOVE_MOVES_FAST = 414,

    JECHT_CAMERA_TARGETS = 500,
    JECHT_CAMERA_TARGETS_APPROACH = 501,    /* the focus moves to the center of the targets */
    JECHT_CAMERA_TARGETS_TURNS = 502,

    JECHT_CAMERA_CASTER = 600,              /* shows the caster again */
    JECHT_CAMERA_CASTER_HOLDS = 601,

    JECHT_CAMERA_END = 10000,
    JECHT_CAMERA_END_FREE = 10001
};

/* The caster. The steps are named after the motion that they play or wait for. */
enum JechtCasterStep {
    JECHT_CASTER_WAIT = 0,
    JECHT_CASTER_PLAY_E2 = 1,
    JECHT_CASTER_WAIT_E2 = 2,

    JECHT_CASTER_PLAY_E3 = 30,
    JECHT_CASTER_PLAY_E4 = 31,
    JECHT_CASTER_WAIT_E4 = 32,              /* then hides the caster */

    JECHT_CASTER_HIDDEN = 10,
    JECHT_CASTER_PLAY_E5 = 11,
    JECHT_CASTER_E5_FLIES = 12,
    JECHT_CASTER_E5_TURNS = 13,
    JECHT_CASTER_WAIT_E5 = 14,              /* then hides the caster */

    JECHT_CASTER_RETURN = 10000,            /* to the position at the start */
    JECHT_CASTER_PLAY_E6 = 10001,
    JECHT_CASTER_WAIT_E6 = 10002
};

enum JechtMeteorStep {
    JECHT_METEOR_WAIT = 0,
    JECHT_METEOR_SETUP_GLOW = 1,
    JECHT_METEOR_WAIT_FALL = 2,

    JECHT_METEOR_FALL = 20,
    JECHT_METEOR_FALLS_GROWS = 21,
    JECHT_METEOR_FALLS = 22,

    JECHT_METEOR_AT_CASTER = 50,            /* follows a bone of the caster up to 32 */
    JECHT_METEOR_CHANGE_GLOW = 51,
    JECHT_METEOR_SPIN_SLOWS = 52,
    JECHT_METEOR_SPIN_STOPPED = 53,

    JECHT_METEOR_WAIT_FADE = 30,
    JECHT_METEOR_FADE_GLOW = 31,
    JECHT_METEOR_FREE_GLOW = 32,

    JECHT_METEOR_LEAVE_CASTER = 10,
    JECHT_METEOR_FLIES_TO_TARGETS = 11,

    JECHT_METEOR_BREAK = 60,
    JECHT_METEOR_PIECES_FLY = 61,           /* until all pieces are finished */

    JECHT_METEOR_END = 10000
};

enum JechtDebrisStep {
    JECHT_DEBRIS_SET_DELAY = 0,
    JECHT_DEBRIS_WAITS = 1,
    JECHT_DEBRIS_FADES = 2,
    JECHT_DEBRIS_END = 10000
};

/* The energy that gathers and bursts. */
enum JechtBurstStep {
    JECHT_BURST_GATHER = 0,
    JECHT_BURST_GATHERS = 1,
    JECHT_BURST_SHRINKS = 2,
    JECHT_BURST_LOAD_TEXTURES = 10,
    JECHT_BURST_START = 11,                 /* when the textures are there */
    JECHT_BURST_END = 10000
};

/* The targets. Each step waits for the end of the motion before it and plays the one in its name. */
enum JechtHitStep {
    JECHT_HIT_FIRST_PLAY_24 = 0,
    JECHT_HIT_FIRST_PLAY_25 = 1,
    JECHT_HIT_SECOND = 50,                  /* plays 64 at once */
    JECHT_HIT_SECOND_PLAY_24 = 51,
    JECHT_HIT_SECOND_PLAY_25 = 52,
    JECHT_HIT_DAMAGE = 10000,
    JECHT_HIT_WAIT_END = 10001
};

#endif
