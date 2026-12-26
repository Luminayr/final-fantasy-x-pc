/* Effect 09566 (Wrong!, Self-Destruct): the caster blows itself up. A chain of RCEF tasks: the caster plays its
 * motion, after 84 frames a charge particle starts on it, then six small sprites in each of ten frames fly out of its
 * bones 15 and 26, growing and fading. Then the blast particle starts; the caster becomes invisible 8 frames later and
 * all targets take the damage 2 frames after that. */
#include "p8_math.h"
#include "rcef_overlay.h"
#include "rcef_pose.h"

/* What the tasks take from the file of the effect, named after the task that uses it. */
enum {
    SELF_DESTRUCT_PARTICLE_BLAST = 0,
    SELF_DESTRUCT_PARTICLE_CHARGE = 1
};

enum { SELF_DESTRUCT_SOUND_START = 0 }; /* with the first motion; the code plays no other */
enum { SELF_DESTRUCT_SPRITE_SPARK = 0 };

extern struct PppPropOps *g_particle_prop_ops_tbl[];
extern u8 g_particle_heap_mgr[8];
extern int g_spark_burst_count; /* how many times six sparks have started */
extern u8 g_effect_oef2_packet[8];

void rcef_seq_ready0_wait_motion(W3Task *task);
void self_destruct_seq_start_motion(W3Task *task);
void self_destruct_seq_spawn_charge_par(W3Task *task);
void self_destruct_seq_emit_sparks_loop(W3Task *task);
void self_destruct_seq_detonate(W3Task *task);
void self_destruct_seq_hide_caster_wait(W3Task *task);
void rcef_seq_reset_caster_motion(W3Task *task);
void rcef_seq_task_finish(W3Task *task);
void self_destruct_charge_par_task(RcefObj *obj);
void self_destruct_blast_par_task(RcefObj *obj);
void self_destruct_apply_all_damage(W3Task *task);
void self_destruct_radial_spark_task(RcefObj *obj);
void self_destruct_motion_178_wait(RcefObj *obj);
void self_destruct_motion_179_delay(W3Task *task);

void self_destruct_seq_wait_cue_idle(W3Task *task)
{
    g_spark_burst_count = 0;
    rcefTaskSetSeq(task, rcef_seq_ready0_wait_motion);
    rcefTaskCallSeq(task, rcefTaskWaitCueIdleSeq);
}

void rcef_seq_ready0_wait_motion(W3Task *task)
{
    rcefEffectReady(0);
    rcefTaskSetSeq(task, self_destruct_seq_start_motion);
    rcefTaskCallSeq(task, rcefTaskWaitMotionLevelSeq);
}

void self_destruct_seq_start_motion(W3Task *task)
{
    rcefPlaySe(SELF_DESTRUCT_SOUND_START);
    rcefMainCreateTask(&g_RcefMainCtx, self_destruct_motion_178_wait);
    rcefTaskSetSeq(task, self_destruct_seq_spawn_charge_par);
    rcefTaskWait(task, 84);
}

void self_destruct_seq_spawn_charge_par(W3Task *task)
{
    rcefMainCreateTask(&g_RcefMainCtx, self_destruct_charge_par_task);
    rcefTaskSetSeq(task, self_destruct_seq_emit_sparks_loop);
    rcefTaskWait(task, 2);
}

void self_destruct_seq_emit_sparks_loop(W3Task *task)
{
    int i;

    for (i = 0; i < 6; i++) {
        rcefMainCreateTask(&g_RcefMainCtx, self_destruct_radial_spark_task);
    }
    if (++g_spark_burst_count >= 10) {
        rcefTaskSetSeq(task, self_destruct_seq_detonate);
        rcefTaskWait(task, 10);
    }
}

void self_destruct_seq_detonate(W3Task *task)
{
    rcefMainCreateTask(&g_RcefMainCtx, self_destruct_blast_par_task);
    rcefTaskSetSeq(task, self_destruct_seq_hide_caster_wait);
    rcefTaskWait(task, 8);
}

void self_destruct_seq_hide_caster_wait(W3Task *task)
{
    MsSetChrVisible(g_RcefMainCtx.caster, 0);
    rcefTaskSetSeq(task, rcef_seq_reset_caster_motion);
    rcefTaskCallSeq(task, rcefTaskWaitOnlyTaskSeq);
}

