#include "effect_script_commands.h"
#include "p8_api.h"

void effect_targets_set_visible(int visible);

void *effect_script_op_target_hide_model(EffectScript *script, EffectScriptTargetValue *cmd)
{
    effect_target_set_hide_effect(cmd->target, cmd->value);
    return cmd + 1;
}

void *effect_script_op_targets_visible(EffectScript *script, EffectScriptIndexValue *cmd)
{
    effect_targets_set_visible(cmd->value);
    return cmd + 1;
}

void *effect_script_op_opponents_visible(EffectScript *script, EffectScriptIndexValue *cmd)
{
    effect_set_opponents_visible(cmd->value);
    return cmd + 1;
}
