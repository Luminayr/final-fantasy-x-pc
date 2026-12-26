/* Overlay 09649: Hellfire (short), the targets hang in the air round one place and turn slowly, or fall and
 * turn over. */
#include "model_particle_scene.h"

#include "ovl_resident.h"
#include "vu0.h"
#include "p8_math.h"
#include "p8_api.h"
extern ParticleObjectConfig g_targets;
extern ParticleScene9649 *g_scene_work;

void hellfire_targets_lift_task(P8Task *task) {
    float turn[16];
    float radius[4];
    float orbit[4];
    ParticleScene9649 *work = g_scene_work;
    ParticleTarget *target = work->targets;
    s32 allDone = 1;
    s32 i;
    float distance;

    radius[0] = 0.0f;
    radius[1] = 0.0f;
    radius[3] = 0.0f;

    for (i = 0; i < g_targets.count; i++, target++) {
        if (effect_motion_seq_update(&target->motion) == 0) {
            allDone = 0;
        }
        if (target->finished == 0) {
            allDone = 0;
        }
        if (target->delay > 0) {
            target->delay--;
            continue;
        }
        if (target->remaining > 0) {
            /* from startRadius to endRadius in 60 frames; not used here: the lift starts with remaining 0, the fall
             * has no radius */
            float left = (float)target->remaining / 60.0f;
            target->remaining--;
            distance = target->endRadius * (1.0f - left) + target->startRadius * left;
            target->velocity[1] += target->acceleration[1];
            target->position[1] += target->velocity[1];
            wrap_angle(&target->angle, target->angularVelocity);
        } else {
            distance = target->endRadius;
        }

        /* mode 1 hangs in the air at its place round the middle and turns slowly, 0.9 degrees a frame round y; the
         * others fall and turn over, 18 degrees a frame round every axis */
        if (target->mode == 1) {
            if (target->slowRotation == 0) {
                wrap_angle(&target->rotation[0], op_random_p(0.015707964f) + 0.015707964f);
                wrap_angle(&target->rotation[1], op_random(0.015707964f) + 0.09424778f);
            } else {
                wrap_angle(&target->rotation[0], 0.003141593f);
                wrap_angle(&target->rotation[1], 0.015707964f);
            }
        } else {
            wrap_angle(&target->rotation[0], 0.31415927f);
            wrap_angle(&target->rotation[1], 0.31415927f);
            wrap_angle(&target->rotation[2], 0.31415927f);
        }

        radius[2] = -distance;
        sceVu0UnitMatrix(turn);
        sceVu0RotMatrixY(turn, turn, target->angle);
        {
            sceVu0ApplyMatrix(orbit, turn, radius);
            effect_target_make_scale_rot_mtx(i, target->matrix, target->rotation);
            sceVu0ScaleVectorXYZ(&target->matrix[0], &target->matrix[0], target->scale[0]);
            sceVu0ScaleVectorXYZ(&target->matrix[4], &target->matrix[4], target->scale[1]);
            sceVu0ScaleVectorXYZ(&target->matrix[8], &target->matrix[8], target->scale[2]);

            /* round scene->ground, or down at its own place */
            if (target->mode == 1) {
                float *dst = &target->matrix[12];
                VU0_ADD_XYZ_SRC_FIRST(dst, work->ground, orbit);
            } else {
                target->matrix[12] = target->position[0];
                target->matrix[14] = target->position[2];
            }
            target->matrix[13] = target->position[1];
        }
    }

    if (allDone == 1) {
        work->finished = 1;
    }
}