void rcef_seq_reset_caster_motion(W3Task *task)
{
    rcefResetCasterMotion();
    rcefTaskSetSeq(task, rcef_seq_task_finish);
}

void rcef_seq_task_finish(W3Task *task)
{
    task->flags |= RCEF_TASK_END;
}

void self_destruct_charge_par_task(RcefObj *obj)
{
    int caster = g_RcefMainCtx.caster;

    rcefObjAttachChrOpt(obj, caster, 0);
    rcefObjSetMode(obj, RCEF_OBJ_CHR_YAW);
    rcef_obj_set_pos(obj, 0, -12.0f, 0);
    rcef_obj_set_scale(obj, 0.15f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, SELF_DESTRUCT_PARTICLE_CHARGE);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

void self_destruct_blast_par_task(RcefObj *obj)
{
    int caster = g_RcefMainCtx.caster;

    rcefObjAttachChrOpt(obj, caster, 0);
    rcefObjSetMode(obj, RCEF_OBJ_CHR_YAW);
    rcef_obj_set_scale(obj, 0.8f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, SELF_DESTRUCT_PARTICLE_BLAST);
    rcefTaskSetSeq(&obj->task, self_destruct_apply_all_damage);
    rcefTaskWait(&obj->task, 10);
}

void self_destruct_apply_all_damage(W3Task *task)
{
    int i;

    for (i = 0; i < g_RcefMainCtx.target_count; i++) {
        rcefSetDamage(g_RcefMainCtx.targets[i], 0);
    }
    rcefTaskSetSeq(task, rcef_seq_task_finish);
    rcefTaskCallSeq(task, rcefTaskWaitParEndSeq);
}

/* One spark. It starts at bone 15 or 26 of the caster and flies in a random direction, nearly level. */
void self_destruct_radial_spark_task(RcefObj *obj)
{
    float position[3];
    float velocity[3];
    float angle;
    float size;
    float heading;
    float speed;
    int caster = g_RcefMainCtx.caster;
    int element;

    angle = RCEF_RANDOM() * 360.0f;
    size = RCEF_RANDOM() * 0.06f + 0.02f;
    element = ((int)rand() & 1) != 0 ? 15 : 26;
    rcefGetChrPos(caster, element, position);
    position[1] = position[1] + RCEF_RANDOM() * 5.0f;
    heading = RCEF_RANDOM() * TWO_PI;
    speed = RCEF_RANDOM() * 0.6f;
    velocity[0] = cosf(heading) * speed;
    velocity[1] = RCEF_RANDOM() * 0.2f;
    velocity[2] = sinf(heading) * speed;
    obj->flagsBC |= RCEF_OBJ_BILLBOARD;
    obj->rot[2] = angle;
    obj->scale[0] = size;
    obj->scale[1] = size;
    obj->scale[2] = size;
    obj->scale_vel[0] = 0.02f;
    obj->scale_vel[1] = 0.02f;
    obj->scale_vel[2] = 0.02f;
    rcef_obj_set_pos(obj, position[0], position[1], position[2]);
    obj->vel[0] = velocity[0];
    obj->vel[1] = velocity[1];
    obj->vel[2] = velocity[2];
    obj->vel[3] = 0;
    obj->rot[0] = 0;
    obj->rot[1] = 0;
    obj->rot[3] = 0;
    obj->scale[3] = 0;
    obj->scale_vel[3] = 0;
    obj->rgba_vel[0] = 0;
    obj->rgba_vel[1] = 0;
    obj->rgba_vel[2] = 0;
    obj->rgba_vel[3] = -0.045f;
    rcefObjAnimeStart(&g_RcefMainCtx, obj, SELF_DESTRUCT_SPRITE_SPARK);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskWait(&obj->task, 20);
}

void self_destruct_motion_178_wait(RcefObj *obj)
{
    int caster = g_RcefMainCtx.caster;

    rcefSetMotion(caster, 178);
    rcefTaskSetSeq(&obj->task, self_destruct_motion_179_delay);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitMotionSeq);
    obj->task.frame[obj->task.sp].count = caster;
}

void self_destruct_motion_179_delay(W3Task *task)
{
    int caster = g_RcefMainCtx.caster;

    rcefSetMotion(caster, 179);
    rcefTaskSetSeq(task, rcef_seq_task_finish);
    rcefTaskWait(task, 10);
}

#define RCEF_FIRST_SEQ self_destruct_seq_wait_cue_idle
#include "../../rcef_ovl_api.inc.c"
