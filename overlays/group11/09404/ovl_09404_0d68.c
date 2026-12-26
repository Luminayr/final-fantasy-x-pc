/* Effect 09404 (Mortar): the task that fires the shell. It starts near attach point 6 of the caster, together with the
 * task for the trail of smoke, and flies in an arc that would reach the middle of the targets after 60 frames; its task
 * ends after 54. */
#include "rcef_overlay.h"
#include "rcef_pose.h"
#include "vu0.h"
#include "vu0_overlay.h"
#include "mortar_particles.h"
#include "rcef_seq.h"

#define VEC3_ADD(d, a, b) RC_VEC3_ADD(d, a, b)

void mortar_smoke_trail_emitter_task(W3Task *task);

/* The shell flies from attach point 6 of the caster in an arc of 60 frames to the middle of the targets, but ends
 * after 54. */
void mortar_shell_arc_par_task(RcefObj *obj)
{
    float start[4];
    float center[4];
    float velocity[4];
    float gravity[4];
    float offset[4];
    float matrix[16];
    int frames = 60;
    int i;
    int caster = g_RcefMainCtx.caster;

    rcefGetChrPosOpt(caster, 6, start);
    rcefGetChrMatrixOpt(caster, 6, matrix);
    VEC3_SCALE(offset, matrix + 8, -150.0f);
    VEC3_ADD(start, start, offset);
    VEC3_SCALE(offset, matrix + 4, 20.0f);
    VEC3_ADD(start, start, offset);
    center[0] = center[1] = center[2] = center[3] = 0.0f;
    for (i = 0; i < g_RcefMainCtx.target_count; i++) {
        rcefGetChrPosOpt(g_RcefMainCtx.targets[i], 0, offset);
        VEC3_ADD(center, center, offset);
    }
    VEC3_SCALE(center, center, 1.0f / (float)g_RcefMainCtx.target_count);
    VEC3_SUB(velocity, center, start);
    VEC3_SCALE(velocity, velocity, 1.0f / (float)frames);
    gravity[0] = 0.0f;
    gravity[1] = 0.1f;
    gravity[2] = 0.0f;
    gravity[3] = 0.0f;
    velocity[1] -= gravity[1] * (frames / 2);
    rcefMainCreateTask(&g_RcefMainCtx, mortar_smoke_trail_emitter_task);
    rcef_obj_set_pos(obj, start[0], start[1], start[2]);
    obj->vel[0] = velocity[0];
    obj->vel[1] = velocity[1];
    obj->vel[2] = velocity[2];
    obj->vel[3] = 0.0f;
    obj->acc[0] = gravity[0];
    obj->acc[1] = gravity[1];
    obj->acc[2] = gravity[2];
    obj->acc[3] = 0.0f;
    rcef_obj_set_scale(obj, 0.26f);
    rcefMainKickPar(&g_RcefMainCtx, obj, 0, MORTAR_PARTICLE_SHELL);
    rcefTaskSetSeq(&obj->task, rcef_seq_task_finish);
    rcefTaskWait(&obj->task, 54);
}
