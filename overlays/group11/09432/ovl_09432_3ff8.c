#include "ego_spark.h"

/* A step that goes on at once calls the function again; the compiler makes a jump of it. */
static inline void ego_rise_and_drift_step(EgoTaskCall *call, EgoRiseAndDrift *drift)
{
    switch (drift->state) {
    case EGO_DRIFT_START:
        drift->state = EGO_DRIFT_SINK;
        ego_rise_and_drift_step(call, drift);
        return;
    case EGO_DRIFT_SINK:
        drift->timer = 60;
        drift->speed = 7.0f;
        drift->state = EGO_DRIFT_SINKS;
    case EGO_DRIFT_SINKS:
        drift->speed *= 0.8f;
        drift->transform->n0->v.y += drift->speed;
        if (drift->timer > 0) {
            break;
        }
        drift->state = EGO_DRIFT_RISE;
        ego_rise_and_drift_step(call, drift);
        return;
    case EGO_DRIFT_RISE:
        drift->spinSpeed = 0;
        drift->state = EGO_DRIFT_SPEEDS_UP;
        drift->speed = 0.0f;
        drift->riseSpeed = 0.0f;
    case EGO_DRIFT_SPEEDS_UP:
        drift->speed += 0.006f;
        drift->riseSpeed += 0.003f;
        drift->spinSpeed += 2;
        drift->transform->n0->v.x -= drift->speed;
        drift->transform->n1->v.y += drift->spinSpeed;
        drift->transform->n0->v.y -= drift->riseSpeed;
        drift->transform->n0->v.z += drift->speed;
        /* after 64 frames; the turn stays the same for 80 more and then slows down */
        if (drift->spinSpeed >= 0x80) {
            drift->timer = 80;
            drift->state++;
        }
        break;
    case EGO_DRIFT_MOVES:
        drift->transform->n0->v.x -= drift->speed;
        drift->transform->n1->v.y += drift->spinSpeed;
        drift->transform->n0->v.y -= drift->riseSpeed;
        drift->transform->n0->v.z += drift->speed;
        if (drift->timer <= 0) {
            drift->timer = 240;
            drift->state++;
        }
        break;
    case EGO_DRIFT_TURN_SLOWS:
        drift->spinSpeed -= 4;
        drift->transform->n1->v.y += drift->spinSpeed;
        if (drift->spinSpeed <= 0) {
            drift->state++;
        }
    case EGO_DRIFT_MOVES_STRAIGHT:
        drift->transform->n0->v.x -= drift->speed;
        drift->transform->n0->v.y -= drift->riseSpeed;
        drift->transform->n0->v.z += drift->speed;
        break;
    case EGO_DRIFT_END:
        ego_task_unlink(call->task);
        ego_task_free(call->task);
        drift->state = EGO_SPARK_FINISHED;
        break;
    }
    drift->timer--;
}

void ego_rise_and_drift_task(EgoTaskCall *call)
{
    EgoRiseAndDrift *drift = call->context;

    ego_rise_and_drift_step(call, drift);
}
