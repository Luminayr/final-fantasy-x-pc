#ifndef OVL_09645_ANIMA_SUMMON_STEPS_H
#define OVL_09645_ANIMA_SUMMON_STEPS_H

/* The steps of the unused summoning of Anima. The scene task chooses the shots by writing g_camera_state; most steps
 * lead to the next number with `state++`. A step without a name only passes on. */

/* The camera. A step that HOLDS changes nothing and waits for the scene task. */
enum AnimaCameraStep {
    ANIMA_CAMERA_START = 60,            /* hides the characters, darkens the background */
    ANIMA_CAMERA_START_BLUR = 61,
    ANIMA_CAMERA_RISE = 62,             /* from here on the camera looks higher in each frame */
    ANIMA_CAMERA_FADE_BLUR_IN = 63,
    ANIMA_CAMERA_RISES = 64,            /* until the scene task goes on */

    ANIMA_CAMERA_BONE_SHOT = 70,        /* looks at a bone of the caster */
    ANIMA_CAMERA_SHOW_SUMMONER = 71,    /* after two seconds: the summoner, in a picture of his own */
    ANIMA_CAMERA_BONE_SHOT_HOLDS = 72,

    ANIMA_CAMERA_FADE_BLUR_OUT = 80,
    ANIMA_CAMERA_BLUR_HOLDS = 82,

    ANIMA_CAMERA_LAST_SHOT = 110,       /* the background gets its light back */
    ANIMA_CAMERA_START_LAST_BLUR = 111,
    ANIMA_CAMERA_LAST_BLUR_WAITS = 112, /* 75 frames, then the blur fades out */
    ANIMA_CAMERA_LAST_SHOT_HOLDS = 113,

    ANIMA_CAMERA_END = 10000
};

/* The scene, in the order in which it runs. The model is the extra one, 0x300F. */
enum AnimaSceneStep {
    ANIMA_SCENE_START = 0,
    ANIMA_SCENE_LOAD_MODEL = 54,
    ANIMA_SCENE_START_PARTICLE = 55,
    ANIMA_SCENE_PLACE_MODEL = 56,       /* at a bone of the caster, with two sounds */
    ANIMA_SCENE_WAIT_BONE_SHOT = 57,
    ANIMA_SCENE_WAIT_MODEL_LEAVES = 58, /* until 4.45 seconds, then the model moves away */
    ANIMA_SCENE_BIND_EFFECT = 70,
    ANIMA_SCENE_WAIT_LAST_SHOT = 71,    /* then the second motion of the caster */
    ANIMA_SCENE_WAIT_END = 80,
    ANIMA_SCENE_END = 10000,            /* ends the camera task */
    ANIMA_SCENE_FREE = 10001
};

#endif
