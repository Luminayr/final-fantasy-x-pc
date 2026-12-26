/* The targets fall turning over; when the frames of a target run out, it stands on its own place again. */
#include "scene.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_math.h"

void tornado_targets_drop_task(P8Task *task) {
    float mat[4][4];
    float offset[4];
    float rotated[4];
    TargetMotion_09441 *motion = g_scene->motion;
    s32 i;

    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[3] = 0.0f;

    for (i = 0; i < g_targets.count; i++, motion++) {
        float ratio;
        float radius;

        if (motion->delay > 0) {
            motion->delay -= 1;
            continue;
        }
        if (motion->frames <= 0) {
            continue;
        }
        ratio = (float)(motion->frames) / 500.0f;
        radius = motion->endRadius * (1.0f - ratio) + motion->startRadius * ratio;
        motion->frames -= 1;

        motion->velocity[1] += motion->acceleration[1];
        motion->position[1] += motion->velocity[1];
        motion->angularVelocity += motion->angularAcceleration;
        if (motion->angularVelocity < -0.12566371f) {
            motion->angularVelocity = -0.12566371f;
        }

        wrap_angle(&motion->angle, motion->angularVelocity);

        if (motion->frames == 0) {
            effect_target_set_org_mtx(i, 0);
            effect_target_play_foot_se(i, 1);
        }

        wrap_angle(&motion->rotation[0], 0.31415927f);
        wrap_angle(&motion->rotation[1], -0.31415927f);

        offset[2] = -radius;
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, motion->angle);
        sceVu0ApplyMatrix(rotated, mat, offset);
        effect_target_make_scale_rot_mtx(i, motion->matrix, motion->rotation);
        sceVu0ScaleVectorXYZ(motion->matrix[0], motion->matrix[0], motion->scale[0]);
        sceVu0ScaleVectorXYZ(motion->matrix[1], motion->matrix[1], motion->scale[1]);
        sceVu0ScaleVectorXYZ(motion->matrix[2], motion->matrix[2], motion->scale[2]);
        motion->matrix[3][0] = motion->position[0];
        motion->matrix[3][1] = motion->position[1];
        motion->matrix[3][2] = motion->position[2];
    }
}
