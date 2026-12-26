/* Effect 09634 (Negation): keeps the particle at bone 151 of the caster. */
#include "p8_types.h"

extern void effect_target_get_bone_pos(int, int, void *, void *);

void boss_attach_bone151_cb(P8PObj *ctx)
{
    effect_target_get_bone_pos(-1, 151, 0, &ctx->trans);
}
