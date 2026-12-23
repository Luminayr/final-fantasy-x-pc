#include "model_particle_scene.h"

extern ParticleScene9607 *D_01B0A988;

void Sg_SetFocus(int a0, int a1);
void effect_screen_fade_gray_start(void *a0, float f0, float f1, int a1, int a2);

void hellfire_short_darken_focus_start(void)
{
    Sg_SetFocus(0, 0x10000);
    Sg_SetFocus(1, 0x20000);
    effect_screen_fade_gray_start(D_01B0A988->effect, 1.0f, 0.5f, 0x14, 0);
}
