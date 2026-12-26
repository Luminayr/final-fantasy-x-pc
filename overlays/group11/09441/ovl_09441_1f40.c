/* The targets circle the center for 500 frames, rise, and move from their own distance to one common radius. */
#include "scene.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p8_math.h"

void tornado_targets_lift_task(P8Task *task) {
    float mat[4][4];
    float offset[4];
    float rotated[4];
    SceneWork_09441 *work;
    TargetMotion_09441 *motion;
    s32 i;

    if (Sg_GetPause() != 0) {
        return;
    }

    work = g_scene;
    motion = work->motion;
    offset[0] = 0.0f;
    offset[1] = 0.0f;
    offset[3] = 0.0f;

    for (i = 0; i < g_targets.count; i++, motion++) {
        float radius;

        if (motion->delay > 0) {
            motion->delay -= 1;
        } else {
            if (motion->frames > 0) {
                float ratio = (float)(motion->frames) / 500.0f;
                radius = motion->endRadius * (1.0f - ratio) + motion->startRadius * ratio;
                motion->frames -= 1;

                motion->velocity[1] += motion->acceleration[1];
                motion->position[1] += motion->velocity[1];
                motion->angularVelocity += motion->angularAcceleration;
                if (motion->angularVelocity < -0.12566371f) {
                    motion->angularVelocity = -0.12566371f;
                }
                wrap_angle(&motion->angle, motion->angularVelocity);
            } else {
                radius = motion->endRadius;
            }

            wrap_angle(&motion->rotation[0], op_random_p(0.015707964f) + 0.015707964f);
            wrap_angle(&motion->rotation[1], -(op_random(0.015707964f) + 0.09424778f));

            offset[2] = -radius;
            sceVu0UnitMatrix(mat);
            sceVu0RotMatrixY(mat, mat, motion->angle);
            sceVu0ApplyMatrix(rotated, mat, offset);
            effect_target_make_scale_rot_mtx(i, motion->matrix, motion->rotation);
            sceVu0ScaleVectorXYZ(motion->matrix[0], motion->matrix[0], motion->scale[0]);
            sceVu0ScaleVectorXYZ(motion->matrix[1], motion->matrix[1], motion->scale[1]);
            sceVu0ScaleVectorXYZ(motion->matrix[2], motion->matrix[2], motion->scale[2]);

            VU0_ADD_XYZ(motion->matrix[3], work->center, rotated);
            motion->matrix[3][1] = motion->position[1];
        }
    }
}
