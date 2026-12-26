#include "trail_scene.h"

#include "ovl_resident.h"
struct Vec4;

void effect_caster_weapon_get_pos(void *out) {
    float *pos = out;

    Ch_ElemGetPos(effect_caster_weapon_get_handle(), 0, 0, (struct Vec4 *)pos);
    pos[3] = 1.0f;
}

void effect_caster_weapon_hide(void) {
    Ch_SetHideEffect(effect_caster_weapon_get_handle(), 1);
}

void effect_caster_weapon_show(void) {
    Ch_SetHideEffect(effect_caster_weapon_get_handle(), 0);
}
