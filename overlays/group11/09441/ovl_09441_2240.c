/* Effect 09441 (Tornado): the targets are lifted. For each one this sets a flight of 500 frames in which it circles
 * the center, faster and faster up to a limit, moves to a distance of 80 units and rises to about 300. Targets that
 * cannot be thrown up stay where they are. Then the task starts that moves them. */
#include "scene.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"

void tornado_targets_lift_start(void) {
    float pos[4];
    float angles[4];
    SceneWork_09441 *work = g_scene;
    s32 count = g_targets.count;
    TargetMotion_09441 *motion = work->motion;
    s32 i;
    P8Task *task;

    for (i = 0; i < count; i++, motion++) {
        float ground_y;
        float speed;

        effect_target_get_pos(i, pos, 0);
        ground_y = effect_target_get_ground_y(i);
        motion->position[1] = pos[1];
        speed = (op_random(5.0f) + 300.0f + (pos[1] - ground_y)) / 499.0f;
        pos[1] = work->center[1];
        motion->startRadius = vec3_distance(pos, work->center);
        motion->endRadius = 80.0f;
        vec3_dir_to_pitch_yaw(angles, work->center, pos);

        motion->angle = angles[1];
        motion->angularVelocity = 0.0f;
        motion->angularAcceleration = -0.006283186f;
        motion->velocity[0] = 0.0f;
        motion->velocity[1] = speed * -2.0f;
        motion->velocity[2] = 0.0f;
        motion->velocity[3] = 0.0f;
        motion->acceleration[0] = 0.0f;
        motion->acceleration[1] = speed * 2.0f / 499.0f;
        motion->acceleration[2] = 0.0f;
        motion->acceleration[3] = 0.0f;
        motion->rotation[0] = 0.0f;
        motion->rotation[1] = effect_target_get_yaw(i);
        motion->rotation[2] = 0.0f;
        motion->rotation[3] = 0.0f;
        motion->scale[0] = 1.0f;
        motion->scale[1] = 1.0f;
        motion->scale[2] = 1.0f;
        motion->frames = 500;
        motion->delay = 0;

        if (effect_target_can_jump(i) == 1) {
            effect_target_set_org_mtx(i, motion->matrix);
            effect_target_set_shadow(i, 0);
            effect_target_play_foot_se(i, 0);
        }
    }

    task = effect_task_alloc(tornado_targets_lift_task);
    task->group = 1;
    effect_task_enqueue(task);
    work->motionTask = task;
}
