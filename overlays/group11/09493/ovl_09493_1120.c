/* Effect 09493 (Energy Rain, underwater): plans how the caster swims backwards: in 60 frames to a point 30 units behind
 * his place and 10 above it, where he looks at the center of the targets. The afterimage of his weapon starts. */
#include "common.h"
#include "vector_ops.h"
#include "ovl_resident.h"
#include "scene.h"

void energy_rain_uw_plan_swim_back(void)
{
    float position[4];
    float offset[4];
    float rotation[4];
    EnergyRainWork *work = g_scene_work;
    int frames;

    copy_vec(position, &work->origin);
    rotation[0] = 0.0f;
    rotation[1] = work->yaw;
    rotation[2] = 0.0f;
    rotation[3] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = -10.0f;
    offset[2] = 30.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rotation, position, offset);
    work->returnRotation.f[1] = work->yaw;
    vec3_distance(&work->casterPosition, position);
    frames = 60;
    copy_vec(&work->swimPosition, position);
    work->swimFrames = frames;
    work->swimDuration = frames;
    effect_targets_get_center_pos(&work->targetCenter);
    vec3_dir_to_pitch_yaw(&work->returnRotation, position, &work->targetCenter);
    work->afterimage = op_et_weapon_afterimage(effect_target_get_handle(-1), 0, 0, 0, 0, 0, 0);
}
