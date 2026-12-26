/* One frame of a piece of debris. The includer defines ACTIVATION_AGE, the frame in which the piece starts to fly. */
#include "vu0.h"
#include "vu0_overlay.h"
#include "debris_particle.h"

typedef struct {
    u8 pad00[0xA0];
    float position[4];
    float direction[4];
    u8 padC0[0x10];
    int rotation[3];
    u8 padDC[0x6C];
    void *data;
} Model;

extern DebrisParticle g_debris_particles[];
extern int g_debris_particle_index;
extern u8 g_refract_cache_ptr[];
extern int MsRnd(void);

/* Normalize the model direction, then vary its speed and vertical component
 * with two successive values from the VU random generator. */
#define RANDOM_VELOCITY(out, dir, params) \
    OVL_RANDOM_VELOCITY(out, dir, params)

void ego_random_debris_particle_step(Model *model)
{
    DebrisParticle *p = &g_debris_particles[g_debris_particle_index];
    float params[4];
    float *position;
    int *rotation;

again:
    switch (p->state) {
    case DEBRIS_SET_MODEL:
        model->data = g_refract_cache_ptr;
        p->state = DEBRIS_LAUNCH;
        break;
    case DEBRIS_LAUNCH: {
        int random;
        int shift;
        params[0] = 12.0f;
        params[1] = 1.8000001f;
        params[2] = 10.0f;
        params[3] = 3.0f;
        RANDOM_VELOCITY(p->velocity, model->direction, params);
        random = MsRnd();
        shift = (u32)random >> 30;
        p->spin[0] = ((random & 1023) << shift) << 2;
        p->spin[1] = (((random >> 10) & 1023) << shift) << 2;
        p->spin[2] = (((random >> 20) & 1023) << shift) << 2;
        p->acceleration[0] = 0.0f;
        p->acceleration[1] = 0.0f;
        p->acceleration[2] = -0.9f;
        p->age = 0;
        p->state = DEBRIS_WAITS;
        break;
    }
    case DEBRIS_WAITS:
        if (p->age >= ACTIVATION_AGE) {
            p->state = DEBRIS_FLIES;
            goto again; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case DEBRIS_FLIES:
        position = model->position;
        rotation = model->rotation;
        RC_VEC3_ADD(p->velocity, p->velocity, p->acceleration);
        position[0] += p->velocity[0];
        rotation[0] += p->spin[0];
        position[1] += p->velocity[1];
        rotation[1] += p->spin[1];
        position[2] += p->velocity[2];
        rotation[2] += p->spin[2];
        break;
    }
    p->age++;
    g_debris_particle_index++;
}
