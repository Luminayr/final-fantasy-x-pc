/* Effect 09425: at frame 110 of the second particle effect the caster and the first target fade out within 45 frames,
 * and the effects bound to the caster are switched off. */
extern void effect_target_set_transparent(int, float, int);
extern void effect_target_bindeff_off(int);

void dual_fade_death_dissolve_cb(void)
{
    effect_target_set_transparent(-1, 0.0f, 45);
    effect_target_set_transparent(0, 0.0f, 45);
    effect_target_bindeff_off(-1);
}
