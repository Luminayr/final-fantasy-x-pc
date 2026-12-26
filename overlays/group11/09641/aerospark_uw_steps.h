#ifndef OVL_09641_AEROSPARK_UW_STEPS_H
#define OVL_09641_AEROSPARK_UW_STEPS_H

/* The steps of Aerospark under water. The camera task runs by its own timers; the scene task only ends it by writing its
 * state. Most steps lead to the next number with `state++`. A step without a name only passes on. */

/* The camera. It starts with the first shot; nothing selects 0 and 1. A step that HOLDS changes nothing. */
enum AerosparkCameraStep {
    AEROSPARK_CAMERA_START = 0,
    AEROSPARK_CAMERA_START_HOLDS = 1,

    AEROSPARK_CAMERA_FIRST_SHOT = 900,          /* places the visible character, darkens the background */
    AEROSPARK_CAMERA_FIRST_SHOT_MOVES = 902,    /* then cuts to a tilted shot */
    AEROSPARK_CAMERA_SECOND_SHOT_MOVES = 903,
    AEROSPARK_CAMERA_SECOND_SHOT_WAITS = 904,   /* then the point it looks at goes down and the blur fades out */
    AEROSPARK_CAMERA_SECOND_SHOT_HOLDS = 905,

    AEROSPARK_CAMERA_END = 10000
};

/* The scene, in the order in which it runs. "Chr" is the character of g_caster_id, hidden at first. */
enum AerosparkSceneStep {
    AEROSPARK_SCENE_START = 0,
    AEROSPARK_SCENE_START_WAITS = 1,
    AEROSPARK_SCENE_SHOW_CHR = 90,
    AEROSPARK_SCENE_PLACE_CHR = 91,             /* with motion 179 */
    AEROSPARK_SCENE_BONE_PARTICLES = 92,
    AEROSPARK_SCENE_START_BLUR = 93,
    AEROSPARK_SCENE_PLAY_SOUND_2 = 94,
    AEROSPARK_SCENE_LAST_PARTICLE = 95,
    AEROSPARK_SCENE_BRIGHTEN = 96,
    AEROSPARK_SCENE_WAIT_END = 97,
    AEROSPARK_SCENE_END = 10000,
    AEROSPARK_SCENE_END_CAMERA = 10001,
    AEROSPARK_SCENE_FREE = 10002
};

#endif
