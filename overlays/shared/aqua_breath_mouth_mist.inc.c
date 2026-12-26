/* The mist at the mouth of the caster of Aqua Breath (09465, 09579): follows the mouth for 70 frames, then fades out.
 * In 09428 it stands beside the mouth and is twice as large. The includer defines AQUA_BREATH_MOUTH_MIST_SEQ, the
 * first function, and AQUA_BREATH_MOUTH, the element of the caster. */
#include "rcef_overlay.h"
#include "rcef_pose.h"
void rcefMainKickPar(RcefMainCtx *, RcefObj *, int, int);
void aqua_breath_mouth_mist_fade_seq(W3Task *);
void aqua_breath_task_end_seq(W3Task *);

void AQUA_BREATH_MOUTH_MIST_SEQ(W3Task *task)
{
    RcefObj *obj = (RcefObj *)task;
    rcefObjAttachChr(obj, g_RcefMainCtx.caster, AQUA_BREATH_MOUTH);
    rcefObjSetMode(obj, RCEF_OBJ_FOLLOW);
    rcef_obj_set_rot(obj, 0.0f, -90.0f, 0.0f);
    rcef_obj_set_scale(obj, 0.1f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, AQUA_BREATH_PARTICLE_MOUTH_MIST);
    rcefTaskSetSeq(task, aqua_breath_mouth_mist_fade_seq);
    rcefTaskWait(task, 70);
}

void aqua_breath_mouth_mist_fade_seq(W3Task *task)
{
    ((RcefObj *)task)->rgba_vel[3] = -0.1f;
    rcefTaskSetSeq(task, aqua_breath_task_end_seq);
    rcefTaskWait(task, 10);
}
