/* Overlay 09461: Stone Breath, moves and draws the particles of the breath. A particle that reaches the ground slides
 * on faster and takes twice as long to fade. */
#include "impact_particle.h"
#include "ffx/types.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
extern ShapeDrawWork g_shape_draw_work;
extern ScaledBreathParticle *g_scaled_breath_particle_pool;

void *op_shape_draw(void *, ShapeDrawParams *);

void stone_breath_particles_draw_task(P8Task *task) {
    float scaleMatrix[16];
    float screenMatrix[16];
    float cameraMatrix[16];
    float shapeMatrix[16];
    float offsetMatrix[16];
    ScaledBreathParticle *particle;
    ShapeDrawParams *draw;
    s32 i;
    s32 activeCount = 0;

    particle = g_scaled_breath_particle_pool;
    effect_copy_screen_camera_mtx(screenMatrix, cameraMatrix);
    draw = &g_shape_draw_work.draw;
    draw->matrix = shapeMatrix;
    draw->secondMatrix = offsetMatrix;
    sceVu0UnitMatrix(scaleMatrix);

    for (i = 0; i < g_scaled_breath_particle_pool_size; i++, particle++) {
        float scale;
        float *position;
        if (particle->active == 0) {
            continue;
        }
        if (particle->delay > 0) {
            particle->delay--;
            continue;
        }

        {
            float *velocity = particle->motion.velocity;
            VU0_ADD_XYZ_INPLACE(velocity, particle->motion.acceleration);

            position = particle->motion.position;
            VU0_ADD_XYZ(position, position, velocity);
        }

        /* startColor for colorHold frames, then on to endColor, then it ends */
        if (particle->motion.colorHold > 0.0f) {
            float framesLeft = particle->motion.colorHold - 1.0f;
            draw->color = particle->motion.startColor.packed;
            particle->motion.colorHold = framesLeft;
        } else if (particle->colorDuration > 0) {
            s32 frame = particle->colorFrame;
            if (frame < 0) {
                frame = -frame;
            }
            SHAPE_RGBA(*draw)[0] = ShapeChannel(&particle->motion.startColor, &particle->motion.endColor, 0, frame,
                                                particle->colorDuration);
            SHAPE_RGBA(*draw)[1] = ShapeChannel(&particle->motion.startColor, &particle->motion.endColor, 1, frame,
                                                particle->colorDuration);
            SHAPE_RGBA(*draw)[2] = ShapeChannel(&particle->motion.startColor, &particle->motion.endColor, 2, frame,
                                                particle->colorDuration);
            SHAPE_RGBA(*draw)[3] = ShapeChannel(&particle->motion.startColor, &particle->motion.endColor, 3, frame,
                                                particle->colorDuration);
            particle->colorFrame++;
            if (particle->colorFrame > particle->colorDuration) {
                particle->colorDuration = 0;
            }
        } else {
            draw->color = particle->motion.endColor.packed;
            particle->active = 0;
        }

        /* on the ground: it slides on, up to half as fast again */
        if (particle->motion.position[1] > particle->floorY) {
            particle->motion.position[1] = particle->floorY;
            particle->motion.velocity[1] = 0.0f;
            particle->motion.acceleration[1] = 0.0f;
            particle->colorDuration <<= 1;
            particle->motion.velocity[0] *= op_random_p(0.5f) + 1.0f;
            particle->motion.velocity[2] *= op_random_p(0.5f) + 1.0f;
        }

        /* size: from startScale to endScale */
        scale = particle->scale;
        if (particle->scaleDuration > 0) {
            float ratio = (float)particle->scaleFrame / (float)particle->scaleDuration;
            scale *= (particle->startScale * (1.0f - ratio) + particle->endScale * ratio);
            particle->scaleFrame++;
            if (particle->scaleFrame > particle->scaleDuration) {
                particle->scaleDuration = 0;
            }
        } else {
            scale *= particle->endScale;
        }

        scaleMatrix[10] = scale;
        scaleMatrix[5] = scale;
        scaleMatrix[0] = scale;
        /* flat to the camera; velocity[3] is the angle. The second matrix has another depth. */
        sceVu0RotMatrixZ(shapeMatrix, scaleMatrix, particle->motion.velocity[3]);
        sceVu0ApplyMatrix(&shapeMatrix[12], cameraMatrix, position);
        sceVu0CopyMatrix(offsetMatrix, shapeMatrix);
        offsetMatrix[14] += particle->zOffset;
        sceVu0MulMatrix(offsetMatrix, screenMatrix, offsetMatrix);
        sceVu0MulMatrix(shapeMatrix, screenMatrix, shapeMatrix);

        {
            ShapeAnimation *anim = particle->motion.animation.data;
            ShapeFrame *shapeFrame = ShapePlayerTick(&particle->motion.animation);
            if (particle->stopOnLastFrame == 1 && particle->motion.animation.playing == 0) {
                particle->active = 0;
            }
            draw->packet = op_shape_draw((u8 *)anim + shapeFrame->offset, draw);
        }
        activeCount++;
    }

    g_scaled_breath_particle_active_count = activeCount;
}
