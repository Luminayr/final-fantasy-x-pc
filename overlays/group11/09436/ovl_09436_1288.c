/* Effect 09436 (Energy Rain): plans the dash to a point in front of the closest target, 20 units and its width away,
 * at 3 units per frame but with at least 9 frames. */
#include "common.h"
#include "vector_ops.h"
#include "scene.h"

void energy_rain_plan_approach(void) {
    float dest_pos[4];
    float offset[4];
    float rot[4];
    EnergyRainWork *work = g_scene_work;
    float distance;
    s32 frames;

    effect_target_get_pos(work->target, dest_pos, 0);
    rot[0] = 0.0f;
    rot[1] = work->yaw;
    rot[2] = 0.0f;
    rot[3] = 0.0f;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[2] = effect_target_get_width(work->target) + 20.0f;
    offset[3] = 1.0f;
    vec3_add_rotated_offset(rot, dest_pos, offset);

    dest_pos[1] = work->origin.f[1];
    distance = vec3_distance(&work->origin, dest_pos);
    copy_vec(&work->approachEnd, dest_pos);

    frames = (s32)(distance / 3.0f);
    work->approachFrames = frames;
    if (frames < 9) {
        work->approachFrames = 9;
    }
    work->approachDuration = work->approachFrames;
}
