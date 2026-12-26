#include "common.h"
#include "p8_api.h"
#include "zanmato_particles.h"

s32 zanmato_short_poll_prop(void)
{
    return effect_chr_load_poll(ZANMATO_MODEL_SWORD) == 1;
}
