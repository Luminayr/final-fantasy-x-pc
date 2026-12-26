#include "common.h"

void effect_target_set_transparent(int idx, float alpha, int frames);

void bahamut_summon_fade_in_opaque(void)
{
    effect_target_set_transparent(-1, 1.0f, 10);
}
