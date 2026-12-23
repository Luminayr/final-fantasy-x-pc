/* Shared 09427-cluster script ops 5f80..600c (140 B span / 136 B code, 3 funcs). */

#include "common.h"
#include "effect_script.h"

extern void effect_target_set_hide_effect(int, int);
extern void fn_op_1cc8(int);
extern void effect_set_opponents_visible(int);

EffectScriptWord *effect_script_op_target_hide_model(EffectScript *vm, EffectScriptWord *pc)
{
    effect_target_set_hide_effect(pc->signedHalf[1], pc[1].number);
    return pc + 2;
}

EffectScriptWord *effect_script_op_targets_visible(EffectScript *vm, EffectScriptWord *pc)
{
    fn_op_1cc8(pc[1].number);
    return pc + 2;
}

EffectScriptWord *effect_script_op_opponents_visible(EffectScript *vm, EffectScriptWord *pc)
{
    effect_set_opponents_visible(pc[1].number);
    return pc + 2;
}
