/* 09425 callback wrapper (68 B). */

extern void effect_target_set_transparent(int, float, int);
extern void effect_target_bindeff_off(int);

void dual_fade_death_dissolve_cb(void)
{
    effect_target_set_transparent(-1, 0.0f, 45);
    effect_target_set_transparent(0, 0.0f, 45);
    effect_target_bindeff_off(-1);
}
