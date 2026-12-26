/* The same in 4 overlays (units.json lists them), here for 09513 (Gravija): keeps the particle at bone 153 of the
 * caster. */
#include "p8_types.h"

extern void effect_target_get_bone_pos(int, int, void *, void *);

void boss_attach_bone153_cb(P8PObj *particle)
{
    effect_target_get_bone_pos(-1, 153, 0, &particle->trans);
}
