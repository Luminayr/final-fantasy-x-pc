/* Effect 09570 (Slime): the caster spits slime at every target, one after the other. For each target a chain of RCEF
 * tasks turns the caster, starts a particle at its bone 49 and sends a second particle from there, which reaches the
 * target after 8 frames. Then a third particle and the damage follow. After the last shot the caster plays its end
 * motion. */
#include "rcef_overlay.h"
#include "vu0.h"
#include "rcef_pose.h"

/* The particles of the effect, named after the functions that start them. */
enum SlimeParticle {
    SLIME_PARTICLE_MUZZLE = 0,
    SLIME_PARTICLE_SPLASH = 1,
    SLIME_PARTICLE_PROJECTILE = 2
};

enum {
    SLIME_SE_SHOT = 0
};

extern struct PppPropOps *g_particle_prop_ops_tbl[];
extern u8 g_particle_heap_mgr[0x38];
extern int g_target_index;
extern u8 g_effect_oef2_packet[];
extern s32 g_RcefMainCaster;

#define SLIME_FLIGHT_FRAMES 8

void rcefSetChrDirTarget2(int a0, int a1, int a2, int a3);

void rcef_seq_ready0_wait_motion(W3Task *task);
void slime_seq_aim_first_target(W3Task *task);
void slime_seq_spit_muzzle_first(W3Task *task);
void slime_seq_launch_first_and_branch(W3Task *task);
void slime_seq_aim_next_target(W3Task *task);
void slime_seq_spit_muzzle_next(W3Task *task);
void slime_seq_launch_next_and_loop(W3Task *task);
void slime_seq_end_motion_wait(W3Task *task);
void rcef_seq_reset_caster_motion(W3Task *task);
void rcef_seq_task_finish(W3Task *task);
void slime_spit_muzzle_par_task(RcefObj *obj);
void slime_projectile_par_task(RcefObj *obj);
void slime_splash_delay_task(RcefObj *obj);
void slime_splash_hit_and_damage(RcefObj *obj);

void slime_seq_wait_cue_idle(W3Task *task)
{
    g_target_index = 0;
    rcefTaskSetSeq(task, rcef_seq_ready0_wait_motion);
    rcefTaskCallSeq(task, rcefTaskWaitCueIdleSeq);
}

void rcef_seq_ready0_wait_motion(W3Task *task)
{
    rcefEffectReady(0);
    rcefTaskSetSeq(task, slime_seq_aim_first_target);
    rcefTaskCallSeq(task, rcefTaskWaitMotionLevelSeq);
}

void slime_seq_aim_first_target(W3Task *task)
{
    int caster = g_RcefMainCtx.caster;

    rcefSetChrDirTarget2(caster, g_RcefMainCtx.targets[0], 2, 4);
    rcefSetMotion(caster, 186);
    rcefTaskSetSeq(task, slime_seq_spit_muzzle_first);
    rcefTaskWait(task, 35);
}

void slime_seq_spit_muzzle_first(W3Task *task)
{
    rcefMainCreateTask(&g_RcefMainCtx, slime_spit_muzzle_par_task);
    rcefTaskSetSeqCont(task, slime_seq_launch_first_and_branch);
}

void slime_seq_launch_first_and_branch(W3Task *task)
{
    int caster = g_RcefMainCtx.caster;

    rcefMainCreateTask(&g_RcefMainCtx, slime_projectile_par_task);
    g_target_index++;
    if (g_RcefMainCtx.target_count >= 2) {
        rcefTaskSetSeq(task, slime_seq_aim_next_target);
        rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
        task->frame[task->sp].count = caster;
    } else {
        rcefTaskSetSeq(task, slime_seq_end_motion_wait);
        rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
        task->frame[task->sp].count = caster;
    }
}

