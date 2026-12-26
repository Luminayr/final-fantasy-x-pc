/* Overlay 09490: Power Shot, moves and draws the animated particles of the pool. While the game stands still they are
 * drawn, but do not go on. */
#include "trail_draw.h"
#include "trail_scene.h"
#include "shape_player_gated.h"
#include "vu0.h"
#include "p8_math.h"

#include "ovl_resident.h"
#include "externs.h"

void animated_particle_pool_update_gated(P8Task *task) {
    float scaleMatrix[4][4];
    float screenMatrix[4][4];
    float cameraMatrix[4][4];
    float shapeMatrix[4][4];
    float biasedMatrix[4][4];
    s32 i;
    AnimatedParticleSlot *particle;
    ShapeDrawParams *draw;
    s32 active;

    /* in the pause menu they are not even drawn */
    if (Sg_GetPause() != 0) {
        return;
    }

    particle = g_animated_particle_pool;
    effect_copy_screen_camera_mtx(screenMatrix, cameraMatrix);
    active = 0;
    draw = &g_shape_draw_work;
    draw->matrix = shapeMatrix;
    sceVu0UnitMatrix(scaleMatrix);

    for (i = 0; i < g_animated_particle_pool_size; i++, particle++) {
        float scale;
        ShapeFrame *frame;
        s32 visible;

        if (particle->active == 0) {
            continue;
        }
        active++;
        if (particle->delay > 0) {
            if (Sg_GetCurExecFrames() != 0) {
                particle->delay--;
            }
            continue;
        }

        if (Sg_GetCurExecFrames() != 0) {
            /* flag 2: the acceleration changes by a factor every frame */
            if ((particle->flags & 2) != 0) {
                sceVu0ScaleVectorXYZ(&particle->acceleration, &particle->acceleration, particle->accelerationScale);
            }
            VU0_ADD_XYZ_INPLACE(&particle->velocity, &particle->acceleration);

            VU0_ADD_XYZ_INPLACE(&particle->pos, &particle->velocity);
        }

        /* size: from baseScale to scaleFactor times as much */
        scale = particle->baseScale;
        if (particle->scaleDuration > 0) {
            float endScale = particle->scaleFactor;
            float t = (float)particle->scaleFrame / (float)particle->scaleDuration;
            scale *= (1.0f - t) + endScale * t;
            if (Sg_GetCurExecFrames() != 0) {
                particle->scaleFrame++;
                if (particle->scaleFrame > particle->scaleDuration) {
                    particle->scaleDuration = 0;
                }
            }
        } else {
            scale *= particle->scaleFactor;
        }

        scaleMatrix[2][2] = scale;
        scaleMatrix[1][1] = scale;
        scaleMatrix[0][0] = scale;

        /* the turn is the only thing that goes on while the game stands still */
        wrap_angle(&particle->angle, particle->angularVelocity);
        sceVu0RotMatrixZ(shapeMatrix, scaleMatrix, particle->angle);
        sceVu0ApplyMatrix(shapeMatrix[3], cameraMatrix, &particle->pos);

        draw->secondMatrix = 0;
        /* flag 1: a second matrix with another depth */
        if ((particle->flags & 1) != 0) {
            sceVu0CopyMatrix(biasedMatrix, shapeMatrix);
            biasedMatrix[3][2] += particle->zOffset;
            sceVu0MulMatrix(biasedMatrix, screenMatrix, biasedMatrix);
            draw->secondMatrix = biasedMatrix;
        }
        sceVu0MulMatrix(shapeMatrix, screenMatrix, shapeMatrix);

        /* from startColor to endColor */
        if (particle->colorDuration > 0) {
            s32 t = particle->colorFrame;
            if (t < 0) {
                t = -t;
            }
            SHAPE_RGBA(*draw)[0] = (particle->endColor.rgba[0] * t + particle->startColor.rgba[0] * (particle->colorDuration - t)) / particle->colorDuration;
            SHAPE_RGBA(*draw)[1] = (particle->endColor.rgba[1] * t + particle->startColor.rgba[1] * (particle->colorDuration - t)) / particle->colorDuration;
            SHAPE_RGBA(*draw)[2] = (particle->endColor.rgba[2] * t + particle->startColor.rgba[2] * (particle->colorDuration - t)) / particle->colorDuration;
            SHAPE_RGBA(*draw)[3] = (particle->endColor.rgba[3] * t + particle->startColor.rgba[3] * (particle->colorDuration - t)) / particle->colorDuration;
            if (Sg_GetCurExecFrames() != 0) {
                particle->colorFrame++;
                if (particle->colorFrame > particle->colorDuration) {
                    particle->colorDuration = 0;
                }
            }
        } else {
            draw->color = particle->endColor.packed;
        }

        frame = ShapePlayerTickGated(&particle->animation);
        /* a life below 0 lasts as long as the animation */
        visible = 1;
        if (particle->life < 0) {
            visible = particle->animation.playing;
        }
        if (visible == 1) {
            draw->packet = op_shape_draw((u8 *)particle->animation.data + frame->offset, draw);
        } else {
            particle->life = 1;
        }

        if (particle->life > 0) {
            if (Sg_GetCurExecFrames() != 0) {
                particle->life--;
            }
            if (particle->life == 0) {
                particle->active = 0;
            }
        }
    }

    g_active_particle_count = active;
}
