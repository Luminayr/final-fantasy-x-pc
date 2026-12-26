/* Overlay 09428: Aqua Breath, the jet of rings sweeps from one side to the other, back, and over once more. Only the
 * rings of the last pass hit the targets. */
#define AQUA_BREATH_MOUTH_BONE 0x4A
#define AQUA_BREATH_MOUTH_X -4.0f
#include "../../open_ring_spawn.inc.c"

extern void aqua_breath_mouth_mist_bone73_seq(W3Task *task);
extern void aqua_breath_trail_hit_check_r5_seq(W3Task *task);
void aqua_breath_sweep_back_seq(W3Task *task);

void aqua_breath_sweep_out_seq(W3Task *task)
{
    float pos[4];
    float vel[4];
    float angle;
    RcefObj *spark;
    int i;

    angle = rcefLerp(1, g_sweep_angles[1], g_sweep_angles[2], (float)g_breath_frame / 25.0f);
    if (g_breath_frame == 0) {
        rcefMainCreateTask(&g_RcefMainCtx, aqua_breath_mouth_mist_bone73_seq);
    }
    spark = rcefMainCreateTask(&g_RcefMainCtx, rcef_spark_trail_parent_task_thunk);
    aqua_breath_ring_particle_spawn(spark, angle, 0, 2);
    if ((g_breath_frame & 0xF) == 0) {
        RC_VEC4_COPY(pos, spark->pos);
        RC_VEC4_COPY(vel, spark->vel);
        spark = rcefMainCreateTask(&g_RcefMainCtx, rcef_kick_par_fade_in_task);
        spark->pos[0] = pos[0];
        spark->pos[1] = pos[1];
        spark->pos[2] = pos[2];
        spark->pos[3] = 0.0f;
        spark->vel[0] = vel[0];
        spark->vel[1] = vel[1];
        spark->vel[2] = vel[2];
        spark->vel[3] = 0.0f;
    }
    for (i = 1; i < 2; i++) {
        RcefObj *ring = rcefMainCreateTask(&g_RcefMainCtx, rcef_spark_trail_parent_task_thunk);
        aqua_breath_ring_particle_spawn(ring, angle, i, 2);
    }
    g_breath_frame++;
    if (g_breath_frame >= 26) {
        g_breath_frame = 0;
        rcefTaskSetSeq(task, aqua_breath_sweep_back_seq);
    }
}

void aqua_breath_sweep_back_seq(W3Task *task)
{
    float pos[4];
    float vel[4];
    float angle;
    RcefObj *spark;
    int i;

    angle = rcefLerp(1, g_sweep_angles[2], g_sweep_angles[1], (float)g_breath_frame / 25.0f);
    if (g_breath_frame >= 25) {
        spark = rcefMainCreateTask(&g_RcefMainCtx, aqua_breath_trail_hit_check_r5_seq);
    } else {
        spark = rcefMainCreateTask(&g_RcefMainCtx, rcef_spark_trail_parent_task_thunk);
    }
    aqua_breath_ring_particle_spawn(spark, angle, 0, 2);
    if ((g_breath_frame & 0xF) == 0) {
        RC_VEC4_COPY(pos, spark->pos);
        RC_VEC4_COPY(vel, spark->vel);
        spark = rcefMainCreateTask(&g_RcefMainCtx, rcef_kick_par_fade_in_task);
        spark->pos[0] = pos[0];
        spark->pos[1] = pos[1];
        spark->pos[2] = pos[2];
        spark->pos[3] = 0.0f;
        spark->vel[0] = vel[0];
        spark->vel[1] = vel[1];
        spark->vel[2] = vel[2];
        spark->vel[3] = 0.0f;
    }
    for (i = 1; i < 2; i++) {
        RcefObj *ring = rcefMainCreateTask(&g_RcefMainCtx, rcef_spark_trail_parent_task_thunk);
        aqua_breath_ring_particle_spawn(ring, angle, i, 2);
    }
    g_breath_frame++;
    if (g_breath_frame >= 51) {
        task->flags |= RCEF_TASK_END;
    }
}
