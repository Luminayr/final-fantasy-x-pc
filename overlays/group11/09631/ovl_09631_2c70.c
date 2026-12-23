#include "common.h"

void effect_target_set_transparent(int a0, float f0, int a1);

void bahamut_summon_fade_in_opaque(void)
{
    effect_target_set_transparent(-1, 1.0f, 10);
}
