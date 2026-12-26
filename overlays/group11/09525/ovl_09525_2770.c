/* Overlay 09525: the debug editor of a spline and the pool of the debris. */
#include "common.h"
#include "debris.h"
extern void effect_debug_pad_transform_ctrl(float *pos, s32 *rot, float *scale);
#include "shared/debug_spline_editor.inc.c"

void salvage_sin_debris_clear(void)
{
    int i;

    for (i = 127; i >= 0; i--) {
        g_debris_particles[i].life = 0;
    }
}

SalvageDebris *salvage_sin_particle_alloc(void)
{
    SalvageDebris *debris = g_debris_particles;
    int i;

    for (i = 127; i != -1; i--, debris++) {
        if (debris->life == 0) {
            return debris;
        }
    }
    return 0;
}
