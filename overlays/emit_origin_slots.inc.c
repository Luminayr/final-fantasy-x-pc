/* Three sparks at random places around the origin of the scene (09607, 09656). The includer defines EMIT_ORIGIN, the
 * function, and EFFECT, RESOURCES, ALLOC_SLOT, GET_ANIMATION and PLAY_SHAPE. */
#include "animated_particle_slot.h"
#include "model_particle_scene.h"
#include "vu0_overlay.h"

extern ParticleScene9607 *EFFECT;
extern P8PppMgr RESOURCES[];

extern AnimatedParticleSlot *ALLOC_SLOT(void);
extern ShapeAnimation **GET_ANIMATION(P8PppMgr *, s32);
extern void PLAY_SHAPE(ShapePlayer *, ShapeAnimation *);
extern void sceVu0UnitMatrix(float (*)[4]);
extern float op_random(float);
extern float op_random_p(float);
extern void sceVu0RotMatrixY(float (*)[4], float (*)[4], float);
extern void sceVu0ApplyMatrix(float *, float (*)[4], float *);

void EMIT_ORIGIN(void) {
    float mat[4][4];
    float offset[4];
    float radial[4];
    float *origin = EFFECT->origin;
    s32 i;

    radial[0] = 0.0f;
    radial[1] = 0.0f;
    radial[3] = 1.0f;
    for (i = 0; i < 3; i++) {
        AnimatedParticleSlot *particle = ALLOC_SLOT();
        if (particle == 0) {
            break;
        }
        PLAY_SHAPE(&particle->animation, *GET_ANIMATION(RESOURCES, 5));
        sceVu0UnitMatrix(mat);
        sceVu0RotMatrixY(mat, mat, op_random(3.1415927f));
        radial[2] = op_random(100.0f);
        sceVu0ApplyMatrix(offset, mat, radial);

        VU0_ADD_XYZ_SRC_FIRST(particle->pos, origin, offset);

        particle->pos[1] += op_random(30.0f) + 10.0f;
        particle->velocity[0] = op_random(0.1f);
        particle->velocity[1] = -op_random_p(0.1f);
        particle->velocity[2] = op_random(0.1f);
        particle->angle = op_random(3.1415927f);
        particle->acceleration[0] = 0.0f;
        particle->acceleration[1] = particle->velocity[1] * -0.01f;
        particle->acceleration[2] = 0.0f;
        particle->accelerationScale = 1.0f;
        particle->baseScale = (op_random(0.2f) + 1.0f) * 0.1f;
        particle->colorDuration = 16;
        particle->colorFrame = -16;
        particle->scaleFactor = 0.0f;
        particle->scaleDuration = 32;
        particle->scaleFrame = 0;
        particle->life = 32;
        particle->endColor.rgba[3] = 0;
    }
}
