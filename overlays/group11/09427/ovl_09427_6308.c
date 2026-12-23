/* Shared 09427-cluster script ops 6308..6430 (296 B span / 288 B code, 6 funcs). */

#include "common.h"
#include "effect_script.h"
#include "ovl_resident.h"

extern void effect_target_set_draw_en_effect(int, int);
extern void effect_se_play(void *, int, int, int);
extern void effect_sound_stream_cue(void *, int, int);
extern void effect_sound_cue_poll(void);
extern void effect_target_set_shadow(int, int);

EffectScriptWord *effect_script_op_target_en_effect(EffectScript *vm, EffectScriptWord *pc)
{
    effect_target_set_draw_en_effect(pc->signedHalf[1], pc[1].number);
    return pc + 2;
}

EffectScriptWord *effect_script_op_se_on(EffectScript *vm, EffectScriptWord *pc)
{
    effect_se_play(pc[1].pointer, pc->signedHalf[1], pc[2].signedHalf[0], pc[2].signedHalf[1]);
    return pc + 3;
}

EffectScriptWord *effect_script_op_se_stream_cue(EffectScript *vm, EffectScriptWord *pc)
{
    effect_sound_stream_cue(pc[1].pointer, pc->signedHalf[1], pc[2].number);
    return pc + 3;
}

EffectScriptWord *effect_script_op_se_poll(EffectScript *vm, EffectScriptWord *pc)
{
    effect_sound_cue_poll();
    return pc + 1;
}

EffectScriptWord *effect_script_op_screen_blur(EffectScript *vm, EffectScriptWord *pc)
{
    Sg_Blur(pc->cmd.arg);
    return pc + 1;
}

EffectScriptWord *effect_script_op_target_shadow(EffectScript *vm, EffectScriptWord *pc)
{
    effect_target_set_shadow(pc->signedHalf[1], pc[1].number);
    return pc + 2;
}
