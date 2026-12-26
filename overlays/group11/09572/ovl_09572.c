/* Effect 09572 (Broken shell.): the caster loses its shell, which is part 1 of its model. While the caster plays its
 * motion, particles appear around its bone 235, more and more often. At frame 100 a larger burst starts there and the
 * shell fades out within 20 frames and is then hidden. A chain of RCEF tasks without damage; no target is touched. */
#include "rcef_overlay.h"
#include "rcef_pose.h"

extern struct PppPropOps *g_particle_prop_ops_tbl[];
extern u8 g_particle_heap_mgr[0x38];
extern u8 g_effect_oef2_packet[8];
extern int g_shell_break_frame; /* frames since the motion of the caster has begun */

void rcef_seq_ready0_wait_motion(W3Task *task);
void broken_shell_seq_start_motion(W3Task *task);
void broken_shell_seq_crack_and_fade(RcefObj *obj);
void rcef_seq_advance_finish(W3Task *task);
void rcef_seq_task_finish(W3Task *task);
void broken_shell_spark_par_task(RcefObj *obj);
void broken_shell_shatter_par_task(RcefObj *obj);
void broken_shell_caster_motion_194_wait(W3Task *task);
void rcef_seq_reset_caster_and_finish(W3Task *task);
void broken_shell_seq_init_wait_cue(W3Task *task)
{
    Chr *chr = rcefGetChrHandle(g_RcefMainCtx.caster);

    Ch_ModelSetAlpha(chr, 1, 1.0f);
    Ch_ModelSetHide(chr, 1, 0);
    g_shell_break_frame = 0;
    rcefTaskSetSeq(task, rcef_seq_ready0_wait_motion);
    rcefTaskCallSeq(task, rcefTaskWaitCueIdleSeq);
}

void rcef_seq_ready0_wait_motion(W3Task *task)
{
    rcefEffectReady(0);
    rcefTaskSetSeq(task, broken_shell_seq_start_motion);
    rcefTaskCallSeq(task, rcefTaskWaitMotionLevelSeq);
}

void broken_shell_seq_start_motion(W3Task *task)
{
    rcefPlaySe(0);
    rcefMainCreateTask(&g_RcefMainCtx, broken_shell_caster_motion_194_wait);
    rcefTaskSetSeqCont(task, broken_shell_seq_crack_and_fade);
}

void broken_shell_seq_crack_and_fade(RcefObj *obj)
{
    Chr *chr = rcefGetChrHandle(g_RcefMainCtx.caster);

    if (g_shell_break_frame < 20) {
        if ((g_shell_break_frame & 7) == 0) {
            rcefMainCreateTask(&g_RcefMainCtx, broken_shell_spark_par_task);
        }
    } else if (g_shell_break_frame < 70) {
        if (g_shell_break_frame % 5 == 0) {
            rcefMainCreateTask(&g_RcefMainCtx, broken_shell_spark_par_task);
        }
    } else if (g_shell_break_frame % 3 == 0) {
        rcefMainCreateTask(&g_RcefMainCtx, broken_shell_spark_par_task);
    }
    if (g_shell_break_frame >= 100) {
        if (g_shell_break_frame == 100) {
            rcefMainCreateTask(&g_RcefMainCtx, broken_shell_shatter_par_task);
        }
        if (g_shell_break_frame < 120) {
            float v = (float)(g_shell_break_frame - 100) / 20.0f;

            Ch_ModelSetAlpha(chr, 1, 1.0f - v);
        } else {
            Ch_ModelSetHide(chr, 1, 1);
            rcefTaskSetSeq(&obj->task, rcef_seq_advance_finish);
            rcefTaskCallSeq(&obj->task, rcefTaskWaitOnlyTaskSeq);
        }
    }
    g_shell_break_frame = g_shell_break_frame + 1;
}

void rcef_seq_advance_finish(W3Task *task)
{
    rcefTaskSetSeq(task, rcef_seq_task_finish);
}

void rcef_seq_task_finish(W3Task *task)
{
    task->flags |= RCEF_TASK_END;
}

/* A small particle, 10 to 30 units from bone 235 of the caster in a random direction and moving away from it. */
void broken_shell_spark_par_task(RcefObj *obj)
{
    float dir[4] __attribute__((aligned(16))); /* VU0 reads and writes a full quadword. */
    float pos[3];
    float velocity[3];
    float distance;
    int caster = g_RcefMainCtx.caster;

    dir[0] = RCEF_RANDOM() * 2.0f - 1.0f;
    dir[1] = RCEF_RANDOM() * 2.0f - 1.0f;
    dir[2] = RCEF_RANDOM() * 2.0f - 1.0f;
    sceVu0Normalize(dir, dir);
    distance = RCEF_RANDOM() * 20.0f + 10.0f;
    sceVu0ScaleVectorXYZ(pos, dir, distance);
    sceVu0ScaleVectorXYZ(velocity, dir, 0.1f);
    obj->flagsBC |= RCEF_OBJ_FACE_VELOCITY;
    rcefObjAttachChr(obj, caster, 235);
    rcef_obj_set_pos(obj, pos[0], pos[1], pos[2]);
    obj->vel[0] = velocity[0];
    obj->vel[1] = velocity[1];
    obj->vel[2] = velocity[2];
    obj->vel[3] = 0;
    rcef_obj_set_rot(obj, 90.0f, 0, 0);
    rcef_obj_set_scale(obj, 0.75f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, 0);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

/* The large burst at bone 235 of the caster. */
void broken_shell_shatter_par_task(RcefObj *obj)
{
    int caster = g_RcefMainCtx.caster;

    obj->flagsBC |= RCEF_OBJ_CHR_YAW;
    rcefObjAttachChr(obj, caster, 235);
    rcef_obj_set_pos(obj, 0, 15.0f, 0);
    rcef_obj_set_rot(obj, -30.0f, 0, 0);
    rcef_obj_set_scale(obj, 0.65f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, 2);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

/* The caster plays motion 194 and then goes back to its battle motion. */
void broken_shell_caster_motion_194_wait(W3Task *task)
{
    int caster = g_RcefMainCtx.caster;

    rcefSetMotion(caster, 194);
    rcefTaskSetSeq(task, rcef_seq_reset_caster_and_finish);
    rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
    task->frame[task->sp].count = caster;
}

void rcef_seq_reset_caster_and_finish(W3Task *task)
{
    rcefResetCasterMotion();
    task->flags |= RCEF_TASK_END;
}

#define RCEF_FIRST_SEQ broken_shell_seq_init_wait_cue
#define RCEF_PAR_HEAP_SIZE 0xC0000
#include "../../rcef_ovl_api.inc.c"
