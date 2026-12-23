/* Shared 09427-cluster script op 5e58 (52 B, 1 func). */

#include "common.h"
#include "effect_script.h"

extern void effect_motion_seq_init_sys(int, void *, void *);

EffectScriptWord *effect_script_op_motion_start_model(EffectScript *vm, EffectScriptWord *pc)
{
    effect_motion_seq_init_sys(pc->signedHalf[1], pc[1].pointer, pc[2].pointer);
    return pc + 3;
}
