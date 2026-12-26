#include "effect_script_commands.h"
#include "p8_api.h"

void *effect_script_op_motion_start_model(EffectScript *script, EffectScriptMotion *cmd)
{
    effect_motion_seq_init_sys(cmd->target, cmd->sequence, cmd->commands);
    return cmd + 1;
}
