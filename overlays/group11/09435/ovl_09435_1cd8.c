/* Effect 09435 (Slice & Dice): starts the dash to the next target, at 3.5 units per frame and with at most 301 frames.
 * Before the first one the way is computed, the caster turns in 6 frames and his run begins. The dash goes to the point
 * beside the target first, or with fixed points to the middle between the two; the end behind it is kept for later. */
#include "motion.h"
#include "p8_api.h"

extern const P8MotCmd g_dash_motion_cmds[];

void slice_dice_dash_setup(TargetMotion_09435 *motion)
{
    float position[4];
    float offset[4];
    float rotation[4];
    int frames;

    if (motion->next == 0) {
        effect_target_get_pos(-1, motion->pivot, 0);
        slice_dice_compute_dash_path(motion);
        copy_vec4_a3(motion->turnRotation, motion->targetRotation);
        motion->turnFrames = 6;
        motion->alternateSide = 1;
        effect_motion_seq_init(-1, &g_caster_motion_seq, g_dash_motion_cmds);
    }
    effect_target_get_pos(-1, position, 0);
    frames = (int)(vec3_distance_xz(position, motion->destination) / 3.5f);
    if (frames > 300) {
        frames = 300;
    }
    frames++;
    motion->duration = frames;
    motion->remaining = frames;
    copy_vec4_a3(motion->waypoint, motion->approach);
    copy_vec4_a3(motion->start, position);
    copy_vec4_a3(motion->end, motion->waypoint);
    copy_vec4_a3(motion->pivot, motion->destination);

    motion->velocity[0] = 0.0f;
    motion->velocity[1] = 0.0f;
    motion->velocity[2] = 0.0f;
    motion->velocity[3] = 0.0f;
    rotation[0] = 0.0f;
    rotation[1] = motion->targetRotation[1];
    rotation[2] = 0.0f;
    rotation[3] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = -3.5f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, motion->velocity, offset);
}
