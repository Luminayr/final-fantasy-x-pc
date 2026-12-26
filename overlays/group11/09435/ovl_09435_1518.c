/* Overlay 09435: Slice & Dice, the way of a dash where the way points are fixed: to one end of a line given by the
 * battle scene, or by the model of the target and then turned with it. The dashes go to the two ends in turn. */
#include "motion.h"

extern float g_scene_dash_waypoints[][4];
extern float g_target_dash_waypoints[][4];

void slice_dice_select_preset_waypoint(TargetMotion_09435 *motion)
{
    float position[4];
    float point[4];
    float middle[4];
    float rotation[4];
    float turnedEnds[4];
    float *ends;                /* x and z of the one end, x and z of the other */

    if (motion->preset != -2) {
        ends = g_scene_dash_waypoints[motion->preset];
    } else {
        ends = g_target_dash_waypoints[motion->alternate];
        /* points round the first target, turned with it */
        rotation[0] = 0.0f;
        rotation[1] = effect_target_get_yaw(0);
        rotation[2] = 0.0f;
        rotation[3] = 0.0f;
        effect_target_get_pos(0, position, 0);
        point[0] = ends[0];
        point[1] = 0.0f;
        point[2] = ends[1];
        point[3] = 1.0f;
        vec3_add_rotated_offset(rotation, position, point);
        turnedEnds[0] = position[0];
        turnedEnds[1] = position[2];
        effect_target_get_pos(0, position, 0);
        point[0] = ends[2];
        point[1] = 0.0f;
        point[2] = ends[3];
        point[3] = 1.0f;
        vec3_add_rotated_offset(rotation, position, point);
        turnedEnds[2] = position[0];
        turnedEnds[3] = position[2];
        ends = turnedEnds;
    }

    if (motion->alternateSide != 0 && (motion->next & 1) == 0) {
        point[0] = ends[2];
        point[2] = ends[3];
    } else {
        point[0] = ends[0];
        point[2] = ends[1];
    }

    MMI_COPY_VEC_A3(position, motion->pivot);
    point[1] = position[1];
    point[3] = 1.0f;
    vec3_dir_to_pitch_yaw(rotation, position, point);
    rotation[0] = 0.0f;
    rotation[2] = 0.0f;
    /* the caster goes by way of the middle between the two points */
    middle[0] = ends[0] + (ends[2] - ends[0]) * 0.5f;
    middle[1] = position[1];
    middle[2] = ends[1] + (ends[3] - ends[1]) * 0.5f;
    middle[3] = 1.0f;
    MMI_COPY_VEC_A3(motion->approach, middle);
    MMI_COPY_VEC_A3(motion->destination, point);

    motion->initialRotation[0] = 0.0f;
    motion->initialRotation[1] = effect_target_get_yaw(-1);
    motion->initialRotation[2] = 0.0f;
    motion->initialRotation[3] = 0.0f;
    MMI_COPY_VEC_A3(motion->targetRotation, rotation);

    effect_target_get_pos(0, point, 0);
    vec3_dir_to_pitch_yaw(rotation, position, point);
    if (motion->targetRotation[1] <= angle_unwrap_signed(motion->targetRotation[1], rotation[1])) {
        motion->side = 0;
    } else {
        motion->side = 1;
    }
}
