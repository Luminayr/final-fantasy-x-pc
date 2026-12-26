#ifndef FFX_INIT_MODEL_EMITTER_H
#define FFX_INIT_MODEL_EMITTER_H

#include "p8_math.h"
#include "model_particle_scene.h"

struct YiMesh1854D8;
extern int yiRectToOMD_maketex(struct YiMesh1854D8 *, float *, float *, int, u64, u64, float);

static inline void InitModelEmitter(Emitter *emitter, const float *heading)
{
    Particle *p;
    int i;
    float angle;

    emitter->rotation[0] = 0.0f;
    angle = wrapped_angle(*heading - 1.2217306f);
    emitter->rotation[1] = angle;
    emitter->countdown = 91;
    emitter->rotation[2] = 0.0f;
    emitter->rotation[3] = 0.0f;
    emitter->orbitAngle = 0.0f;
    emitter->params784[0] = 0.0f;
    emitter->params784[1] = 0.0f;
    emitter->params784[2] = 0.0f;

    /* Keep the model-space offsets supplied by the scene. */
    for (p = emitter->particles, i = 17; i >= 0; i--, p++) {
        p->angles[0] = 0.0f;
        p->angles[1] = 0.0f;
        p->angles[2] = 0.0f;
        p->angles[3] = 0.0f;
        p->spin[0] = 0.0f;
        p->spin[1] = 0.0f;
        p->spin[2] = 0.0f;
        p->spin[3] = 0.0f;
        p->position[0] = 0.0f;
        p->position[1] = 0.0f;
        p->position[2] = 0.0f;
        p->position[3] = 0.0f;
        p->velocity[0] = 0.0f;
        p->velocity[1] = 0.0f;
        p->velocity[2] = 0.0f;
        p->velocity[3] = 0.0f;
        p->acceleration[0] = 0.0f;
        p->acceleration[1] = 0.0f;
        p->acceleration[2] = 0.0f;
        p->acceleration[3] = 0.0f;
    }
    emitter->phase = HELLFIRE_SLAB_HELD;
}

#endif
