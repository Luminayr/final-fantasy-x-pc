/* Effect 09579 (Aqua Breath): after the sweep the breath stays at the last angle and dies down in 20 frames. Each
 * ring of water throws off spray at random and fades at the end of its way. */
#include "rcef_overlay.h"
#include "externs.h"


extern float g_sweep_angle_max;

extern void aqua_breath_ring_particle_spawn(RcefObj *, float, int, int);
extern void rcef_spark_trail_parent_task_thunk(W3Task *);
extern void rcef_spark_child_spawn_task(W3Task *);

void rcef_dual_ring_emitter_task(W3Task *task)
{
    int i;
    int fadeFrames = 20;
    float alpha;
    float angle;

    alpha = (float)(fadeFrames - g_breath_frame) / (float)fadeFrames;
    g_breath_alpha = alpha;
    if (alpha < 0.0f) {
        g_breath_alpha = 0.0f;
    }
    angle = g_sweep_angle_max;
    for (i = 0; i < 2; i++) {
        RcefObj *ring = rcefMainCreateTask(&g_RcefMainCtx, rcef_spark_trail_parent_task_thunk);
        aqua_breath_ring_particle_spawn(ring, angle, i, 2);
    }
    g_breath_frame++;
    if (g_breath_travel_frames + 20 < g_breath_frame) {
        task->flags |= RCEF_TASK_END;
    }
}

void rcef_spark_trail_parent_task(RcefObj *obj)
{
    float alpha;
    int age;

    alpha = g_breath_alpha * 0.4f;
    age = obj->task.frame[obj->task.sp].count;
    if ((rand() & 0xF) == 0) {
        W3Task *child = RcefStartTask(&g_RcefMainCtx, rcef_spark_child_spawn_task);
        child->frame[child->sp].count = (sptr)obj;
    }
    age++;
    if (age >= g_breath_travel_frames) {
        obj->task.flags |= RCEF_TASK_END;
    } else {
        if (g_breath_travel_frames - 5 < age) {
            alpha *= (float)(g_breath_travel_frames - age) / 5.0f;
        }
        obj->task.frame[obj->task.sp].count = age;
    }
    obj->rgba[3] = alpha;
}
