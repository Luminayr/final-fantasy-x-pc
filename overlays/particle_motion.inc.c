/* One frame of the 18 particles of an emitter: speed, place and angles. The includer defines PARTICLE_SCENE, the type
 * of the scene. */
#include "p8_math.h"
#include "model_particle_scene.h"

extern PARTICLE_SCENE *g_scene_work;

static inline float advance_angle(float spin, float current)
{
    float angle = current + spin;
    if (angle > PI) angle -= TWO_PI;
    else if (angle < -PI) angle += TWO_PI;

    return angle;
}

/* The EE compiler keeps the velocity field as an induction pointer. */
#define PARTICLE_FROM_VELOCITY(v) ((Particle *)((u8 *)(v) - ((u8 *)&((Particle *)0)->velocity - (u8 *)0)))
#define ANGLE(v, i) (PARTICLE_FROM_VELOCITY(v)->angles[i])
#define SPIN(v, i) (PARTICLE_FROM_VELOCITY(v)->spin[i])

void hellfire_debris_particle_step(void)
{
    Particle *p = g_scene_work->emitter.particles;
    float *position = p->position, *velocity = p->velocity;
    const int stride = sizeof(Particle) / sizeof(float);
    int i;
    for (i = 17; i >= 0; position += stride, velocity += stride, i--, p++) {
        EMITTER_ADD_VECTOR(velocity, p->acceleration);
        EMITTER_ADD_VECTOR(position, velocity);
        ANGLE(velocity, 0) = advance_angle(SPIN(velocity, 0), ANGLE(velocity, 0));
        {
            float *dst = &p->angles[1];
            *dst = advance_angle(SPIN(velocity, 1), ANGLE(velocity, 1));
        }
        {
            float *dst = &p->angles[2];
            *dst = advance_angle(SPIN(velocity, 2), ANGLE(velocity, 2));
        }
    }
}
