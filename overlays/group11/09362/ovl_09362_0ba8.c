/* 09362 callback wrapper (40 B). */

extern void effect_target_set_transparent(int, float, int);
extern void effect_target_bindeff_off(int);

void quick_fade_death_dissolve_cb(void)
{
    effect_target_set_transparent(-1, 0.0f, 20);
    effect_target_bindeff_off(-1);
}
