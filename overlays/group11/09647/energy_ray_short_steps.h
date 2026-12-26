#ifndef OVL_09647_ENERGY_RAY_SHORT_STEPS_H
#define OVL_09647_ENERGY_RAY_SHORT_STEPS_H

/* The steps of the short Energy Ray. The camera task and the scene task do not steer each other; both go by their own
 * clocks. A step without a name only passes on. */

/* The camera, in g_step. The shot depends on the kind of the target. */
enum EnergyRayCameraStep {
    RAY_CAMERA_START = 0,
    RAY_CAMERA_SET_TIME = 4,        /* the clock starts at 4.5 seconds */
    RAY_CAMERA_SWEEP_SHOT = 5,      /* looks at the start of the line that the beam sweeps, from the side of the
                                     * caster, and pans along it; or goes to the target shot */
    RAY_CAMERA_SWEEP_SHOT_MOVES = 6,
    RAY_CAMERA_TARGET_SHOT = 100,   /* for g_target_model_kind 1, places chosen by the model of the target */
    RAY_CAMERA_TARGET_SHOT_MOVES = 101
};

/* The scene. */
enum EnergyRaySceneStep {
    RAY_SCENE_START = 0,
    RAY_SCENE_PLACE_GLOW = 2,       /* only its matrix, nothing uses it */
    RAY_SCENE_RAISE_CASTER = 3,
    RAY_SCENE_PLACE_BEAM = 4,
    RAY_SCENE_FIRE_BEAM = 5,
    RAY_SCENE_END = 6
};

#endif
