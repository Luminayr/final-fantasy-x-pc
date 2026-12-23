/* Shared 09427-cluster script ops 6198..6260 (200 B span / 196 B code, 3 funcs). */

#include "common.h"
#include "effect_script.h"

extern void *effect_camera_get_slot(int);
extern void effect_camera_track_set_orbit(void *, int, void *, int, int);
extern void effect_camera_roll_set_table(void *, void *, int, int);
extern void effect_camera_depth_set_table(void *, void *, int, int);

EffectScriptWord *effect_script_op_camera_track_orbit(EffectScript *vm, EffectScriptWord *pc)
{
    effect_camera_track_set_orbit(effect_camera_get_slot(pc->cmd.arg), pc[1].number, pc[2].pointer, pc[3].number,
                                  pc[4].number);
    return pc + 5;
}

EffectScriptWord *effect_script_op_camera_roll_table(EffectScript *vm, EffectScriptWord *pc)
{
    effect_camera_roll_set_table(effect_camera_get_slot(pc->cmd.arg), pc[1].pointer, pc[2].number, pc[3].number);
    return pc + 4;
}

EffectScriptWord *effect_script_op_camera_depth_table(EffectScript *vm, EffectScriptWord *pc)
{
    effect_camera_depth_set_table(effect_camera_get_slot(pc->cmd.arg), pc[1].pointer, pc[2].number, pc[3].number);
    return pc + 4;
}
