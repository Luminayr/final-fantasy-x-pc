#include "common.h"
#include "p8_api.h"
#include "scene.h"

void shiva_summon_short_load_cloak(void)
{
    effect_chr_load_start(SHIVA_MODEL_CLOAK);
}

int shiva_summon_short_poll_cloak(void)
{
    return effect_chr_load_poll(SHIVA_MODEL_CLOAK) == 1;
}
