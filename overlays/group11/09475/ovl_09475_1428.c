#include "common.h"
#include "p8_api.h"
#include "externs.h"

void kozuka_load_props(void)
{
    effect_chr_load_start(KOZUKA_MODEL_GLINT);
    effect_chr_load_start(KOZUKA_MODEL_DAGGER);
}

int kozuka_poll_props(void)
{
    int loaded = effect_chr_load_poll(KOZUKA_MODEL_GLINT);

    if (loaded != 1) {
        return 0;
    }
    if (effect_chr_load_poll(KOZUKA_MODEL_DAGGER) != 1) {
        loaded = 0;
    }
    return loaded;
}
