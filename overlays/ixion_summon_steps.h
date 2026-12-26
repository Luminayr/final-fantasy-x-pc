#ifndef FFX_IXION_SUMMON_STEPS_H
#define FFX_IXION_SUMMON_STEPS_H

/* The steps of the summons of Ixion (09114) and Dark Ixion (09614). Both have a camera task and a scene task with the
 * same step numbers; the scene task chooses the shots by writing the state of the camera task. Most steps lead to the
 * next number with `state++`. A step without a name only passes on, or its meaning is not known.
 * The "hidden character" is the one of g_caster_id, which the scene hides at its start and shows later. */

/* Bone of the hidden character: the last particle and the center of the blur follow it; in the step BONE_SHOT the
 * camera looks at the place that it has at that moment. */
enum { IXION_FOCUS_BONE = 114 };

/* The camera. A step that HOLDS changes nothing and waits for the scene task. */
enum IxionCameraStep {
    IXION_CAMERA_START = 0,
    IXION_CAMERA_START_HOLDS = 1,

    /* The first step (*_camera_start): places the visible character and hides all others in the battle (09114: not in
     * battle scene 0x02370000). */
    IXION_CAMERA_OPENING = 150,
    IXION_CAMERA_OPENING_MOVES = 151,
    IXION_CAMERA_OPENING_BLUR_FADES = 152,
    IXION_CAMERA_OPENING_HOLDS = 153,

    IXION_CAMERA_FLASH = 160,
    IXION_CAMERA_FLASH_WAITS = 161,         /* flashes, then goes to IXION_CAMERA_APPROACH */

    /* The picture slides in from the side while the camera turns. */
    IXION_CAMERA_SLIDE = 170,
    IXION_CAMERA_SLIDE_MOVES = 172,

    IXION_CAMERA_STOP_APPROACH = 180,
    IXION_CAMERA_APPROACH_STOPPED = 181,

    IXION_CAMERA_APPROACH = 200,
    IXION_CAMERA_APPROACH_MOVES = 201,
    IXION_CAMERA_APPROACH_HOLDS = 202,

    /* Turns around two axes, each up to a limit, and goes back to a distance of 30. */
    IXION_CAMERA_TILT = 400,
    IXION_CAMERA_TILT_BLUR_ENDS = 401,
    IXION_CAMERA_TILT_MOVES = 402,

    /* Turns around one axis faster and faster and goes back to a distance of 30. */
    IXION_CAMERA_TURN = 410,
    IXION_CAMERA_TURN_SHIFTS_PICTURE = 411,
    IXION_CAMERA_TURN_WAITS = 412,
    IXION_CAMERA_TURN_MOVES = 413,

    /* The camera stands beside the start position and looks at the place where the focus bone is at that moment.
     * Neither scene selects 702 to 705. */
    IXION_CAMERA_BONE_SHOT = 700,
    IXION_CAMERA_BONE_SHOT_HOLDS = 701,
    IXION_CAMERA_BONE_SHOT_MOVES = 702,

    IXION_CAMERA_STOP = 800,
    IXION_CAMERA_STOPPED = 801,

    IXION_CAMERA_ARRIVAL = 900,
    IXION_CAMERA_ARRIVAL_APPROACHES = 901,  /* then cuts to a tilted shot from the side */
    IXION_CAMERA_ARRIVAL_GOES_BACK = 902,
    IXION_CAMERA_ARRIVAL_WAITS = 903,
    IXION_CAMERA_ARRIVAL_HOLDS = 904,

    IXION_CAMERA_RISE = 1000,
    IXION_CAMERA_RISE_STARTS_BLUR = 1002,
    IXION_CAMERA_RISE_MOVES = 1003,
    IXION_CAMERA_RISE_HOLDS = 1004,

    IXION_CAMERA_END = 10000
};

/* The scene, in the order of the numbers. It runs 0, 10-12, 30-32, 60-62, 50-52, 40-41, 70-73, 20-22, 100-104, 90-96,
 * 10000-10002. 09614 leaves out 20 to 22 and passes through 40 to 52 (40 waits for the textures in both). Neither scene
 * selects 80. */
enum IxionSceneStep {
    IXION_SCENE_START = 0,
    IXION_SCENE_DARKEN = 10,
    IXION_SCENE_PLACE_CHR = 12,             /* the hidden character, and the first particle at the other one */

    IXION_SCENE_SLIDE_SHOT = 20,
    IXION_SCENE_STOP_PARTICLES = 21,
    IXION_SCENE_SLIDE_SHOT_WAITS = 22,

    IXION_SCENE_START_FLASH_SHOT = 30,      /* with the second particle and its sound */
    IXION_SCENE_START_BLUR = 32,

    IXION_SCENE_WAIT_TEXTURES = 40,

    IXION_SCENE_START_TURN_SHOT = 50,
    IXION_SCENE_LOAD_TEXTURES = 51,
    IXION_SCENE_START_ARC = 52,             /* arc from the weapon, with three particles */

    IXION_SCENE_FLASH = 60,
    IXION_SCENE_FLASH_FADES = 62,

    IXION_SCENE_BIND_EFFECT = 70,
    IXION_SCENE_SHOW_CHR = 71,              /* the hidden character becomes visible */
    IXION_SCENE_CHR_SLOWS_DOWN = 73,

    IXION_SCENE_PLACE_APPROACH = 80,
    IXION_SCENE_APPROACH = 81,

    IXION_SCENE_ARRIVAL = 90,
    IXION_SCENE_PLACE_ARRIVAL = 91,
    IXION_SCENE_BONE_PARTICLES = 92,
    IXION_SCENE_PLAY_SOUND_5 = 93,
    IXION_SCENE_LAST_PARTICLE = 94,         /* at the focus bone */
    IXION_SCENE_BRIGHTEN = 95,
    IXION_SCENE_WAIT_END = 96,

    IXION_SCENE_RISE_SHOT = 100,
    IXION_SCENE_RESUME_PARTICLES = 101,
    IXION_SCENE_SPRITE_BURST = 102,         /* with a flash */
    IXION_SCENE_START_RISE = 103,
    IXION_SCENE_RISE = 104,

    IXION_SCENE_END = 10000,
    IXION_SCENE_END_CAMERA = 10001,
    IXION_SCENE_FREE = 10002,
    IXION_SCENE_DONE = 20000                /* only 09114 */
};

#endif
