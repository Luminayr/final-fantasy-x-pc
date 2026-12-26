/* Effect 09578 (Fire Breath): the whole scene, a chain of steps run by the rcef task system. The caster plays its
 * motions, and a particle flies from its joint 0x48 to the target, 6 units a frame; in each frame it leaves one sprite
 * of smoke and two embers behind. With several targets the caster fires at one after the other, 15 frames apart. When
 * the particle arrives, the hit particle starts on that target and the damage is applied. */
#include "rcef_overlay.h"
#include "rcef_pose.h"
#include "vu0.h"
#include "vu0_overlay.h"

/* The particles of the effect, named after the functions that start them. */
enum FireBreathParticle {
    FIRE_BREATH_PARTICLE_MOUTH_FLARE = 0,
    FIRE_BREATH_PARTICLE_STREAM = 1,
    FIRE_BREATH_PARTICLE_IMPACT = 2
};

enum {
    FIRE_BREATH_SE_STREAM = 0
};

extern struct PppPropOps *g_particle_prop_ops_tbl[];
extern u8 g_particle_heap_mgr[0x38];
extern int g_target_index;
extern u8 g_effect_oef2_packet[];
extern s32 g_RcefMainCaster;
extern s32 g_RcefMainTargetCount;

#define VEC3_COPY(d, s) RC_VEC4_COPY(d, s)

#define VEC3_SCALE_L(d, a, ki) \
    OVL_VEC3_SCALE_L(d, a, ki)

void rcefSetChrDirTarget(int chr, int rampFrames, int holdFrames);

void fire_breath_enemy_seq_ready_branch(W3Task *task);
void fire_breath_seq_inhale_motion_wait(W3Task *task);
void fire_breath_seq_exhale_motion(W3Task *task);
void fire_breath_seq_launch_flame(W3Task *task);
void fire_breath_seq_next_target_15f(W3Task *task);
void fire_breath_seq_single_inhale_wait(W3Task *task);
void fire_breath_seq_single_launch_end(W3Task *task);
void rcef_seq_reset_caster_motion(W3Task *task);
void rcef_seq_task_finish(W3Task *task);
void fire_breath_bone48_flare_par_task(RcefObj *obj);
void fire_breath_bone48_stream_par_task(RcefObj *obj);
void fire_breath_stream_trail_tick(W3Task *task);
void fire_breath_smoke_puff_anime_task(RcefObj *obj);
void fire_breath_fade_out_12f(RcefObj *obj);
void fire_breath_ember_puff_anime_task(RcefObj *obj);
void fire_breath_fade_out_6f(RcefObj *obj);
void fire_breath_target_impact_par_task(RcefObj *obj);

void fire_breath_enemy_seq_init_wait_cue(W3Task *task)
{
    g_target_index = 0;
    rcefTaskSetSeq(task, fire_breath_enemy_seq_ready_branch);
    rcefTaskCallSeq(task, rcefTaskWaitCueIdleSeq);
}

void fire_breath_enemy_seq_ready_branch(W3Task *task)
{
    rcefEffectReady(0);
    if (g_RcefMainTargetCount >= 2) {
        rcefTaskSetSeq(task, fire_breath_seq_inhale_motion_wait);
        rcefTaskCallSeq(task, rcefTaskWaitMotionLevelSeq);
    } else {
        rcefTaskSetSeq(task, fire_breath_seq_single_inhale_wait);
        rcefTaskCallSeq(task, rcefTaskWaitMotionLevelSeq);
    }
}

void fire_breath_seq_inhale_motion_wait(W3Task *task)
{
    int caster = g_RcefMainCaster;

    rcefSetMotion(caster, 0xC0);
    rcefTaskSetSeq(task, fire_breath_seq_exhale_motion);
    rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
    task->frame[task->sp].count = caster;
}

void fire_breath_seq_exhale_motion(W3Task *task)
{
    rcefSetMotion(g_RcefMainCaster, 0xC1);
    rcefTaskSetSeqCont(task, fire_breath_seq_launch_flame);
}

void fire_breath_seq_launch_flame(W3Task *task)
{
    W3Task *r;

    rcefMainCreateTask(&g_RcefMainCtx, fire_breath_bone48_flare_par_task);
    r = RcefStartTask(&g_RcefMainCtx, fire_breath_bone48_stream_par_task);
    r->frame[r->sp].count = g_target_index;
    rcefTaskSetSeqCont(task, fire_breath_seq_next_target_15f);
}

void fire_breath_seq_next_target_15f(W3Task *task)
{
    int caster = g_RcefMainCtx.caster;

    if (++g_target_index < g_RcefMainCtx.target_count) {
        rcefTaskSetSeq(task, fire_breath_seq_launch_flame);
        rcefTaskWait(task, 15);
    } else {
        rcefSetMotion(caster, 0xC2);
        rcefSetChrDirTarget(caster, 2, 4);
        rcefTaskSetSeq(task, rcef_seq_reset_caster_motion);
        rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
        task->frame[task->sp].count = caster;
    }
}

