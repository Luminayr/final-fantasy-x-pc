#include "common.h"
#include "p8_api.h"
#include "yojimbo_particles.h"

int yojimbo_summon_poll_gate(void)
{
    return effect_chr_load_poll(YOJIMBO_MODEL_GATE) == 1;
}