void slime_seq_aim_next_target(W3Task *task)
{
    int caster = g_RcefMainCtx.caster;

    rcefSetChrDirTarget2(caster, g_RcefMainCtx.targets[g_target_index], 4, 8);
    rcefSetMotion(caster, 187);
    rcefTaskSetSeq(task, slime_seq_spit_muzzle_next);
    rcefTaskWait(task, 30);
}

void slime_seq_spit_muzzle_next(W3Task *task)
{
    rcefMainCreateTask(&g_RcefMainCtx, slime_spit_muzzle_par_task);
    rcefTaskSetSeqCont(task, slime_seq_launch_next_and_loop);
}

void slime_seq_launch_next_and_loop(W3Task *task)
{
    W3Task *projectile = RcefStartTask(&g_RcefMainCtx, slime_projectile_par_task);

    projectile->frame[projectile->sp].count = g_target_index;
    g_target_index++;
    if (g_target_index < g_RcefMainCtx.target_count) {
        rcefTaskSetSeqCont(task, slime_seq_aim_next_target);
    } else {
        rcefTaskSetSeqCont(task, slime_seq_end_motion_wait);
    }
}

void slime_seq_end_motion_wait(W3Task *task)
{
    int caster = g_RcefMainCaster;

    rcefSetMotion(caster, 188);
    rcefTaskSetSeq(task, rcef_seq_reset_caster_motion);
    rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
    task->frame[task->sp].count = caster;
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

void slime_spit_muzzle_par_task(RcefObj *obj)
{
    rcefObjAttachChr(obj, g_RcefMainCtx.caster, 49);
    rcefObjSetMode(obj, RCEF_OBJ_CHR_YAW);
    rcef_obj_set_pos(obj, 0, 0, -5.0f);
    obj->scale[3] = 0;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 0.2f;
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, SLIME_PARTICLE_MUZZLE);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

void slime_projectile_par_task(RcefObj *obj)
{
    float start[4];
    float end[4];
    Vec4 velocity;
    int caster = g_RcefMainCtx.caster;
    int index;
    int target;
    W3Task *splash;

    rcefPlaySe(SLIME_SE_SHOT);
    index = obj->task.frame[obj->task.sp].count;
    target = g_RcefMainCtx.targets[index];
    splash = RcefStartTask(&g_RcefMainCtx, slime_splash_delay_task);
    splash->frame[splash->sp].count = index;
    rcefGetChrPos(caster, 49, start);
    rcefGetChrPosOpt(target, 6, end);
    VEC3_SUB(&velocity, end, start);
    rcVec3fLength(&velocity);
    VEC3_SCALE(&velocity, &velocity, 1.0f / SLIME_FLIGHT_FRAMES);
    rcef_obj_set_pos(obj, start[0], start[1], start[2]);
    obj->vel[0] = velocity.x;
    obj->vel[1] = velocity.y;
    obj->vel[2] = velocity.z;
    obj->vel[3] = 0;
    obj->scale[3] = 0;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 0.2f;
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, SLIME_PARTICLE_PROJECTILE);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskWait(&obj->task, SLIME_FLIGHT_FRAMES);
}

void slime_splash_delay_task(RcefObj *obj)
{
    rcefObjAttachChrOpt(obj, g_RcefMainCtx.targets[obj->task.frame[obj->task.sp].count], 6);
    rcefObjSetMode(obj, RCEF_OBJ_CHR_YAW);
    obj->scale[3] = 0;
    obj->scale[2] = obj->scale[1] = obj->scale[0] = 0.15f;
    rcefTaskSetSeq(&obj->task, slime_splash_hit_and_damage);
    rcefTaskWait(&obj->task, SLIME_FLIGHT_FRAMES);
}

void slime_splash_hit_and_damage(RcefObj *obj)
{
    rcefSetDamage(g_RcefMainCtx.targets[obj->task.frame[obj->task.sp].count], 0);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, SLIME_PARTICLE_SPLASH);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

#define RCEF_FIRST_SEQ slime_seq_wait_cue_idle
#include "../../rcef_ovl_api.inc.c"
