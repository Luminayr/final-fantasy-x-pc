#ifndef OVL_09617_TRIUMPHANT_GRASP_STEPS_H
#define OVL_09617_TRIUMPHANT_GRASP_STEPS_H

/* The steps of Triumphant Grasp. The scene task starts the other tasks and the particles at the caster and deals the first
 * damage; then it waits. Each task has its own timers, and the scene ends when the grab and the caster are DONE. Most steps
 * lead to the next number with `state++`. */

/* The scene, in the order in which it runs. A WAIT step sets the timer for the one after it; the last two wait for
 * the tasks. */
enum GraspSceneStep {
    GRASP_SCENE_START = 0,
    GRASP_SCENE_WAIT_EYES = 10,
    GRASP_SCENE_START_EYES = 11,        /* particles at the eyes of the caster */
    GRASP_SCENE_WAIT_PALM = 20,
    GRASP_SCENE_START_PALM = 21,        /* particle in the hand */
    GRASP_SCENE_WAIT_GROW = 30,
    GRASP_SCENE_START_GROW = 31,        /* second particle in the hand, which grows */
    GRASP_SCENE_WAIT_BLAST = 50,
    GRASP_SCENE_START_BLAST = 51,       /* the palm particle fades out */
    GRASP_SCENE_DAMAGE = 52,
    GRASP_SCENE_PALM_FADES = 53,
    GRASP_SCENE_WAIT_GRAB = 10000,
    GRASP_SCENE_WAIT_CASTER = 10001
};

/* The caster. MOTION_n starts the motion in column n of g_caster_motion_ids. */
enum GraspCasterStep {
    GRASP_CASTER_MOTION_0 = 0,
    GRASP_CASTER_MOTION_1 = 1,
    GRASP_CASTER_MOTION_1_WAITS = 2,
    GRASP_CASTER_MOTION_2 = 10,
    GRASP_CASTER_MOTION_3 = 11,
    GRASP_CASTER_MOTION_3_WAITS = 12,
    GRASP_CASTER_MOTION_4 = 10000,
    GRASP_CASTER_MOTION_4_ENDS = 10001,
    GRASP_CASTER_DONE = 20000
};

/* The grab of the target. */
enum GraspGrabStep {
    GRASP_GRAB_START = 0,
    GRASP_GRAB_START_WAITS = 1,
    GRASP_GRAB_TAKE = 10,               /* the target follows the hand from here on */
    GRASP_GRAB_TAKE_WAITS = 11,
    GRASP_GRAB_THROW = 20,
    GRASP_GRAB_THROW_MOVES = 21,
    GRASP_GRAB_LANDING = 30,            /* hit particle, sound and damage */
    GRASP_GRAB_END = 10000,
    GRASP_GRAB_DONE = 20000
};

/* The particle that grows. */
enum GraspScaleStep {
    GRASP_SCALE_START = 0,
    GRASP_SCALE_GROWS = 1,
    GRASP_SCALE_WAIT_PARTICLE = 10000,
    GRASP_SCALE_DONE = 20000
};

#endif
