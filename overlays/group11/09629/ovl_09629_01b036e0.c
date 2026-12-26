#include "common.h"

#include "ovl_resident.h"
#include "light_pulse.h"

extern void Sg_LightSetColor(s32, float *);
extern void sceVu0InterVector(float *, float *, float *, float);
extern void Sg_LightSetDir(s32, void *);

/* ego_task_unlink with the task in a struct: its store stays behind the float stores in front of the call. */
static __inline__ void unlink_task(EgoTask *task)
{
    struct { EgoTask *task; } m;
    m.task = task;
    EgoListItm_unlink(&m);
}

void draws_sword_light_pulse_task(EgoTaskCall *call)
{
    float value[4];
    LightPulse *pulse = call->context;

retry:
    switch (pulse->state) {
    case LIGHT_PULSE_START:
        pulse->pulses = 2;
        pulse->state++;
    case LIGHT_PULSE_RISES:
        pulse->ambientBlend += 0.2f;
        if (pulse->ambientBlend >= 1.0f) {
            pulse->ambientBlend = 1.0f;
            pulse->state++;
        }
        break;
    case LIGHT_PULSE_FALLS:
        pulse->ambientBlend -= 0.05f;
        if (pulse->ambientBlend <= 0.0f) {
            pulse->ambientBlend = 0.0f;
            if (pulse->pulses-- != 0) {
                pulse->state = LIGHT_PULSE_RISES;
            } else {
                pulse->state = LIGHT_PULSE_CHANGE;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
        }
        break;
    case LIGHT_PULSE_CHANGE:
        pulse->state = LIGHT_PULSE_CHANGES;
    case LIGHT_PULSE_CHANGES:
        {
            float step = 0.02f;
            pulse->lightBlend += step;
            pulse->ambientBlend += step;
            if (pulse->lightBlend >= 1.0f) {
                pulse->ambientBlend = 1.0f;
                pulse->lightBlend = 1.0f;
                pulse->state = LIGHT_PULSE_HOLD;
                goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
            }
        }
        break;
    case LIGHT_PULSE_HOLD:
        pulse->timer = 240;
        pulse->state = LIGHT_PULSE_HOLDS;
    case LIGHT_PULSE_HOLDS:
        if (pulse->timer <= 0) {
            pulse->state = LIGHT_PULSE_RESTORES;
            goto retry; /* goto: state machine, not a loop (docs/GOTO_EVIDENCE.md) */
        }
        break;
    case LIGHT_PULSE_RESTORES:
        {
            float step = 0.02f;
            pulse->lightBlend -= step;
            pulse->ambientBlend -= step;
            if (pulse->lightBlend <= 0.0f) {
                pulse->lightBlend = pulse->ambientBlend = 0.0f;
                unlink_task(call->task);
                pulse->state = LIGHT_PULSE_FINISHED;
            }
        }
        break;
    }

    sceVu0ScaleVector(value, pulse->ambientDelta, pulse->ambientBlend);
    sceVu0AddVector(value, pulse->ambientColor, value);
    Sg_LightSetColor(3, value);

    sceVu0ScaleVector(value, pulse->light2Delta, pulse->lightBlend);
    sceVu0AddVector(value, pulse->light2Color, value);
    Sg_LightSetColor(2, value);

    sceVu0ScaleVector(value, pulse->light1Delta, pulse->lightBlend);
    sceVu0AddVector(value, pulse->light1Color, value);
    Sg_LightSetColor(1, value);

    sceVu0ScaleVector(value, pulse->light0Delta, pulse->lightBlend);
    sceVu0AddVector(value, pulse->light0Color, value);
    Sg_LightSetColor(0, value);

    sceVu0InterVector(value, pulse->light2EndDir, pulse->light2StartDir, pulse->lightBlend);
    sceVu0Normalize(value, value);
    Sg_LightSetDir(2, value);

    pulse->timer--;
}
