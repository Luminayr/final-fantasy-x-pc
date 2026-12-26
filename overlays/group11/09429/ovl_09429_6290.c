/* Overlay 09429: Rainbow and Photon Wings, the particles that hang on a bone: size, turn, color and picture from frame to frame. */
#include "attached_particle.h"
#include "p8_math.h"
#include "ffx/types.h"

#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"
extern AttachedParticle *g_attached_particle_pool;
extern ShapeDrawWork g_shape_draw_work;

extern void *op_shape_draw(void *, ShapeDrawParams *);

void attached_particle_pool_update(P8Task *task)
{
    float scale_mtx[16];
    float screen_mtx[16];
    float camera_mtx[16];
    float draw_mtx[16];
    float offset_mtx[16];
    float position[4];
    AttachedParticle *particle;
    ShapeDrawParams *draw;
    int i;
    int count;

    particle = g_attached_particle_pool;
    count = 0;
    effect_copy_screen_camera_mtx(screen_mtx, camera_mtx);
    draw = &g_shape_draw_work.draw;
    draw->matrix = draw_mtx;
    sceVu0UnitMatrix(scale_mtx);

    for (i = 0; i < g_attached_particle_pool_size; i++, particle++) {
        float scale;
        ShapePlayer *player;
        ShapeAnimation *shapes;
        ShapeFrame *frame;
        int playing;

        if (particle->active == 0) {
            continue;
        }
        count++;
        if (particle->delay > 0) {
            particle->delay--;
            continue;
        }
        /* size: it grows from scaleFactor to full size, stays, shrinks back and then keeps scaleFactor */
        scale = particle->baseScale;
        if (particle->growFrames > 0) {
            float t = (float)particle->scaleFrame / (float)particle->growFrames;
            float factor = particle->scaleFactor * (1.0f - t) + t;
            particle->scaleFrame++;
            scale *= factor;
            if (particle->scaleFrame > particle->growFrames) {
                particle->growFrames = 0;
                particle->scaleFrame = 0;
            }
        } else if (particle->holdFrames > 0) {
            particle->scaleFrame++;
            if (particle->scaleFrame > particle->holdFrames) {
                particle->holdFrames = 0;
                particle->scaleFrame = 0;
            }
        } else if (particle->shrinkFrames > 0) {
            float end_scale = particle->scaleFactor;
            float t = (float)particle->scaleFrame / (float)particle->shrinkFrames;
            float factor = (1.0f - t) + end_scale * t;
            particle->scaleFrame++;
            scale *= factor;
            if (particle->scaleFrame > particle->shrinkFrames) {
                particle->shrinkFrames = 0;
            }
        } else {
            scale *= particle->scaleFactor;
        }

        scale_mtx[10] = scale;
        scale_mtx[5] = scale;
        scale_mtx[0] = scale;

        wrap_angle(&particle->angle, particle->angularVelocity);

        /* flat to the camera, at the bone or, with flag 2, beside it */
        sceVu0RotMatrixZ(draw_mtx, scale_mtx, particle->angle);
        effect_target_get_bone_pos(particle->target, particle->joint, (particle->flags & 2) ? particle->offset : 0, position);
        sceVu0ApplyMatrix(&draw_mtx[12], camera_mtx, position);

        draw->secondMatrix = 0;
        /* flag 1: a second matrix with another depth */
        if (particle->flags & 1) {
            sceVu0CopyMatrix(offset_mtx, draw_mtx);
            offset_mtx[14] += particle->zOffset;
            sceVu0MulMatrix(offset_mtx, screen_mtx, offset_mtx);
            draw->secondMatrix = offset_mtx;
        }
        sceVu0MulMatrix(draw_mtx, screen_mtx, draw_mtx);

        /* from startColor to endColor */
        if (particle->colorDuration > 0) {
            int t = particle->colorFrame;
            if (t < 0) t = -t;
            SHAPE_RGBA(*draw)[0] = ShapeChannel(&particle->startColor, &particle->endColor, 0, t, particle->colorDuration);
            SHAPE_RGBA(*draw)[1] = ShapeChannel(&particle->startColor, &particle->endColor, 1, t, particle->colorDuration);
            SHAPE_RGBA(*draw)[2] = ShapeChannel(&particle->startColor, &particle->endColor, 2, t, particle->colorDuration);
            SHAPE_RGBA(*draw)[3] = ShapeChannel(&particle->startColor, &particle->endColor, 3, t, particle->colorDuration);
            if (++particle->colorFrame > particle->colorDuration) {
                particle->colorDuration = 0;
            }
        } else {
            draw->color = particle->endColor.packed;
        }

        player = &particle->animation;
        shapes = player->data;
        frame = ShapePlayerTick(player);

        /* a life below 0 lasts as long as the animation */
        if (particle->life >= 0) {
            playing = 1;
        } else {
            playing = particle->animation.playing;
        }
        if (playing == 1) {
            draw->packet = op_shape_draw((u8 *)shapes + frame->offset, draw);
        } else {
            particle->life = 1;
        }

        if (particle->life > 0) {
            if (--particle->life == 0) {
                particle->active = 0;
            }
        }
    }
    g_active_particle_count = count;
}