void fire_breath_seq_single_inhale_wait(W3Task *task)
{
    int caster = g_RcefMainCaster;

    rcefSetMotion(caster, 0xC0);
    rcefTaskSetSeq(task, fire_breath_seq_single_launch_end);
    rcefTaskCallSeq(task, rcefTaskWaitMotionSeq);
    task->frame[task->sp].count = caster;
}

void fire_breath_seq_single_launch_end(W3Task *task)
{
    W3Task *r;
    int caster = g_RcefMainCtx.caster;

    rcefMainCreateTask(&g_RcefMainCtx, fire_breath_bone48_flare_par_task);
    r = RcefStartTask(&g_RcefMainCtx, fire_breath_bone48_stream_par_task);
    r->frame[r->sp].count = g_target_index;
    rcefSetMotion(caster, 0xC2);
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

void fire_breath_bone48_flare_par_task(RcefObj *obj)
{
    rcefObjAttachChr(obj, g_RcefMainCtx.caster, 0x48);
    rcefObjSetMode(obj, RCEF_OBJ_CHR_YAW);
    rcef_obj_set_scale(obj, 0.55f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, FIRE_BREATH_PARTICLE_MOUTH_FLARE);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

void fire_breath_bone48_stream_par_task(RcefObj *obj)
{
    float mouth[4];
    float targetPos[4];
    Vec4 step;
    float offset[4];
    int frames;
    float share;
    int caster = g_RcefMainCtx.caster;
    int index;
    int target;

    offset[0] = offset[1] = offset[2] = 0.0f;
    index = obj->task.frame[obj->task.sp].count;
    target = g_RcefMainCtx.targets[index];
    rcefGetChrElemPos(caster, 0x48, offset, mouth);
    rcefGetChrPosOpt(target, 6, targetPos);
    VEC3_SUB(&step, targetPos, mouth);
    frames = (int)(rcVec3fLength(&step) / 6.0f);
    share = 1.0f / (float)frames;
    VEC3_SCALE(&step, &step, share);
    obj->pos[0] = mouth[0];
    obj->pos[1] = mouth[1];
    obj->pos[2] = mouth[2];
    obj->pos[3] = 0.0f;
    obj->vel[0] = step.x;
    obj->vel[1] = step.y;
    obj->vel[2] = step.z;
    obj->vel[3] = 0;
    rcef_obj_set_scale(obj, 0.17f);
    obj->task.frame[obj->task.sp].arg1 = frames;
    rcefPlaySe(FIRE_BREATH_SE_STREAM);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, FIRE_BREATH_PARTICLE_STREAM);
    rcefTaskSetSeq(&obj->task, fire_breath_stream_trail_tick);
}

#define SHARED_FN fire_breath_stream_trail_tick
#define SHARED_S1 fire_breath_smoke_puff_anime_task
#define SHARED_S2 fire_breath_ember_puff_anime_task
#define SHARED_S3 fire_breath_target_impact_par_task
#include "shared/func_01B00A70_09459.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3

#define SHARED_FN fire_breath_smoke_puff_anime_task
#define SHARED_S1 fire_breath_fade_out_12f
#include "shared/func_01B00B90_09459.inc.c"
#undef SHARED_FN
#undef SHARED_S1

void fire_breath_fade_out_12f(RcefObj *obj)
{
    obj->rgba_vel[0] = 0;
    obj->rgba_vel[1] = 0;
    obj->rgba_vel[2] = 0;
    obj->rgba_vel[3] = -0.08f;
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskWait(&obj->task, 12);
}

#define SHARED_FN fire_breath_ember_puff_anime_task
#define SHARED_S1 fire_breath_fade_out_6f
#include "shared/func_01B00D98_09459.inc.c"
#undef SHARED_FN
#undef SHARED_S1

void fire_breath_fade_out_6f(RcefObj *obj)
{
    obj->rgba_vel[0] = 0;
    obj->rgba_vel[1] = 0;
    obj->rgba_vel[2] = 0;
    obj->rgba_vel[3] = -0.16f;
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskWait(&obj->task, 6);
}

void fire_breath_target_impact_par_task(RcefObj *obj)
{
    int target = g_RcefMainCtx.targets[obj->task.frame[obj->task.sp].count];

    rcefSetDamage(target, 0);
    rcefObjAttachChrOpt(obj, target, 6);
    rcefObjSetMode(obj, RCEF_OBJ_CHR_YAW);
    rcef_obj_set_pos(obj, 0, 0, -4.0f);
    rcef_obj_set_scale(obj, 0.3f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, FIRE_BREATH_PARTICLE_IMPACT);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskCallSeq(&obj->task, rcefTaskWaitParEndSeq);
}

#define RCEF_FIRST_SEQ fire_breath_enemy_seq_init_wait_cue
#include "../../rcef_ovl_api.inc.c"
