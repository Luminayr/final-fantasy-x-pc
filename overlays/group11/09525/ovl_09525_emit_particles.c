/* 09525 (Sin attacks the salvage ship): throws pieces up from random elements of a model. */
#include "common.h"
#include "vu0.h"
#include "debris.h"

static inline float random_unit(void)
{
    float value;

    VU0_RAND_UNIT(value);
    return value;
}

struct Chr;
extern unsigned short Ch_GetNbElem(struct Chr *);
struct Vec4;
extern void Ch_ElemGetPos(struct Chr *chr, int bone, struct Vec4 *in, struct Vec4 *out);

void salvage_sin_debris_emit(struct Chr *model, int count, float bias, float scale)
{
    float random;
    int points = Ch_GetNbElem(model);

    while (--count != -1) {
        SalvageDebris *debris = salvage_sin_particle_alloc();

        if (!debris) {
            break;
        }
        debris->life = 8;
        debris->shapeFrame = 0;
        debris->frame = 0;
        VU0_RAND_UNIT(random);
        Ch_ElemGetPos(model, (int)(points * random), 0, (struct Vec4 *)debris->pos);
        debris->pos[3] = 1.0f;
        VU0_RAND_UNIT(random);
        debris->scale = (random + 1.0f) * 0.001f;
        VU0_RAND_UNIT(random);
        debris->vel[0] = (random + bias) * scale;
        debris->vel[2] = (random_unit() - 0.5) * 2.0;
        debris->vel[1] = (random_unit() + 0.5) * -3.0;
    }
}
