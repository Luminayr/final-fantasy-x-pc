#ifndef FFX_THORS_HAMMER_STEPS_H
#define FFX_THORS_HAMMER_STEPS_H

/* The steps of the two later versions of Thor's Hammer, 09653 (short) and 09657. The scene task steers the others by
 * writing their state: caster, camera and lightning arcs in both, the hits only in 09653. The two scenes have the same
 * step numbers up to 72. Most steps lead to the next number with `state++`; a step without a name only passes on, or
 * its meaning is not known. A step that HOLDS changes nothing and waits for the scene. */

enum { THOR_HAMMER_BONE = 114 }; /* bone of the caster where the charge builds up and the arcs begin */

enum ThorSceneStep {
    THOR_SCENE_START = 0,

    THOR_SCENE_SETUP_ARCS = 10,
    THOR_SCENE_SETUP_CHARGE = 11,
    THOR_SCENE_SETUP_RIGHT_HAND = 12,
    THOR_SCENE_SETUP_LEFT_HAND = 13,

    THOR_SCENE_GLOW = 20,                   /* only a matrix is set up, no particle starts */
    THOR_SCENE_SETUP_GLOW = 22,

    THOR_SCENE_BURST = 30,
    THOR_SCENE_START_BURST = 32,

    THOR_SCENE_BALL = 40,                   /* ball of lightning at the center of the targets */
    THOR_SCENE_TURN_TARGETS = 43,           /* passes on in 09657 */

    THOR_SCENE_CHARGE = 50,
    THOR_SCENE_START_CHARGE = 51,
    THOR_SCENE_CHARGE_WAITS = 52,           /* then releases the lightning */
    THOR_SCENE_LIGHTNING_RUNS = 53,         /* until its head has reached the end of the arc */

    THOR_SCENE_STRIKE = 60,
    THOR_SCENE_START_STRIKE = 61,
    THOR_SCENE_STRIKE_BLUR = 62,
    THOR_SCENE_STRIKE_FLASH = 63,
    THOR_SCENE_STRIKE_ENDS = 64,

    THOR_SCENE_SHOW_TARGETS = 70,           /* in 09653 they begin to fall */
    THOR_SCENE_FREE_ARCS = 71,
    THOR_SCENE_FLASH_FADES = 72,            /* 09657 also deals the damage and brightens the scene here */
    THOR_SCENE_BRIGHTEN = 73,               /* 09653 */
    THOR_SCENE_WAIT_END = 74,               /* 09653 */
    THOR_SCENE_UW_WAIT_END = 73,            /* 09657 */

    THOR_SCENE_END = 10000
};

/* The caster. The steps are named after the motion that they play; the scenes select only 50, 60 and the end. */
enum ThorCasterStep {
    THOR_CASTER_IDLE = 0,
    THOR_CASTER_PLAY_B8 = 10,
    THOR_CASTER_WAIT_B8 = 11,
    THOR_CASTER_PLAY_B9 = 20,
    THOR_CASTER_HOLDS_B9 = 21,
    THOR_CASTER_PLAY_BA = 30,
    THOR_CASTER_WAIT_BA = 31,
    THOR_CASTER_PLAY_BB = 40,
    THOR_CASTER_HOLDS_BB = 41,
    THOR_CASTER_KEEP_MOTION = 50,
    THOR_CASTER_HOLDS_MOTION = 51,
    THOR_CASTER_PLAY_BD = 60,               /* when the lightning is released */
    THOR_CASTER_WAIT_BD = 61,               /* then plays BC */
    THOR_CASTER_HOLDS_BC = 62,
    THOR_CASTER_END = 10000
};

enum ThorCameraStep {
    THOR_CAMERA_START = 0,
    THOR_CAMERA_START_HOLDS = 1,

    /* Looks at a second tracker that runs along the arc ahead of the lightning, until the lightning has reached the end. */
    THOR_CAMERA_FOLLOW_LIGHTNING = 400,
    THOR_CAMERA_FOLLOW_SETS_DAMPING = 401,
    THOR_CAMERA_FOLLOWS_LIGHTNING = 402,
    THOR_CAMERA_FOLLOW_HOLDS = 403,

    /* The first step (*_camera_start): creates caster, light, targets and camera. */
    THOR_CAMERA_OPENING = 410,
    THOR_CAMERA_OPENING_MOVES = 412,
    THOR_CAMERA_OPENING_HOLDS = 413,

    THOR_CAMERA_TARGETS = 700,
    THOR_CAMERA_TARGETS_HOLDS = 701,

    THOR_CAMERA_END = 10000
};

/* The lightning along the arcs. */
enum ThorArcsStep {
    THOR_ARCS_SETUP = 0,
    THOR_ARCS_RELEASE = 30,
    THOR_ARCS_RUN = 31,                     /* the head moves on along the arc */
    THOR_ARCS_END = 10000
};

/* The hits, only in 09653. */
enum ThorHitsStep {
    THOR_HITS_IDLE = 0,
    THOR_HITS_TURN_TARGETS = 10,
    THOR_HITS_FALL = 20,
    THOR_HITS_WAIT_LANDING = 21,            /* particle, vibration and sound for each target that lands */
    THOR_HITS_LANDED = 22,
    THOR_HITS_CLEAR_FRAMES = 30,
    THOR_HITS_WAITS = 31,
    THOR_HITS_END = 10000
};

#endif
