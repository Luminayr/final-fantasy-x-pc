#include "common.h"
#include "p8_api.h"

struct Chr;
extern int Ch_SetHideEffect(struct Chr *, int);

void summon_hide_yuna_weapon(void)
{
    struct Chr *weapon = effect_target_get_weapon_handle(0, 1);
    if (weapon != 0) {
        Ch_SetHideEffect(weapon, 1);
    }
}
