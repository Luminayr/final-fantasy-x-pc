/* Event scene 09427 (ice cracks on Lake Macalania): six commands of the effect script: draw a target with its own
 * effects or without, play a sound, load a sound, go on with the loading, blur the screen, shadow of a target. */
#include "effect_script_commands.h"
#include "ovl_resident.h"
#include "p8_api.h"

int effect_sound_cue_poll(void);
void effect_target_set_shadow(int target, int on);

void *effect_script_op_target_en_effect(EffectScript *script, EffectScriptTargetValue *cmd)
{
    effect_target_set_draw_en_effect(cmd->target, cmd->value);
    return cmd + 1;
}

void *effect_script_op_se_on(EffectScript *script, EffectScriptSound *cmd)
{
    effect_se_play(cmd->resource, cmd->sound, cmd->pan, cmd->volumeScale);
    return cmd + 1;
}

void *effect_script_op_se_stream_cue(EffectScript *script, EffectScriptSoundStream *cmd)
{
    effect_sound_stream_cue(cmd->resource, cmd->sound, cmd->stream);
    return cmd + 1;
}

void *effect_script_op_se_poll(EffectScript *script, EffectScriptShort *cmd)
{
    effect_sound_cue_poll();
    return cmd + 1;
}

void *effect_script_op_screen_blur(EffectScript *script, EffectScriptShort *cmd)
{
    Sg_Blur(cmd->value);
    return cmd + 1;
}

void *effect_script_op_target_shadow(EffectScript *script, EffectScriptTargetValue *cmd)
{
    effect_target_set_shadow(cmd->target, cmd->value);
    return cmd + 1;
}
