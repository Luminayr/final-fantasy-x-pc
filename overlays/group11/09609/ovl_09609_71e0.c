#include "common.h"
#include "ffx/chr_shade.h"
#include "p8_api.h"

extern void effect_caster_weapon_show(void);

void effect_caster_weapon_fade_in(void) {
    effect_caster_weapon_show();
    Ch_SetTransparent(effect_caster_weapon_get_handle(), 1.0f, 10);
}
