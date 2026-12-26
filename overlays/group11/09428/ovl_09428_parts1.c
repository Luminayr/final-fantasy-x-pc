#include "rcef_overlay.h"
#include "rcef_pose.h"
#include "aqua_breath.h"
void aqua_breath_target_splash_seq(RcefObj *);
void aqua_breath_sweep_out_seq(W3Task *);
void aqua_breath_mouth_mist_fade_seq(RcefObj *obj);

void aqua_breath_mouth_mist_bone73_seq(RcefObj *obj)
{
    rcefObjAttachChr(obj, g_RcefMainCtx.caster, 73);
    rcefObjSetMode(obj, RCEF_OBJ_FOLLOW);
    rcef_obj_set_pos(obj, 3.5f, 0.5f, 0.0f);
    rcef_obj_set_rot(obj, 0.0f, -90.0f, 0.0f);
    rcef_obj_set_scale(obj, 0.2f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, AQUA_BREATH_PARTICLE_MOUTH_MIST);
    rcefTaskSetSeq(&obj->task, aqua_breath_mouth_mist_fade_seq);
    rcefTaskWait(&obj->task, 70);
}

void aqua_breath_mouth_mist_fade_seq(RcefObj *obj)
{
    obj->rgba_vel[3] = -0.1f;
    rcefTaskSetSeq(&obj->task, aqua_breath_task_end_seq);
    rcefTaskWait(&obj->task, 10);
}
