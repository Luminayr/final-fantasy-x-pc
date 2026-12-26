/* Effect 09435 (Slice & Dice): the way of the caster from one target to the next. On which side he passes follows
 * from the angle to the target after it; if there is none or it is the same one, the first side is random. If a
 * point lies outside of the arena he takes the other side or goes straight at the target. */
#include "motion.h"
#include "ovl_resident.h"

extern double fabs(double);

static __inline__ float target_clearance(int targetId)
{
    return effect_target_get_width(targetId) + 7.0f;
}

/* Sets the way to the next target: beside it (`approach`), then on behind it (`destination`). */
void slice_dice_compute_dash_path(TargetMotion_09435 *motion)
{
    float pivot[4];
    float target[4];
    float position[4];
    float nextTarget[4];
    float rotation[4];
    float nextRotation[4];
    float offset[4];
    float center[4];
    float intersection[4];
    int targetId;
    int through;
    float dist;

    if (motion->preset != -1) {
        slice_dice_select_preset_waypoint(motion);
        return;
    }

    /* behind the end of the list: the last target once more */
    if (motion->next >= motion->count) {
        targetId = motion->targets[motion->next - 1];
    } else {
        targetId = motion->targets[motion->next];
    }

    MMI_COPY_VEC_A3(pivot, motion->pivot);
    effect_target_get_pos(targetId, target, 0);
    vec3_dir_to_pitch_yaw(rotation, pivot, target);
    rotation[0] = 0.0f;
    rotation[2] = 0.0f;

    /* The side follows from the angle between this target and the one after it: up to 20 degrees one side, above that
     * the other. If there is no other target, chance decides at the first dash, later the side stays. */
    if (motion->next + 1 < motion->count) {
        int next = motion->targets[motion->next + 1];

        if (targetId != next) {
            effect_target_get_pos(next, nextTarget, 0);
            vec3_dir_to_pitch_yaw(nextRotation, pivot, nextTarget);
            nextRotation[1] = angle_unwrap_signed(rotation[1], nextRotation[1]);
            if (fabs(nextRotation[1] - rotation[1]) < 0.3490658700466156) {
                if (rotation[1] <= nextRotation[1]) {
                    motion->side = 0;
                } else {
                    motion->side = 1;
                }
            } else {
                if (rotation[1] <= nextRotation[1]) {
                    motion->side = 1;
                } else {
                    motion->side = 0;
                }
            }
        } else if (motion->next == 0) {
            if ((MsRnd() & 1) == 0) {
                motion->side = 1;
            } else {
                motion->side = 0;
            }
        }
    } else if (motion->next == 0) {
        if ((MsRnd() & 1) == 0) {
            motion->side = 1;
        } else {
            motion->side = 0;
        }
    }

    /* the point beside the target: its width and 7 units away from it */
    MMI_COPY_VEC_A3(position, target);
    {
        float side = target_clearance(targetId);

        if (motion->side != 0) {
            offset[0] = -side;
        } else {
            offset[0] = side;
        }
        offset[1] = 0.0f;
        offset[2] = 0.0f;
        offset[3] = 1.0f;
    }
    vec3_add_rotated_offset(rotation, position, offset);

    through = 0;
    effect_get_map_center(center);
    /* outside of the arena: the same on the other side */
    if (motion->limitRadius == 1 && vec3_distance_xz(center, position) > motion->radius) {
        MMI_COPY_VEC_A3(position, target);
        {
            float side = target_clearance(targetId);

            if (motion->side == 0) {
                offset[0] = -side;
            } else {
                offset[0] = side;
            }
            offset[1] = 0.0f;
            offset[2] = 0.0f;
            offset[3] = 1.0f;
        }
        vec3_add_rotated_offset(rotation, position, offset);
        /* outside there, too: the dash ends in front of the target; within 10 units of the edge it stops 10 units
         * earlier, outside it is cut to the edge first */
        if (vec3_distance_xz(center, position) > motion->radius) {
            MMI_COPY_VEC_A3(position, target);
            offset[0] = 0.0f;
            offset[1] = 0.0f;
            offset[2] = target_clearance(targetId);
            offset[3] = 1.0f;
            vec3_add_rotated_offset(rotation, position, offset);
            dist = vec3_distance_xz(center, position);
            if (dist > motion->radius) {
                slice_dice_intersect_arena_circle(intersection, pivot, position, motion->radius);
                position[0] = intersection[0];
                position[2] = intersection[2];
                offset[0] = 0.0f;
                offset[1] = 0.0f;
                offset[2] = 10.0f;
                offset[3] = 1.0f;
                vec3_add_rotated_offset(rotation, position, offset);
            } else if (dist > motion->radius - 10.0f) {
                offset[0] = 0.0f;
                offset[1] = 0.0f;
                offset[2] = 10.0f;
                offset[3] = 1.0f;
                vec3_add_rotated_offset(rotation, position, offset);
            }
            through = 1;
        } else if (motion->side == 0) {
            motion->side = 1;
        } else {
            motion->side = 0;
        }
    }

    MMI_COPY_VEC_A3(motion->approach, position);
    /* the end of the dash: 32 units beyond that point; within 10 units of the edge 10 units earlier, outside it is
     * cut to the edge first */
    if (through == 0) {
        vec3_dir_to_pitch_yaw(rotation, pivot, position);
        rotation[0] = 0.0f;
        rotation[2] = 0.0f;
        offset[0] = 0.0f;
        offset[1] = 0.0f;
        offset[2] = -32.0f;
        offset[3] = 1.0f;
        vec3_add_rotated_offset(rotation, position, offset);
        MMI_COPY_VEC_A3(motion->destination, position);
        if (motion->limitRadius == 1) {
            dist = vec3_distance_xz(center, position);
            if (dist > motion->radius) {
                slice_dice_intersect_arena_circle(intersection, pivot, position, motion->radius);
                motion->destination[0] = intersection[0];
                motion->destination[2] = intersection[2];
                offset[0] = 0.0f;
                offset[1] = 0.0f;
                offset[2] = 10.0f;
                offset[3] = 1.0f;
                vec3_add_rotated_offset(rotation, motion->destination, offset);
            } else if (dist > motion->radius - 10.0f) {
                offset[0] = 0.0f;
                offset[1] = 0.0f;
                offset[2] = 10.0f;
                offset[3] = 1.0f;
                vec3_add_rotated_offset(rotation, motion->destination, offset);
            }
        }
    } else {
        MMI_COPY_VEC_A3(motion->destination, position);
    }

    /* the caster turns from where he looks now to the direction of the dash */
    motion->initialRotation[0] = 0.0f;
    motion->initialRotation[1] = effect_target_get_yaw(-1);
    motion->initialRotation[2] = 0.0f;
    motion->initialRotation[3] = 0.0f;
    MMI_COPY_VEC_A3(motion->targetRotation, rotation);
}
